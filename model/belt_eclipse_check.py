# Independent brute-force check of eclipses and the sunlit fraction of the full 600-5300 km belt. Run: python belt_eclipse_check.py belt_orbits.py
import math as m,runpy,io,contextlib,sys
with contextlib.redirect_stdout(io.StringIO()): g=runpy.run_path(sys.argv[1])
Re,inc,Om=g['Re'],g['inc'],g['Om']; eps=g['eps']; mu=g['mu']
# independent brute force: march points round the orbit, cylinder shadow
def sunlit(h,nd=366,nu=360):
    a=Re+h;i=inc(a);lit=tot=0;worst=0
    for d in range(nd):
        M=2*m.pi*d/nd;L=M+.0334*m.sin(M)+m.radians(282.9);O=M+m.radians(282.9)+m.pi/2
        S=(m.cos(L),m.cos(eps)*m.sin(L),m.sin(eps)*m.sin(L)); dk=0
        for k in range(nu):
            u=2*m.pi*k/nu
            r=(a*(m.cos(O)*m.cos(u)-m.sin(O)*m.sin(u)*m.cos(i)),a*(m.sin(O)*m.cos(u)+m.cos(O)*m.sin(u)*m.cos(i)),a*m.sin(u)*m.sin(i))
            p=sum(x*y for x,y in zip(r,S))
            if p<0 and a*a-p*p<Re*Re: dk+=1
        worst=max(worst,dk/nu*2*m.pi*m.sqrt(a**3/mu)/60); lit+=nu-dk;tot+=nu
    return lit/tot,worst
for h in (600,1000,1300,1380,1400,2000,3000,3300,3340,3500,4000,4500,5000,5300): print(h,'lit %.4f worst eclipse %.1f min'%sunlit(h))
hs=range(600,5301,100); w=[(Re+h,sunlit(h,122,180)[0]) for h in hs]
f=sum(a*x for a,x in w)/sum(a for a,_ in w); N=sum(m.pi*(Re+600+5*k) for k in range(941)); P=N*1361e6*.27*f
print('full belt lit',f,'N',N,'P',P,'K',(m.log10(P)-6)/10)
print('K base',(m.log10(3.84e15)-6)/10,'one sat MW',1361*.27)
