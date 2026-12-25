from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
from base64 import b64encode
import re,struct,zlib
s=Path('simulator.src').read_text(encoding='utf-8')
# Rebuild in model/ by running ./layout > ../data/layout.bin   The format is described in layout.cpp.
layout=Path('../data/layout.bin').read_bytes()
MAIN=[1,10,100,1000,10000,241000,11750000] # the areas with a button, the same as in panel.hpp
angle,step,count=struct.unpack_from('<ddi',layout);at=20;areas=[]
for _ in range(count):
    area,floor,n=struct.unpack_from('<ddi',layout,at)
    orbits=list(struct.iter_unpack('<di',layout[at+20:at+20+12*n]));at+=20+12*n
    days,=struct.unpack_from('<i',layout,at);at+=4+12*days
    belt=[o for o in orbits if 1442<=o[0]<2434]
    assert belt and (days==180)==(len(belt)==1),area
    assert orbits[0][0]>=800 and orbits[-1][0]<5974.36
    assert all(b[0]-a[0]>=step*area**.5-1e-6 for a,b in zip(orbits,orbits[1:])),area
    areas.append(area)
assert at==len(layout) and areas==sorted(set(areas)) and set(MAIN)<=set(areas) and areas[0]==1 and areas[-1]==MAIN[-1]
# Rebuild in model/ by running ./bands ../data/layout.bin > ../data/bands.bin   The format is described in bands.cpp.
bands=Path('../data/bands.bin').read_bytes()
assert len(bands)==count*(16+192+45*78)
# Rebuild in model/ by running ./heat ../data/layout.bin > ../data/heat.bin   The format is described in heat.cpp.
heat=Path('../data/heat.bin').read_bytes()
film=Path('../data/surface.bin').read_bytes()
assert len(film)==334080
# Rebuild in model/ by running ./surface_heat > ../data/surface_heat.bin   The format is described in surface_heat.cpp.
warm=Path('../data/surface_heat.bin').read_bytes()
assert len(warm)==4*(4+32*14)
# Rebuild in model/ by running ./sparse ../data/layout.bin > ../data/sparse.bin   The format is described in sparse.cpp.
sparse=Path('../data/sparse.bin').read_bytes()
assert len(sparse)==4*4*3*4
# Rebuild by running node tests/default_plan.js > plan.bin && mv plan.bin data/   The script describes the format.
# It needs the built page. Without orbits for this layout.bin the page calculates them itself, and opens more slowly.
plan=Path('../data/plan.bin');plan=plan.read_bytes() if plan.exists() else b''
if plan[24:28]!=struct.pack('<I',zlib.crc32(layout)):
    print('data/plan.bin does not belong to data/layout.bin. Run tests/default_plan.js and build again.');plan=bytes(36)
# Rebuild by running node tests/ribbon_plan.js, then model/ribbon.cpp with "bands" and "heat". They describe their formats.
ribbon={name:Path('../data',f'ribbon_{file}.bin').read_bytes() for name,file in [('ribbonPlan','plan'),('ribbonBands','bands'),('ribbonHeat','heat')]}
lengths,=struct.unpack_from('<i',ribbon['ribbonPlan'],24)
assert len(ribbon['ribbonBands'])==4*lengths*(256+45*78)
# Deflected light that meets panels. The loop that writes it is in docs/development.md.
fan=[[float(x) for x in l.split(',')] for l in Path('../data/fan.csv').read_text().split()]
assert all(len(v)==21 for v in fan) and [v[0] for v in fan]==MAIN and all(fan[0][1:5])
assert s.count('FANDATA')==1
s=s.replace('FANDATA',str(fan).replace(' ','').replace('.0,',','))
# The tables are stored as raw deflate and unpacked by inflate() in the page.
def deflate(b):
    z=zlib.compressobj(9,zlib.DEFLATED,-15);out=z.compress(bytes(b))+z.flush()
    assert zlib.decompress(out,-15)==bytes(b)
    return out
for tag,n in [('BANDSSIZE',len(bands)),('HEATSIZE',len(heat)),('LAYOUTSIZE',len(layout)),('PLANSIZE',len(plan)),*((name.upper()+'SIZE',len(v)) for name,v in ribbon.items())]:
    s,found=re.subn(rf'\b{tag}\b',str(n),s);assert found==1,tag
# The tables and maps go into the page as base64 text in parts of equal length, which the page counts while it loads.
PART=65536;parts=[]
for name,f in [('surface',film),('bands',deflate(bands)),('heat',deflate(heat)),('sparse',sparse),('layout',deflate(layout)),('surfaceHeat',warm),('plan',deflate(plan)),*((name,deflate(v)) for name,v in ribbon.items()),('day',Path('../data/earth.jpg').read_bytes()),('night',Path('../data/night.webp').read_bytes())]:
    assert s.count(f"embedded('{name}')")==1,name
    text=b64encode(f).decode()
    parts+=[f'<script type="text/plain" class="part {name}">{text[i:i+PART]}</script>\n' for i in range(0,len(text),PART)]
for tag,text in [('PARTSCOUNT',str(len(parts))),('PARTSDATA',''.join(parts))]:
    assert s.count(tag)==1,tag
    s=s.replace(tag,text)
# The logo of the belt is in the browser tab and next to the name, the one of Entropianism on the link to the website.
for tag,name,n in [('BELTLOGO','belt.svg',2),('LOGODATA','logo.png',1)]:
    assert s.count(tag)==n,tag
    s=s.replace(tag,b64encode(Path('../data',name).read_bytes()).decode())
Path('../ponfilenok-belt.html').write_bytes(s.encode('utf-8'))
