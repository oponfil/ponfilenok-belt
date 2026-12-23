# Ponfilenok Belt: eclipse-free altitudes, satellite count, power, mass, growth, film temperature. Run: python belt_orbits.py
import math as m
Re,mu,J2=6378.137,398600.4418,1.08262668e-3
Om=2*m.pi/(365.2422*86400)
def inc(a): 
    n=m.sqrt(mu/a**3); c=-Om/(1.5*n*J2*(Re/a)**2); return m.acos(c) if c>=-1 else None
eps=m.radians(23.4393)
# true sun vs mean sun: orbit node follows mean sun; scan the year
def minbeta(a,eqt=True):
    i=inc(a); best=9
    e=0.0167; 
    for d in range(0,3660):
        M=2*m.pi*d/3660; L=M+2*e*m.sin(M)+m.radians(282.9)   # true ecliptic lon
        Lm=M+m.radians(282.9)
        dec=m.asin(m.sin(eps)*m.sin(L)); ra=m.atan2(m.cos(eps)*m.sin(L),m.cos(L))
        for s in (1,):
            O=(Lm if eqt else ra)+s*m.pi/2  # node 18h
            n=(m.sin(i)*m.sin(O),-m.sin(i)*m.cos(O),m.cos(i))
            S=(m.cos(dec)*m.cos(ra),m.cos(dec)*m.sin(ra),m.sin(dec))
            best=min(best,abs(m.asin(sum(x*y for x,y in zip(n,S)))))
    return best
def ok(a,marg=0,eqt=True): return inc(a) is not None and minbeta(a,eqt)>m.asin((Re+marg)/a)
for eqt in(False,True):
  for marg in (0,100):
    hs=[h for h in range(600,5400,5) if ok(Re+h,marg,eqt)]; print('eqt',eqt,'atm',marg,hs[0],hs[-1],len(hs))
    for h in(hs[0],hs[-1]): print('  ',h,'i',round(m.degrees(inc(Re+h)),1),'betamin',round(m.degrees(minbeta(Re+h,eqt)),1))
for lo,hi in((1400,3300),(1450,3200),(1400,3200),(1500,3100)):
    shells=[lo+5*k for k in range(int((hi-lo)/5)+1)]
    N=sum(2*m.pi*(Re+h)/2 for h in shells); S=1361e6
    for eta in(.27,.30): 
        P=N*S*eta; print(lo,hi,len(shells),'N %.3g'%N,'sun %.3g'%(N*S),'eta',eta,'P %.3g'%P,'K %.3f'%((m.log10(P)-6)/10),'mass Gt@1kW/kg %.2f'%(P/1000/1e12))
h=1400;print('first orbit sats',m.pi*(Re+h),'P TW',m.pi*(Re+h)*1361e6*.27/1e12)
for P in (4e15,4.4e15): print('yrs from 50GW at 10%/yr to',P, m.log(P/50e9)/m.log(1.1), '15%',m.log(P/50e9)/m.log(1.15))
# replacement life: growth with lifetime
sb=5.670e-8
for T in (300,330,350): print('two-sided radiator eps .9 W/m2',T,2*.9*sb*T**4)
# equilibrium temp of sheet absorbing a=.9, all heat reradiated both sides (compute onboard)
print('sheet T',(.9*1361/(2*.9*sb))**.25)
# relative speed between adjacent shells/ plane differential; solar pressure
print('a_srp m/s2 at 0.37kg/m2',1361/3e8/.37, '5km shell overtaking m/s',2*m.pi)
a=Re+2300; n=m.sqrt(mu/a**3); print('drift km/day per 5km', 1.5*n*5*86400, 'di deg per 5 km', m.degrees(inc(a+5)-inc(a)))
print('world primary ~19.6TW ratio', 4e15/19.6e12, 'intercept Earth 1.74e17 ratio',4e15/1.74e17)
