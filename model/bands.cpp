// Ponfilenok Belt | Equal Sun-facing squares on all enabled orbital bands
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread bands.cpp -o bands
// Run:   ./bands ../data/core_A.csv ../data/large.bin > ../data/bands.bin
// Add after the two files:
//        print 200        (one size as text)
//        check 200 40     (test one date with real squares)
//        range 2001 3035  (only these sizes, same format)
//        layout 1 layout.txt  (annual light with the orbits of ../tests/pressure_layout.js)
//
// Layout. BELT keeps the unshaded packing of core_A.py up to 141 km and the single
// exact orbit of large.cpp from 142 km. The other bands use the same panels with the
// tightest gaps that occur in BELT for any side from 1 to 3035 km: at least 24% of the side
// between neighbours on one orbit and 113% between neighbouring orbits.
//   Orbit step: sqrt(2)+1.13 sides, both ways from the outermost and innermost BELT
//   orbits. Any two squares then stay apart for all rolls and relative phases.
//   Count: the largest n with 2a sin(t) >= side*(cos(t)+sin(t)+.24), t = pi/n.
//   Letters go by altitude: A is the lower belt, B is BELT. The files number them 0 = B, 1 = A, 2 = C, 3 = D.
//   A continues the nested stack of BELT, so its orbits also keep the projected
//   clearance of core_A.py. A and B never shade themselves or each other.
//   No panel edge comes closer than 800 km to the surface, because of the drag of the air. Orbits that would break
//   this are left out, so A is empty for large squares.
//   C and D cannot avoid shading, because their projected orbits cross.
//
// Light. Orbits have different periods, so relative phases are uniform over time.
// The result is the expected value over these phases, for each of 45 dates:
// the received share of each band, and the light diverted from Earth. For a sample
// point on a panel and a sample ray from the solar disk, an orbit in front covers the
// line of sight with probability p = n*side/(2 pi |dP/du|) if the point lies within
// half a side of its projected path. Orbits are independent, so shares multiply.
// Where a path bends sharply compared with the panel, p is integrated over the phase
// of the real squares. The panel's own orbit is tested square by square.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr double R=6378.137,TOP=12352.49483676733,PI=M_PI,T=2*M_PI,D=M_PI/180;
constexpr double DELTA=23.72*D,ALPHA=.272*D,GAP=.001,ALONG=.24,ACROSS=1.13,FLOOR=800;
constexpr int DATES=45,SAMPLES=24000;
double q(double h){return asin(pow((R+h)/TOP,3.5));}
double b(double h){return (R+h)*cos(q(h)+DELTA);}  // smallest apparent radius in the year
struct Ring{double h,a,s,c;int n,band;};
Ring ring(double h,int n){double s=pow((R+h)/TOP,3.5);return {h,R+h,s,sqrt(1-s*s),n,h<1442?1:h<2434?0:h<3272?2:3};}
int fill(double d,double a){
 int n=int(T*a/d);
 for(;n>=4;--n){double t=PI/n;if(2*a*sin(t)>=d*(cos(t)+sin(t)+ALONG))return n;}
 return 0;
}
struct Sun{double dec,az,alpha;};
// Sunlight relative to its value at the mean distance, from Kepler's equation.
double flux(double k){const double e=.0167,M=T*k/180;double E=M;for(int i=0;i<9;i++)E=M+e*sin(E);return pow(1-e*cos(E),-2);}
Sun sun(double k){ // k in 0..180
 const double e=23.4393*D,M=T*k/180,l=M+282.9*D,L=l+.0334*sin(M);
 return {asin(sin(e)*sin(L)),atan2(cos(e)*sin(L),cos(L))-l,.26656*D/(1-.0167*cos(M))};
}
// Lowest altitude of any point of the squares of orbit h, over the year and all phases.
double lowest(double h,double d){
 const Ring g=ring(h,0);double near=1e18;
 for(int k=0;k<180;k++){
  const Sun w=sun(k);const double ca=cos(w.az),sa=sin(w.az),cd=cos(w.dec),sd=sin(w.dec);
  const double ux=-sa*g.s,uy=-sd*ca*g.s+cd*g.c,uz=cd*ca*g.s+sd*g.c,vx=ca,vy=-sd*sa,vz=cd*sa;
  for(int i=0;i<720;i++){
   const double S=sin(T*i/720),C=cos(T*i/720);double tx=ux*C-vx*S,ty=uy*C-vy*S;const double l=hypot(tx,ty);tx/=l;ty/=l;
   const double X=g.a*(ux*S+vx*C),Y=g.a*(uy*S+vy*C),Z=g.a*(uz*S+vz*C);
   const double x=max(0.,fabs(X*tx+Y*ty)-d/2),y=max(0.,fabs(Y*tx-X*ty)-d/2);near=min(near,x*x+y*y+Z*Z);
  }
 }
 return sqrt(near)-R;
}
vector<Ring> layout(int d,const vector<pair<double,int>>&core){
 vector<Ring> v;for(auto [h,n]:core)v.push_back(ring(h,n));
 const double step=(sqrt(2.)+ACROSS)*d;
 // As in core_A.py, which packs BELT below 2430 km. The limit of BELT, 2434 km, leaves no room for another orbit.
 const double C=b(2430)/(R+2430),rho=(R+FLOOR)*C*C,tx=ALPHA/C,ty=tx+ALPHA;
 const double inner=d*(.5+.5*tx+.25*ty*ty),outer=hypot(rho+inner,d*(.5+.5*ty))-rho;
 for(double h=v[0].h;;){
  double goal=b(h)-inner-outer-d*GAP,next=h-step;
  if(b(next)>goal){double lo=0,hi=next;for(int i=0;i<60;i++){double m=(lo+hi)/2;(b(m)<goal?lo:hi)=m;}next=lo;}
  // The first orbit of A also stays below the lower edge of BELT.
  h=min(next,1442-1e-6);if(h<FLOOR||(h<FLOOR+.75*d&&lowest(h,d)<FLOOR))break;
  v.insert(v.begin(),ring(h,fill(d,R+h)));
 }
 for(double h=max(v.back().h+step,2434.);h<TOP-R;h+=step)v.push_back(ring(h,fill(d,R+h)));
 return v;
}
struct V3{double x,y,z;};
double dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Frame{V3 u,v,w;};
Frame facing(double dec,double az){return {{-sin(az),cos(az),0},{-sin(dec)*cos(az),-sin(dec)*sin(az),cos(dec)},{cos(dec)*cos(az),cos(dec)*sin(az),sin(dec)}};}
V3 ray(const Frame&f,double x,double y){V3 r={f.w.x+x*f.u.x+y*f.v.x,f.w.y+x*f.u.y+y*f.v.y,f.w.z+x*f.u.z+y*f.v.z};double l=sqrt(dot(r,r));return {r.x/l,r.y/l,r.z/l};}
V3 at(const Ring&g,double s,double c){return {g.a*g.s*s,g.a*c,g.a*g.c*s};}
// Panel centre plus offsets x along the projected tangent and y across it.
V3 panel(const Ring&g,const Frame&f,double u,double x,double y){
 double s=sin(u),c=cos(u);V3 p=at(g,s,c),t={g.s*c,-s,g.c*c};
 double tx=dot(t,f.u),ty=dot(t,f.v),l=hypot(tx,ty);tx/=l;ty/=l;
 double p1=x*tx-y*ty,p2=x*ty+y*tx;
 return {p.x+p1*f.u.x+p2*f.v.x,p.y+p1*f.u.y+p2*f.v.y,p.z+p1*f.u.z+p2*f.v.z};
}
// share[band][mask]: received. night[band][mask]: also received if Earth cast no shadow.
// self[band][mask]: also received if the band did not shade itself.
struct Result{double share[4][16],night[4][16],self[4][16],earth[16],shadow[4];};
// Share of phases for which one of the n squares of orbit o covers the point p + t*r, t > 0.
double covered(const Ring&o,const Frame&f,V3 p,V3 r,double d,double X,double Y,V3 U,V3 V){
 const int m=max(12,int(ceil(T*o.a/(o.n*d)*12))),N=o.n*m;const double du=T/N;
 static thread_local vector<char> on;on.assign(m,0);
 const double face=dot(r,f.w),reach=.75*d;
 // Only phases whose projection lies near the sight line can contribute.
 const double ex=o.s*U.x+o.c*U.z,gx=U.y,amp=o.a*hypot(ex,gx),mid=atan2(ex,gx);
 if(fabs(X)>amp+reach)return 0;
 const double lo=acos(min(1.,(X+reach)/amp)),hi=acos(max(-1.,(X-reach)/amp));
 for(int side=0;side<2;side++){
  const int from=floor((mid+(side?-hi:lo))/du),to=ceil((mid+(side?-lo:hi))/du);
  const double cs=cos(du),sn=sin(du);double c=cos(from*du),q=sin(from*du);
  for(int i=from;i<=to;i++){
   double C=c,S=q;c=C*cs-S*sn;q=S*cs+C*sn;
   const int slot=(i%m+m)%m;if(on[slot])continue;
   V3 g=at(o,S,C);if(fabs(dot(g,V)-Y)>reach)continue;
   V3 e={g.x-p.x,g.y-p.y,g.z-p.z};double l=dot(e,f.w)/face;if(l<=0)continue;
   V3 h={l*r.x-e.x,l*r.y-e.y,l*r.z-e.z},t={o.s*C,-S,o.c*C};
   double tx=dot(t,f.u),ty=dot(t,f.v),w=hypot(tx,ty),hx=dot(h,f.u),hy=dot(h,f.v);
   if(fabs(hx*tx+hy*ty)<.5*d*w&&fabs(hy*tx-hx*ty)<.5*d*w)on[slot]=1;
  }
 }
 int k=0;for(char x:on)k+=x;return double(k)/m;
}
bool shaded(const Ring&g,const Frame&f,V3 p,V3 r,double d,double u){
 const double face=dot(r,f.w);
 for(int k=1;k<g.n;k++){
  double v=u+T*k/g.n,S=sin(v),C=cos(v);V3 c=at(g,S,C),e={c.x-p.x,c.y-p.y,c.z-p.z};double l=dot(e,f.w)/face;if(l<=0)continue;
  V3 h={l*r.x-e.x,l*r.y-e.y,l*r.z-e.z},t={g.s*C,-S,g.c*C};
  double tx=dot(t,f.u),ty=dot(t,f.v),w=hypot(tx,ty),hx=dot(h,f.u),hy=dot(h,f.v);
  if(fabs(hx*tx+hy*ty)<.5*d*w&&fabs(hy*tx-hx*ty)<.5*d*w)return true;
 }
 return false;
}
double frac(double x){return x-floor(x);}
Result expected(const vector<Ring>&v,int d,double date,int samples){
 Result out={};Sun s=sun(date);Frame f=facing(s.dec,s.az);
 double total[4]={};vector<int> member[4];
 for(int i=0;i<(int)v.size();i++){total[v[i].band]+=v[i].n;member[v[i].band].push_back(i);}
 const int K=v.size();
 for(int band=0;band<4;band++)if(!member[band].empty()){
  auto &m=member[band];double run=0;size_t j=0;
  const double unit=1./samples,power=total[band]*d*d/(PI*R*R);
  for(int k=0;k<samples;k++){
   // Low-discrepancy samples: orbit weighted by panels, phase, position, ray.
   double pick=(k+.5)*unit*total[band];while(j+1<m.size()&&run+v[m[j]].n<pick)run+=v[m[j++]].n;
   const Ring&g=v[m[j]];
   double u=T*frac(k*.8566748838545029),ox=d*(frac(k*.733891856627126+.5)-.5),oy=d*(frac(k*.6287067210378087+.5)-.5);
   double e=s.alpha*sqrt(frac(k*.5385972572236101+.5)),w=T*frac(k*.46139168);
   V3 p=panel(g,f,u,ox,oy),r=ray(f,e*cos(w),e*sin(w));
   // Sky frame of this ray.
   double h=hypot(r.x,r.y);V3 U={-r.y/h,r.x/h,0},V={-r.z*r.x/h,-r.z*r.y/h,h};
   double X=dot(p,U),Y=dot(p,V),Z=dot(p,r),far=X*X+Y*Y;
   const bool eclipsed=Z<0&&far<R*R;if(eclipsed)out.shadow[band]+=unit;
   // Own orbit: evenly spaced squares overlap only where the path is foreshortened.
   double su=sin(u),cu=cos(u),lx=g.a*(g.s*cu*U.x-su*U.y+g.c*cu*U.z),ly=g.a*(g.s*cu*V.x-su*V.y+g.c*cu*V.z);
   // Few squares: test each of them. A and B never overlap on their own orbit.
   const bool each=g.n<=400;
   double own=band<2?1:each?!shaded(g,f,p,r,d,u):min(1.,T*hypot(lx,ly)/(g.n*double(d)));
   double open[4]={1,1,1,1};open[band]=own;
   for(int i=0;i<K;i++){
    const Ring&o=v[i];
    double ex=o.s*U.x+o.c*U.z,ey=o.s*V.x+o.c*V.z,gx=U.y,gy=V.y,det=ex*gy-gx*ey;
    double S=(X*gy-gx*Y)/det,C=(ex*Y-ey*X)/det,len=sqrt(S*S+C*C),q0=len/o.a; // q0 = distance / orbit radius
    S/=len;C/=len;
    double tx=ex*C-gx*S,ty=ey*C-gy*S,speed=sqrt(tx*tx+ty*ty),lean=fabs(X*ty-Y*tx)/speed;
    // Smallest curvature radius of the projected ellipse is a*axis^2.
    if(i!=m[j]&&fabs(det)<sqrt(3.*d/o.a)){open[o.band]*=1-covered(o,f,p,r,d,X,Y,U,V);continue;}
    if(i==m[j]&&(each||band<2))continue;
    double p0=min(1.,o.n*double(d)/(T*o.a*speed));
    double z=o.a*((o.s*r.x+o.c*r.z)*S+r.y*C);
    if(i!=m[j]&&z>Z&&fabs(1-1/q0)*lean<.5*d)open[o.band]*=1-p0;
    // Opposite side of a nearly edge-on orbit.
    if(-z>Z&&(1+1/q0)*lean<.5*d)open[o.band]*=1-p0;
   }
   for(int mask=1;mask<16;mask++)if(mask>>band&1){
    double t=1,rest=1;for(int c=0;c<4;c++)if(mask>>c&1){t*=open[c];if(c!=band)rest*=open[c];}
    if(eclipsed){out.night[band][mask]+=t*unit;continue;}
    out.share[band][mask]+=t*unit;out.self[band][mask]+=rest*(1-open[band])*unit;
    if(far<R*R)out.earth[mask]+=t*unit*power;
   }
  }
 }
 return out;
}
// Independent test: individual squares at random relative phases, exact overlap tests.
Result squares(const vector<Ring>&v,int d,double date,int trials,int rays){
 Result out={};Sun s=sun(date);Frame f=facing(s.dec,s.az);mt19937 gen(7);uniform_real_distribution<double> rnd(0,1);
 vector<int> start;int N=0;vector<double> total(4);for(auto &g:v){start.push_back(N);N+=g.n;total[g.band]+=g.n;}
 struct P{V3 c,x,y;int band;};vector<P> a(N);
 for(int t=0;t<trials;t++){
  for(size_t i=0;i<v.size();i++){double phi=T*rnd(gen);for(int k=0;k<v[i].n;k++){
   double u=phi+T*k/v[i].n;V3 c=panel(v[i],f,u,0,0),x=panel(v[i],f,u,1,0),y=panel(v[i],f,u,0,1);
   a[start[i]+k]={c,{x.x-c.x,x.y-c.y,x.z-c.z},{y.x-c.x,y.y-c.y,y.z-c.z},v[i].band};}}
  for(int band=0;band<4;band++)if(total[band]>0)for(int k=0;k<rays;k++){
   int i;do i=int(rnd(gen)*N);while(a[i].band!=band);
   double ox=d*(rnd(gen)-.5),oy=d*(rnd(gen)-.5),e=s.alpha*sqrt(rnd(gen)),w=T*rnd(gen),unit=1./(trials*double(rays));
   V3 r=ray(f,e*cos(w),e*sin(w)),p={a[i].c.x+ox*a[i].x.x+oy*a[i].y.x,a[i].c.y+ox*a[i].x.y+oy*a[i].y.y,a[i].c.z+ox*a[i].x.z+oy*a[i].y.z};
   double z=dot(p,r),far=dot(p,p)-z*z;const bool eclipsed=z<0&&far<R*R;if(eclipsed)out.shadow[band]+=unit;
   int hit=0;double face=dot(r,f.w);
   for(int j=0;j<N;j++)if(j!=i&&!(hit>>a[j].band&1)){
    V3 g={a[j].c.x-p.x,a[j].c.y-p.y,a[j].c.z-p.z};double l=dot(g,f.w)/face;if(l<=0)continue;
    V3 m={l*r.x-g.x,l*r.y-g.y,l*r.z-g.z};
    if(fabs(dot(m,a[j].x))<.5*d&&fabs(dot(m,a[j].y))<.5*d)hit|=1<<a[j].band;
   }
   for(int mask=1;mask<16;mask++)if(!eclipsed&&(mask>>band&1)&&(mask&hit)==1<<band)out.self[band][mask]+=unit;
   for(int mask=1;mask<16;mask++)if((mask>>band&1)&&!(mask&hit)){if(eclipsed){out.night[band][mask]+=unit;continue;}out.share[band][mask]+=unit;if(far<R*R)out.earth[mask]+=unit*total[band]*d*d/(PI*R*R);}
  }
 }
 return out;
}
// Largest side whose edges stay 800 km above the surface on the BELT orbit, see large.cpp.
constexpr int TOPSIDE=3035,SINGLE=142;
map<int,vector<pair<double,int>>> readCore(const char*name,const char*single){
 map<int,vector<pair<double,int>>> core;ifstream in(name);string line;getline(in,line);
 while(getline(in,line)){
  vector<string> f;string x;stringstream s(line);while(getline(s,x,','))f.push_back(x);
  int d=atoi(f[0].c_str());if(f[1]!="square"||d>=SINGLE)continue;
  stringstream hs(f[7]),ns(f[8]);string h,n;while(getline(hs,h,'|')&&getline(ns,n,'|'))core[d].push_back({atof(h.c_str()),atoi(n.c_str())});
 }
 ifstream one(single,ios::binary);int32_t n;for(int d=SINGLE;one.read((char*)&n,4);d++){core[d]={{2429,n}};one.ignore(360*4);}
 return core;
}
// Stored masks per band. A and B do not shade each other, so they need only C and D.
const vector<int> KEEP[4]={{1,5,9,13},{2,6,10,14},{4,5,6,7,12,13,14,15},{8,9,10,11,12,13,14,15}};
int main(int argc,char**argv){
 if(argc<3)return 1;
 auto core=readCore(argv[1],argv[2]);argc--;argv++;if(core.size()!=TOPSIDE)return 1;
 int lo=1,hi=TOPSIDE;
 if(argc>4&&!strcmp(argv[2],"range")){lo=max(1,atoi(argv[3]));hi=min(TOPSIDE,atoi(argv[4]));}
 else if(argc>4&&!strcmp(argv[2],"layout")){
  // Light of bands with fewer orbits under light pressure, as circles, to compare with the estimate of the page.
  const int d=atoi(argv[3]);ifstream in(argv[4]);size_t n=0;double skip;in>>n;for(int i=0;i<4;i++)in>>skip;vector<Ring> v;
  for(size_t i=0;i<n;i++){double h;int m;in>>h>>m;for(int j=0;j<128;j++)in>>skip;v.push_back(ring(h,m));}
  if(!in||v.empty())return 1;vector<Result> all(DATES);atomic<int> next{0};vector<thread> pool;
  for(int i=max(1,int(thread::hardware_concurrency())-2);i--;)pool.emplace_back([&]{for(int k;(k=next++)<DATES;)all[k]=expected(v,d,k*180./DATES,SAMPLES);});for(auto&t:pool)t.join();
  for(int m:{1,2,4,8,7,15}){printf("mask %2d",m);double earth=0;for(int k=0;k<DATES;k++)earth+=all[k].earth[m]*flux(k*180./DATES)/DATES;
   for(int c=0;c<4;c++)if(m>>c&1){double got=0,own=0;for(int k=0;k<DATES;k++){const double w=flux(k*180./DATES)/DATES;got+=w*all[k].share[c][m];own+=w*all[k].self[c][m];}printf("  %c %.4f, itself +%.4f","BACD"[c],got,own);}
   printf("  Earth -%.3f%%\n",100*earth);}
  return 0;
 }
 else if(argc>3){
  int d=atoi(argv[3]);auto v=layout(d,core[d]);double n[4]={},o[4]={};for(auto &g:v){n[g.band]+=g.n;o[g.band]++;}
  if(!strcmp(argv[2],"check")){
   double date=argc>4?atof(argv[4]):40;auto x=expected(v,d,date,200000),y=squares(v,d,date,argc>5?atoi(argv[5]):400,argc>6?atoi(argv[6]):250);
   for(int c=0;c<4;c++)if(n[c])for(int m:{1<<c,15})printf("d=%d date=%g band %c mask %2d expected %.4f squares %.4f without Earth +%.4f +%.4f, itself +%.4f +%.4f\n",d,date,"BACD"[c],m,x.share[c][m],y.share[c][m],x.night[c][m],y.night[c][m],x.self[c][m],y.self[c][m]);
   printf("d=%d date=%g earth %.5f %.5f shadow A %.4f %.4f D %.4f %.4f\n",d,date,x.earth[15],y.earth[15],x.shadow[1],y.shadow[1],x.shadow[3],y.shadow[3]);return 0;
  }
  Result mean={};for(int k=0;k<DATES;k++){auto r=expected(v,d,k*180./DATES,SAMPLES);for(size_t i=0;i<sizeof(Result)/8;i++)((double*)&mean)[i]+=((double*)&r)[i]/DATES;}
  printf("d=%d orbits %g %g %g %g panels %.0f %.0f %.0f %.0f\n",d,o[0],o[1],o[2],o[3],n[0],n[1],n[2],n[3]);
  for(int m:{1,2,4,8,3,5,7,15}){double p=0,a=0;printf(" mask %2d",m);for(int c=0;c<4;c++)if(m>>c&1){double g=n[c]*d*d*1.361e-6*.3;a+=g;p+=g*mean.share[c][m];printf("  %c %.4f","BACD"[c],mean.share[c][m]);}printf("  electric %.3f PW, use %.1f%%, Earth -%.2f%%\n",p,100*p/a,100*mean.earth[m]);}
  return 0;
 }
 // File: for each side 1..TOPSIDE: int32 orbit count; per orbit float64 altitude, int32 panels;
 // annual float32 Earth shadow share of each band, weighted by the sunlight of the date
 // (1 = the value at the mean distance from the Sun); 24 float32 weighted in the same way:
 // the share that each band would also receive if Earth cast no shadow, for its KEEP masks;
 // 24 float32: the same if the band did not shade itself;
 // 45 dates of 39 uint16.
 vector<string> blocks(hi+1);atomic<int> next{lo};
 auto work=[&]{for(int d;(d=next++)<=hi;){
  auto v=layout(d,core[d]);string s;auto put=[&](const void*p,size_t n){s.append((const char*)p,n);};
  int32_t K=v.size();put(&K,4);for(auto &g:v){put(&g.h,8);int32_t n=g.n;put(&n,4);}
  float shadow[4]={},night[4][8]={},self[4][8]={};string table;
  for(int k=0;k<DATES;k++){
   auto r=expected(v,d,k*180./DATES,SAMPLES);
   auto word=[&](double x){if(!(x>=0&&x<=1.00001))abort();uint16_t w=min(65535.,round(x*65535));table.append((char*)&w,2);};
   for(int c=0;c<4;c++){shadow[c]+=r.shadow[c]*flux(k*180./DATES)/DATES;for(size_t i=0;i<KEEP[c].size();i++){int m=KEEP[c][i];word(r.share[c][m]);const double w=flux(k*180./DATES)/DATES;night[c][i]+=r.night[c][m]*w;self[c][i]+=r.self[c][m]*w;}}
   for(int m=1;m<16;m++)word(4*r.earth[m]);
  }
  put(shadow,16);for(int c=0;c<4;c++)put(night[c],4*KEEP[c].size());for(int c=0;c<4;c++)put(self[c],4*KEEP[c].size());blocks[d]=s+table;
 }};
 vector<thread> pool;int cores=max(1,int(thread::hardware_concurrency())-2);for(int i=0;i<cores;i++)pool.emplace_back(work);for(auto &t:pool)t.join();
 for(auto &s:blocks)fwrite(s.data(),1,s.size(),stdout);
}
