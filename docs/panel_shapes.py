"""Draw panel_shapes.svg from ../data/shapes.csv (rhombus and parallelogram, from model/layout.cpp) and ../data/core_A.csv (the
other shapes, from model/core_A.py). Python 3, standard library.
Run python3 docs/panel_shapes.py after recalculating one of them."""
import csv
from math import log10
from pathlib import Path
here=Path(__file__).resolve().parent
data={}
with open(here/'../data/core_A.csv') as f:
    for r in csv.DictReader(f):
        if r['electric_PW']:data.setdefault(r['shape'],[]).append((float(r['sqrt_area_km'])**2,float(r['electric_PW'])/.3))
with open(here/'../data/shapes.csv') as f:
    for r in csv.DictReader(f):data.setdefault(r['shape'],[]).append((float(r['area_km2']),float(r['direct_light_PW'])))
SERIES=[('rhombus','Rhombus 50°','#257de0'),('parallelogram','Parallelogram 1:3','#f47230'),('square','Square','#00b894'),('circle','Circle','#8a5cd6'),('hexagon','Hexagon','#f2a600'),('triangle','Triangle','#c2477f')]
W,H,L,RIGHT,TOP,BOTTOM=920,560,64,752,140,478
INK,SOFT,GRID='#191919','#666666','#e6e6e6'
most=36
x=lambda v:L+(RIGHT-L)*log10(v)/log10(4e5)
y=lambda v:BOTTOM-(BOTTOM-TOP)*v/most
out=[]
def text(px,py,s,size=13,color=SOFT,anchor='start',weight=400):
    out.append(f'<text x="{px:.1f}" y="{py:.1f}" font-size="{size}" fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{s}</text>')
one={k:min(v)[1] for k,v in data.items()}
text(L-40,36,f'Rhombi of 1 km² intercept {100*(one["rhombus"]/one["square"]-1):.0f}% more light than squares of the same area',20,INK,weight=600)
text(L-40,58,'BELT alone, no shading all year, no light pressure. Direct sunlight in PW, panels of equal area.')
px=L-40
for _,name,color in SERIES:
    out.append(f'<path d="M{px:.0f} 88h20" stroke="{color}" stroke-width="2.5" stroke-linecap="round"/>');text(px+27,92.5,name,13,INK);px+=50+7.2*len(name)
for v in range(0,most+1,6):
    out.append(f'<path d="M{L} {y(v):.1f}H{RIGHT}" stroke="{"#bdbdbd" if v==0 else GRID}"/>');text(L-10,y(v)+4.5,v,12,anchor='end')
for v,name in ((1,'1'),(10,'10'),(100,'100'),(1000,'1,000'),(10000,'10,000'),(100000,'100,000')):
    out.append(f'<path d="M{x(v):.1f} {BOTTOM}v5" stroke="#bdbdbd"/>');text(x(v),BOTTOM+20,name,12,anchor='middle')
text((L+RIGHT)/2,BOTTOM+42,'Area of a panel, km²',anchor='middle')
for key,_,color in reversed(SERIES):
    points=[];last=''
    for a,b in sorted(data[key]):
        p=f'{x(a):.1f} {y(b):.1f}'
        if p!=last:points.append(p)
        last=p
    out.append(f'<path d="M{"L".join(points)}" fill="none" stroke="{color}" stroke-width="{2 if key=="rhombus" else 1.5}" stroke-linejoin="round" stroke-linecap="round"/>')
# Labels at the ends, moved apart where they would touch.
ends=sorted((y(max(data[k])[1]),k,name,color) for k,name,color in SERIES);place=[]
for py,*_ in ends:place.append(max(py,place[-1]+17) if place else py)
for at,(py,key,name,color) in zip(place,ends):
    a,b=max(data[key]);out.append(f'<circle cx="{x(a):.1f}" cy="{py:.1f}" r="4" fill="{color}" stroke="#fff" stroke-width="2"/>')
    if abs(at-py)>3 or x(a)+8<RIGHT-20:out.append(f'<path d="M{x(a)+6:.1f} {py:.1f}L{RIGHT+6} {at:.1f}" stroke="{color}" stroke-width="1" opacity=".55"/>')
    text(RIGHT+11,at+4.5,f'{name} {b:.1f}',13,INK,'start',600 if key=='rhombus' else 400)
text(L-40,H-12,'Each line ends at the largest panels that are never shaded. Sunlight 1,361 W/m². Parallelogram: angle 50°, the side along the orbit is the short one.',12)
label=f'Direct sunlight on BELT by panel area for rhombi, parallelograms, squares, circles, hexagons and triangles. At 1 km² rhombi receive {one["rhombus"]:.2f} PW and squares {one["square"]:.2f} PW.'
svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" font-family="system-ui,-apple-system,Segoe UI,Helvetica,Arial,sans-serif" role="img" aria-label="{label}"><rect width="{W}" height="{H}" fill="#fff"/>'+''.join(out)+'</svg>\n'
(here/'panel_shapes.svg').write_text(svg)
