from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
from base64 import b64encode
import csv, struct
s=Path('simulator.src').read_text(encoding='utf-8')
with open('../data/core_A.csv') as f:
    core={int(r['sqrt_area_km']):list(zip(map(float,r['altitudes_km_low_to_high'].split('|')),map(int,r['counts_per_orbit'].split('|')))) for r in csv.DictReader(f) if r['shape']=='square' and 1<=int(r['sqrt_area_km'])<=141}
assert len(core)==141
# Rebuild in model/ by running ./large > ../data/large.bin
shadows=bytearray()
for d,record in enumerate(struct.iter_unpack('<i360f',Path('../data/large.bin').read_bytes()),142):
    n=record[0]
    core[d]=[(2429,n)]
    assert n>0 and all(0<=x<=n*d*d for x in record[1:])
    # Up to 430 km the orbit is always sunlit. The page stores only larger sizes.
    if d>430: shadows.extend(struct.pack('<360f',*record[1:]))
    else: assert not any(record[1:])
assert sorted(core)==list(range(1,3036))
# Rebuild in model/ by running ./bands ../data/core_A.csv ../data/large.bin > ../data/bands.bin   The format is described in bands.cpp.
bands=Path('../data/bands.bin').read_bytes()
at=0
for d in range(1,3036):
    n,=struct.unpack_from('<i',bands,at)
    orbits=list(struct.iter_unpack('<di',bands[at+4:at+4+12*n]))
    assert [o for o in orbits if 1442<=o[0]<2434]==core[d], d
    assert orbits[0][0]>=800 and orbits[-1][0]<5974.36
    assert all(b[0]-a[0]>2.544*d for a,b in zip(orbits,orbits[1:])), d
    at+=4+12*n+16+192+45*78
assert at==len(bands)
# Rebuild in model/ by running ./heat ../data/bands.bin > ../data/heat.bin   The format is described in heat.cpp.
heat=Path('../data/heat.bin').read_bytes()
film=Path('../data/surface.bin').read_bytes()
assert len(film)==334080
# Rebuild in model/ by running ./surface_heat > ../data/surface_heat.bin   The format is described in surface_heat.cpp.
warm=Path('../data/surface_heat.bin').read_bytes()
assert len(warm)==4*(4+32*14)
# Rebuild in model/ by running ./sparse ../data/bands.bin > ../data/sparse.bin   The format is described in sparse.cpp.
sparse=Path('../data/sparse.bin').read_bytes()
assert len(sparse)==4*4*3*4
# Deflected light that meets panels. The loop that writes it is in docs/development.md.
fan=[[float(x) for x in l.split(',')] for l in Path('../data/fan.csv').read_text().split()]
assert all(len(v)==21 for v in fan) and fan[0][0]==1 and fan[-1][0]==3035 and all(a[0]<b[0] for a,b in zip(fan,fan[1:])) and all(fan[0][1:5])
assert s.count('FANDATA')==1
s=s.replace('FANDATA',str(fan).replace(' ','').replace('.0,',','))
# The large tables are stored as raw deflate and unpacked by inflate() in the page.
import zlib
def deflate(b):
    z=zlib.compressobj(9,zlib.DEFLATED,-15);out=z.compress(bytes(b))+z.flush()
    assert zlib.decompress(out,-15)==bytes(b)
    return out
for tag,n in [('BANDSSIZE',len(bands)),('HEATSIZE',len(heat)),('SHADOWSSIZE',len(shadows))]:
    assert s.count(tag)==1,tag
    s=s.replace(tag,str(n))
# The tables and maps go into the page as base64 text in parts of equal length, which the page counts while it loads.
PART=65536;parts=[]
for name,f in [('surface',film),('bands',deflate(bands)),('heat',deflate(heat)),('sparse',sparse),('shadows',deflate(shadows)),('surfaceHeat',warm),('day',Path('../data/earth.jpg').read_bytes()),('night',Path('../data/night.png').read_bytes())]:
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
