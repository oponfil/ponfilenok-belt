"""Draw panel_shapes.svg from ../data/core_A.csv. Python 3, standard library.
Run python3 docs/panel_shapes.py after recalculating core_A.csv."""
import csv
from pathlib import Path
here=Path(__file__).resolve().parent
data={}
with open(here/'../data/core_A.csv') as f:
    for r in csv.DictReader(f):
        if r['electric_PW']:data.setdefault(r['shape'],[]).append((float(r['sqrt_area_km']),float(r['electric_PW'])))
SERIES=[('square','Square','#257de0'),('circle','Circle','#f47230'),('hexagon','Hexagon','#00b894'),('triangle','Triangle','#f2a600')]
W,H,L,RIGHT,TOP,BOTTOM=920,540,56,816,128,462
INK,SOFT,GRID='#191919','#666666','#e6e6e6'
x=lambda v:L+(RIGHT-L)*v/500
y=lambda v:BOTTOM-(BOTTOM-TOP)*v/7
out=[]
def text(px,py,s,size=13,color=SOFT,anchor='start',weight=400):
    out.append(f'<text x="{px:.1f}" y="{py:.1f}" font-size="{size}" fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{s}</text>')
text(L-32,36,f'Square panels give the most power at every size up to {data["square"][-1][0]:.0f} km',20,INK,weight=600)
text(L-32,58,'BELT alone, no shading all year. Electric power in PW, panels of equal area.')
px=L-32
for _,name,color in SERIES:
    out.append(f'<path d="M{px} 88h20" stroke="{color}" stroke-width="2.5" stroke-linecap="round"/>');text(px+27,92.5,name,13,INK);px+=48+8*len(name)
for v in range(0,8):
    out.append(f'<path d="M{L} {y(v):.1f}H{RIGHT}" stroke="{"#bdbdbd" if v==0 else GRID}"/>');text(L-10,y(v)+4.5,v,12,anchor='end')
for v in range(0,501,100):text(x(v),BOTTOM+20,v,12,anchor='middle')
text((L+RIGHT)/2,BOTTOM+42,'Side of a square with the same area, km',anchor='middle')
for key,_,color in reversed(SERIES):
    p=data[key];out.append(f'<path d="M'+'L'.join(f'{x(a):.1f} {y(b):.1f}' for a,b in p)+f'" fill="none" stroke="{color}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>')
for key,name,color in reversed(SERIES):
    a,b=data[key][-1];out.append(f'<circle cx="{x(a):.1f}" cy="{y(b):.1f}" r="4" fill="{color}" stroke="#fff" stroke-width="2"/>')
    text(x(a)+9,y(b)+(2 if key=='circle' else 4.5),f'{name} {b:.2f}',13,INK,'start',600 if key=='square' else 400)
text(L-32,H-12,'Each line ends where the packing method finds no more layouts. Conservative packing at all sizes, sunlight 1,361 W/m², efficiency 30%.',12)
svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" font-family="system-ui,-apple-system,Segoe UI,Helvetica,Arial,sans-serif" role="img" aria-label="Electric power of BELT by panel size for squares, circles, hexagons and triangles. Squares give the most at every size up to 424 km."><rect width="{W}" height="{H}" fill="#fff"/>'+''.join(out)+'</svg>\n'
(here/'panel_shapes.svg').write_text(svg)
