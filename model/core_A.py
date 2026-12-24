"""Sun-facing collectors in BELT (belt B, called A in earlier versions). Python 3, standard library.
Run python3 core_A.py > ../data/core_A.csv to export the CSV. Pass side-equivalent lengths in km
as arguments for a custom sweep, e.g. python3 core_A.py 5 80 300.
Each CSV row describes a complete, separate constellation of equal-area
collectors of one shape with their centres on circular Sun-synchronous orbits, 18:00 LTAN.

This is a constructive lower bound on achievable geometric capacity, not
a global packing optimum. Earth is an opaque sphere, rays are parallel
per point on the Sun. Ignore dynamics of extended bodies, atmosphere,
orbital errors, degradation, changes in solar irradiance and other belts.
For any date, phase and incident ray the apparent orbits are nested ellipses.
For orbit normal n, semimajor axis a and a unit sky direction w, the
ellipse support is a*sqrt(1-(n.w)^2). Since |n.w|<=sin(q+DELTA) and
|dn/dq.w|<=sqrt(1-(n.w)^2), its height derivative is >= b'(h)>0.
Thus differences in b bound the clearances between projected orbits below.
The roll law aligns the local x axis with the apparent along-track direction
at the solar centre. The local y axis is the outward sky normal. Each
ellipse contains a disk tangent at each point of radius rho (minimum
curvature radius >= a*c^2). Outward deviations use that disk, inward
deviations use the local supporting line. Nested row envelopes remain
separated for arbitrary relative phase, including drift between rings.
Same-ring neighbours use the chord direction, the projected tangent at
mid-phase. All other pairs are checked using the circumscribed diameter.
"""
import sys, math, csv
from math import pi, sqrt, sin, cos, asin, acos, tan, radians, hypot
# The orbits are packed below HI. BELT itself ends at 2434 km, where the projected orbits stop growing for rays from the
# edge of the Sun, but no further orbit fits there.
R, LO, HI = 6378.137, 1442., 2430.
TOP = (1.5*sqrt(398600.4418)*1.08262668e-3*R**2*365.2422*86400/(2*pi))**(2/7)
DELTA, ALPHA = radians(23.72), radians(.272)
EFF, FLUX, GAP = .30, 1361., .001  # engineering margin not included
def verify_sun():
    # Angle from the mean Sun axis to the true Sun plus angular radius.
    # Lipschitz bound 1 + (1+.0334) + max derivative of angular radius
    # with respect to M. Guard the intervals between the sampled dates.
    n = 131072
    peak = 0
    for j in range(n):
        M = 2*pi*j/n
        l = M+radians(282.9)
        L = l+.0334*sin(M)
        radius = radians(.26656)/(1-.0167*cos(M))
        assert radius < ALPHA
        peak = max(peak, acos(cos(l)*cos(L)+sin(l)*cos(radians(23.4393))*sin(L))+radius)
    assert peak+2.04*pi/n < DELTA
def q(h): return asin(((R+h)/TOP)**3.5)
def b(h): return (R+h)*cos(q(h)+DELTA)
assert cos(q(HI)+DELTA)-3.5*tan(q(HI))*sin(q(HI)+DELTA)>0
LAST = 2429.0  # 1 km below the nominal upper boundary
B = b(LAST)
C = b(HI)/(R+HI)
RHO = (R+LO)*C*C
def altitude(value):
    lo, hi = LO, HI
    for _ in range(42):
        mid=(lo+hi)/2
        if b(mid)<value: lo=mid
        else: hi=mid
    return hi

# Local vertices in units of sqrt(area). For hexagons test two orientations.
# For triangles also test alternating outward and inward tips along a ring.
hexr=sqrt(2/(3*sqrt(3)))
trir=2/sqrt(3*sqrt(3))
def polygon(n,r,phi):
    return [(r*cos(phi+2*pi*j/n),r*sin(phi+2*pi*j/n)) for j in range(n)]
SPECS={'square':['square'],'circle':['circle'],'hexagon':['hex0','hex30'],
       'triangle':['tip_out','tip_along','alternate']}
VERT={'square':[(x,y) for x in (-.5,.5) for y in (-.5,.5)],
      'hex0':polygon(6,hexr,0),'hex30':polygon(6,hexr,pi/6),
      'tip_out':polygon(3,trir,pi/2),'tip_along':polygon(3,trir,0),
      'alternate':polygon(3,trir,pi/2)+polygon(3,trir,-pi/2)}
def limits(k,d):
    if k=='circle': return (d/sqrt(pi),)*2
    # The apparent tangent changes by <= alpha/C for another incident ray,
    # and the sky normal changes by <= alpha/C + alpha.
    tx,ty = ALPHA/C,ALPHA/C+ALPHA
    inner = max(-y + abs(x)*tx + abs(y)*ty**2/2 for x,y in VERT[k])
    outer = max(hypot(RHO+d*(y+abs(x)*tx+abs(y)*ty**2/2),
                      d*(abs(x)+abs(y)*ty))-RHO for x,y in VERT[k])
    return d*inner,outer
def capacity(k,d,minor):
    circ = 1/sqrt(pi) if k=='circle' else max(hypot(*p) for p in VERT[k])
    def safe(n):
        t=pi/n
        if 2*minor*sin(2*t) <= d*(2*circ+GAP): return False
        # Change in direction of normalized projected tangent <= du/C.
        ax=(t+ALPHA)/C
        ay=ax+ALPHA
        if k=='circle': width=2*circ
        elif k=='alternate':
            # Adjacent triangles are negatives. Separating axis normal
            # to a sloped edge has x component sqrt(3)/2. Allow both
            # triangles to rotate by ay, a bound on the frame rotation.
            width=2*(trir/2+trir*ay)/(sqrt(3)/2)
        else:
            width=sum(max(s*x+abs(y)*ay+abs(x)*ax*ax/2 for x,y in VERT[k]) for s in [-1,1])
        return 2*minor*sin(t) > d*(width+GAP)
    lo,hi=4,int(10*minor/d)+20
    assert safe(lo) and not safe(hi)
    while hi-lo>1:
        m=(lo+hi)//2
        if safe(m): lo=m
        else: hi=m
    if k=='alternate':lo-=lo%2
    assert safe(lo)
    return lo

def pack(shape,d):
    # Grow the stack inwards. Track non-dominated states by remaining
    # inner boundary and satellite count. Moving a row to larger b never
    # decreases its capacity. Each row uses one of the above roll laws.
    margin=d*GAP
    choices=[(k,*limits(k,d)) for k in SPECS[shape]]
    states=[(None,0,None)]
    best=(0,None)
    while states:
        work=[]
        for edge,total,prev in states:
            for k,inner,outer in choices:
                minor=B if edge is None else edge-outer-margin
                if minor-inner<R+margin:continue
                n=capacity(k,d,minor)
                item=(minor,k,n,prev)
                work.append((minor-inner,total+n,item))
                if total+n>best[0]:best=total+n,item
        states=[]
        most=0
        for state in sorted(work,key=lambda item:item[:2],reverse=True):
            if state[1]>most:
                states.append(state)
                most=state[1]
    total,node=best
    rings=[]
    while node:
        minor,k,n,node=node
        rings.append((altitude(minor),k,n))
    assert sum(a[2] for a in rings)==total
    return total*d*d*FLUX*EFF/1e9, total,rings
def upper_square(d):
    """Necessary bound, without the extra spacing margin or roll restrictions.
    Require every relative phase between distinct circular tracks to be safe.
    On each track the gaps can vary, but all satellites orbit at equal speed.
    Select one northern-limb solar ray near the June solstice. For that ray
    the projected square contains a disk of diameter w even at arbitrary roll.
    All pairs of nested orbit curves must therefore be separated by >= w.
    Their minimum support radii (minor semiaxes) then increase by >= w.
    The innermost projected orbit needs minor radius >= R+w/2, because one
    of the two minor-axis ends is on Earth's far side. A pair with angular
    gap 2t on a ring of minor radius z can approach within 2 z sin(t).
    This bounds the count per ring for all choices of fixed angular gaps.
    """
    M=2*pi*169/365.2422
    l=M+radians(282.9)
    L=l+.0334*sin(M)
    eps=radians(23.4393)
    az=math.atan2(cos(eps)*sin(L),cos(L))-l
    alpha=radians(.26656)/(1-.0167*cos(M))
    dec=asin(sin(eps)*sin(L))+alpha
    z=(R+HI)*(cos(q(HI))*cos(az)*cos(dec)-sin(q(HI))*sin(dec))
    w=d*cos(alpha)
    rows=int((z-R)/w+.5)
    count=sum(int(pi/asin(w/(2*(z-j*w)))) for j in range(rows))
    return count*d*d*EFF*FLUX/1e9

def export(ds):
    out=csv.writer(sys.stdout)
    out.writerow(['sqrt_area_km','shape','electric_PW','solar_PW','satellites','orbits',
                  'area_per_sat_km2','altitudes_km_low_to_high','counts_per_orbit','orientation_per_orbit','square_upper_bound_PW'])
    for d in ds:
        for shape in SPECS:
            pw,n,rs=pack(shape,d)
            out.writerow([d,shape,round(pw,9) if n else '',round(pw/EFF,9) if n else '',n,len(rs),round(d*d,9),
                          '|'.join('%.8f'%r[0] for r in rs),'|'.join(str(r[2]) for r in rs),'|'.join(r[1] for r in rs),round(upper_square(d),9) if shape=='square' else ''])
if __name__=='__main__':
    verify_sun()
    export(map(float,sys.argv[1:]) if len(sys.argv)>1 else range(1,501))
