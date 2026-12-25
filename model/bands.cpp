// Ponfilenok Belt | Sunlight on the panels of all belts and the shade between them
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread bands.cpp -o bands
// Run:   ./bands ../data/layout.bin > ../data/bands.bin
// Add after the file:
//        print 100              (one area in km2 as text)
//        check 100 40           (test one date with real outlines)
//        orbits layout.txt      (annual light with the orbits of ../tests/pressure_layout.js)
//
// The orbits come from layout.cpp, the shape and the turn of the panels from panel.hpp. Letters go by altitude: A is the lower
// belt, B is BELT. The files number them 0 = B, 1 = A, 2 = C, 3 = D. A and B never shade themselves or each other.
//
// Light. Orbits have different periods, so relative phases are uniform over time.
// The result is the expected value over these phases, for each of 45 dates:
// the received share of each band, and the light diverted from Earth. For a sample
// point on a panel and a sample ray from the solar disk, an orbit in front covers the
// line of sight with probability p = n*w/(2 pi |dP/du|), where w is the width of its turned panels, along the path, at the
// distance of the point from the path. Orbits are independent, so shares multiply.
// Where a path bends sharply compared with the panel, p is integrated over the phase
// of the real outlines. The neighbours on the panel's own orbit are tested one by one.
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
#include "panel.hpp"
using namespace std;
constexpr double PI=M_PI;constexpr int DATES=45,SAMPLES=60000,FEWER=24000; // samples per belt and date for the main areas and for the others
const Panel panel;
struct Sun{double dec,az,alpha;};
// Sunlight relative to its value at the mean distance, from Kepler's equation.
double flux(double k){const double e=.0167,M=T*k/180;double E=M;for(int i=0;i<9;i++)E=M+e*sin(E);return pow(1-e*cos(E),-2);}
Sun sun(double k){ // k in 0..180
 const double e=23.4393*D,M=T*k/180,l=M+282.9*D,L=l+.0334*sin(M);
 return {asin(sin(e)*sin(L)),atan2(cos(e)*sin(L),cos(L))-l,.26656*D/(1-.0167*cos(M))};
}
using V3=Vec;
struct Frame{V3 u,v,w;};
Frame facing(double dec,double az){return {{-sin(az),cos(az),0},{-sin(dec)*cos(az),-sin(dec)*sin(az),cos(dec)},{cos(dec)*cos(az),cos(dec)*sin(az),sin(dec)}};}
V3 ray(const Frame&f,double x,double y){V3 r={f.w.x+x*f.u.x+y*f.v.x,f.w.y+x*f.u.y+y*f.v.y,f.w.z+x*f.u.z+y*f.v.z};double l=sqrt(dot(r,r));return {r.x/l,r.y/l,r.z/l};}
// An orbit on one date: "turn" is the turn of its panels at the ends of the long axis, s2 as in panel.hpp.
struct Orb:Track{double turnNow,s2;Orb(const Track&t,double M,V3 sun):Track(t){const double z=dot(normal,sun);s2=1-z*z;turnNow=turn(M,s2);}};
V3 at(const Orb&g,double s,double c){return {g.a*g.s*s,g.a*c,g.a*g.c*s};}
V3 along(const Orb&g,double s,double c){return {g.s*c,-s,g.c*c};}
Sides sides(const Orb&g,const Frame&f,double s,double c){return sidesOf(along(g,s,c),g.normal,f.w,[&](double){return g.turnNow;});}
// Width of a turned panel along the path of its orbit, y to the left of the path. Per root of the area.
double width(double turn,double y){
 const double c=cos(turn),s=sin(turn);double lo=1e9,hi=-1e9;V3 q[4];int k=0;for(auto [p,r]:{pair{-.5,-.5},{.5,-.5},{.5,.5},{-.5,.5}}){const double X=panel.pointX(p,r),Y=panel.pointY(r);q[k++]={X*c-Y*s,X*s+Y*c,0};}
 for(k=0;k<4;k++){const V3 a=q[k],b=q[(k+1)%4];if((a.y-y)*(b.y-y)>0||a.y==b.y)continue;const double x=a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y);lo=min(lo,x);hi=max(hi,x);}
 return max(0.,hi-lo);
}
bool hits(const Orb&g,const Frame&f,double S,double C,V3 h,double root){const Sides e=sides(g,f,S,C);return panel.covers(dot(h,e.x)/root,dot(h,e.y)/root);}
// share[band][mask]: received. night[band][mask]: also received if Earth cast no shadow.
// self[band][mask]: also received if the band did not shade itself.
struct Result{double share[4][16],night[4][16],self[4][16],earth[16],shadow[4];};
// Share of phases for which one of the n panels of orbit o covers the point p + t*r, t > 0.
double covered(const Orb&o,const Frame&f,V3 p,V3 r,double d,double X,double Y,V3 U,V3 V){
 const int m=max(12,int(ceil(T*o.a/(o.n*d)*12))),N=o.n*m;const double du=T/N;
 static thread_local vector<char> on;on.assign(m,0);
 const double face=dot(r,f.w),reach=1.02*panel.radius()*d;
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
   V3 h={l*r.x-e.x,l*r.y-e.y,l*r.z-e.z};
   if(dot(h,h)<reach*reach&&hits(o,f,S,C,h,d))on[slot]=1;
  }
 }
 int k=0;for(char x:on)k+=x;return double(k)/m;
}
// True if another panel of the same orbit is in front. Where the orbit is seen almost from the edge many can be, but the nearest
// ones are enough.
bool shaded(const Orb&g,const Frame&f,V3 p,V3 r,double d,double u){
 const double face=dot(r,f.w),reach=panel.radius()*d;const int far=min(g.n/2,60);
 const auto test=[&](double v){
  const double S=sin(v),C=cos(v);V3 c=at(g,S,C),e={c.x-p.x,c.y-p.y,c.z-p.z};double l=dot(e,f.w)/face;if(l<=0)return false;
  V3 h={l*r.x-e.x,l*r.y-e.y,l*r.z-e.z};return dot(h,h)<reach*reach&&hits(g,f,S,C,h,d);
 };
 for(int k=1;k<=far;k++)if(test(u+T*k/g.n)||test(u-T*k/g.n))return true;
 // The far side of the orbit can also be in front.
 if(far<g.n/2){const double w=atan2(g.s*r.x+g.c*r.z,r.y),v0=2*w+PI-u;const int k0=lround((v0-u)*g.n/T);for(int k=k0-60;k<=k0+60;k++)if(k%g.n&&test(u+T*k/g.n))return true;}
 return false;
}
double frac(double x){return x-floor(x);}
Result expected(const vector<Track>&tracks,double d,double date,int samples){
 Result out={};Sun s=sun(date);Frame f=facing(s.dec,s.az);vector<Orb> v;for(auto&t:tracks)v.emplace_back(t,T*date/180,f.w);
 double total[4]={};vector<int> member[4];
 for(int i=0;i<(int)v.size();i++){total[v[i].band]+=v[i].n;member[v[i].band].push_back(i);}
 const int K=v.size();
 for(int band=0;band<4;band++)if(!member[band].empty()){
  auto &m=member[band];double run=0;size_t j=0;
  const double unit=1./samples,power=total[band]*d*d/(PI*R*R);
  for(int k=0;k<samples;k++){
   // Low-discrepancy samples: orbit weighted by panels, phase, position, ray.
   double pick=(k+.5)*unit*total[band];while(j+1<m.size()&&run+v[m[j]].n<pick)run+=v[m[j++]].n;
   const Orb&g=v[m[j]];
   double u=T*frac(k*.8566748838545029),ox=frac(k*.733891856627126+.5)-.5,oy=frac(k*.6287067210378087+.5)-.5;
   double e=s.alpha*sqrt(frac(k*.5385972572236101+.5)),w=T*frac(k*.46139168);
   const Sides on=sides(g,f,sin(u),cos(u));V3 p=at(g,sin(u),cos(u))+on.x*(d*::panel.pointX(ox,oy))+on.y*(d*::panel.pointY(oy)),r=ray(f,e*cos(w),e*sin(w));
   // Sky frame of this ray.
   double h=hypot(r.x,r.y);V3 U={-r.y/h,r.x/h,0},V={-r.z*r.x/h,-r.z*r.y/h,h};
   double X=dot(p,U),Y=dot(p,V),Z=dot(p,r),far=X*X+Y*Y;
   const bool eclipsed=Z<0&&far<R*R;if(eclipsed)out.shadow[band]+=unit;
   // A and B never overlap on their own orbit.
   double own=band<2?1:!shaded(g,f,p,r,d,u);
   double open[4]={1,1,1,1};open[band]=own;
   for(int i=0;i<K;i++){
    const Orb&o=v[i];
    double ex=o.s*U.x+o.c*U.z,ey=o.s*V.x+o.c*V.z,gx=U.y,gy=V.y,det=ex*gy-gx*ey;
    double S=(X*gy-gx*Y)/det,C=(ex*Y-ey*X)/det,len=sqrt(S*S+C*C),q0=len/o.a; // q0 = distance / orbit radius
    S/=len;C/=len;
    double tx=ex*C-gx*S,ty=ey*C-gy*S,speed=sqrt(tx*tx+ty*ty),lean=fabs(X*ty-Y*tx)/speed;
    // Smallest curvature radius of the projected ellipse is a*axis^2.
    if(i==m[j])continue;
    if(fabs(det)<sqrt(3.*d*panel.side/o.a)){open[o.band]*=1-covered(o,f,p,r,d,X,Y,U,V);continue;}
    if((1-1/q0)*(1-1/q0)*lean*lean>d*d)continue;
    // Distance of the point to the left of the path, on the near and on the opposite side of the orbit.
    const double z=o.a*((o.s*r.x+o.c*r.z)*S+r.y*C),left=(tx*Y-ty*X)/speed,vs=dot(along(o,S,C),f.w),now=o.turnNow*min(1.,vs*vs/o.s2),most=o.n*d/(T*o.a*speed);
    if(z>Z&&fabs(1-1/q0)*lean<d)open[o.band]*=1-min(1.,most*width(now,(1-1/q0)*left/d));
    if(-z>Z&&(1+1/q0)*lean<d)open[o.band]*=1-min(1.,most*width(now,-(1+1/q0)*left/d));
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
// Independent test: individual panels at random relative phases, exact overlap tests.
Result outlines(const vector<Track>&tracks,double d,double date,int trials,int rays){
 Result out={};Sun s=sun(date);Frame f=facing(s.dec,s.az);vector<Orb> v;for(auto&t:tracks)v.emplace_back(t,T*date/180,f.w);mt19937 gen(7);uniform_real_distribution<double> rnd(0,1);
 vector<int> start;int N=0;vector<double> total(4);for(auto &g:v){start.push_back(N);N+=g.n;total[g.band]+=g.n;}
 struct P{V3 c;Sides s;int band;};vector<P> a(N);
 for(int t=0;t<trials;t++){
  for(size_t i=0;i<v.size();i++){double phi=T*rnd(gen);for(int k=0;k<v[i].n;k++){const double u=phi+T*k/v[i].n;a[start[i]+k]={at(v[i],sin(u),cos(u)),sides(v[i],f,sin(u),cos(u)),v[i].band};}}
  for(int band=0;band<4;band++)if(total[band]>0)for(int k=0;k<rays;k++){
   int i;do i=int(rnd(gen)*N);while(a[i].band!=band);
   const double ox=rnd(gen)-.5,oy=rnd(gen)-.5,e=s.alpha*sqrt(rnd(gen)),w=T*rnd(gen),unit=1./(trials*double(rays));
   const V3 r=ray(f,e*cos(w),e*sin(w)),p=a[i].c+a[i].s.x*(d*panel.pointX(ox,oy))+a[i].s.y*(d*panel.pointY(oy));
   double z=dot(p,r),far=dot(p,p)-z*z;const bool eclipsed=z<0&&far<R*R;if(eclipsed)out.shadow[band]+=unit;
   int hit=0;double face=dot(r,f.w);
   for(int j=0;j<N;j++)if(j!=i&&!(hit>>a[j].band&1)){const V3 g=a[j].c-p;const double l=dot(g,f.w)/face;if(l<=0)continue;const V3 m=r*l-g;if(panel.covers(dot(m,a[j].s.x)/d,dot(m,a[j].s.y)/d))hit|=1<<a[j].band;}
   for(int mask=1;mask<16;mask++)if(!eclipsed&&(mask>>band&1)&&(mask&hit)==1<<band)out.self[band][mask]+=unit;
   for(int mask=1;mask<16;mask++)if((mask>>band&1)&&!(mask&hit)){if(eclipsed){out.night[band][mask]+=unit;continue;}out.share[band][mask]+=unit;if(far<R*R)out.earth[mask]+=unit*total[band]*d*d/(PI*R*R);}
  }
 }
 return out;
}
// Stored masks per band. A and B do not shade each other, so they need only C and D.
const vector<int> KEEP[4]={{1,5,9,13},{2,6,10,14},{4,5,6,7,12,13,14,15},{8,9,10,11,12,13,14,15}};
vector<Result> year(const vector<Track>&v,double root,int samples=SAMPLES){
 vector<Result> all(DATES);atomic<int> next{0};vector<thread> pool;for(int i=max(1,int(thread::hardware_concurrency())-2);i--;)pool.emplace_back([&]{for(int k;(k=next++)<DATES;)all[k]=expected(v,root,k*180./DATES,samples);});for(auto&t:pool)t.join();return all;
}
int main(int argc,char**argv){
 if(argc<2)return 1;
 const auto layouts=readLayouts(argv[1]);const string mode=argc>3?argv[2]:"";
 if(mode=="orbits"){
  // Light of belts with fewer orbits under light pressure, as circles, to compare with the estimate of the page.
  ifstream in(argv[3]);size_t n=0;double skip,area;in>>n>>skip>>skip>>skip>>area;const double root=sqrt(area);vector<Track> v;
  for(size_t i=0;i<n;i++){double h,e=0;int m;in>>h>>m;for(int j=0;j<64;j++){double x,y;in>>x>>y;e=max(e,hypot(x,y));}v.emplace_back(h,m,root,e);}
  if(!in||v.empty())return 1;const auto all=year(v,root);
  for(int m:{1,2,4,8,7,15}){printf("mask %2d",m);double earth=0;for(int k=0;k<DATES;k++)earth+=all[k].earth[m]*flux(k*180./DATES)/DATES;
   for(int c=0;c<4;c++)if(m>>c&1){double got=0,own=0;for(int k=0;k<DATES;k++){const double w=flux(k*180./DATES)/DATES;got+=w*all[k].share[c][m];own+=w*all[k].self[c][m];}printf("  %c %.4f, itself +%.4f","BACD"[c],got,own);}
   printf("  Earth -%.3f%%\n",100*earth);}
  return 0;
 }
 if(mode=="check"||mode=="print")for(auto&l:layouts)if(l.area==atof(argv[3])){
  const auto&v=l.tracks;const double d=l.area;double n[4]={},o[4]={};for(auto &g:v){n[g.band]+=g.n;o[g.band]++;}
  if(mode=="check"){
   double date=argc>4?atof(argv[4]):40;auto x=expected(v,l.root,date,400000),y=outlines(v,l.root,date,argc>5?atoi(argv[5]):400,argc>6?atoi(argv[6]):250);
   for(int c=0;c<4;c++)if(n[c])for(int m:{1<<c,15})printf("%g km2, date %g, belt %c mask %2d expected %.4f outlines %.4f without Earth +%.4f +%.4f, itself +%.4f +%.4f\n",d,date,"BACD"[c],m,x.share[c][m],y.share[c][m],x.night[c][m],y.night[c][m],x.self[c][m],y.self[c][m]);
   printf("%g km2, date %g, Earth %.5f %.5f shadow A %.4f %.4f D %.4f %.4f\n",d,date,x.earth[15],y.earth[15],x.shadow[1],y.shadow[1],x.shadow[3],y.shadow[3]);return 0;
  }
  const auto all=year(v,l.root);Result mean={};for(auto&r:all)for(size_t i=0;i<sizeof(Result)/8;i++)((double*)&mean)[i]+=((double*)&r)[i]/DATES;
  printf("%g km2, orbits %g %g %g %g panels %.0f %.0f %.0f %.0f\n",d,o[0],o[1],o[2],o[3],n[0],n[1],n[2],n[3]);
  for(int m:{1,2,4,8,3,5,7,15}){double p=0,a=0;printf(" mask %2d",m);for(int c=0;c<4;c++)if(m>>c&1){double g=n[c]*d*1.361e-6*.3;a+=g;p+=g*mean.share[c][m];printf("  %c %.4f","BACD"[c],mean.share[c][m]);}printf("  electric %.3f PW, use %.1f%%, Earth -%.2f%%\n",p,100*p/a,100*mean.earth[m]);}
  return 0;
 }
 if(argc>2)return 1;
 // File, for each area of layout.bin: annual float32 Earth shadow share of each band, weighted by the sunlight of the date
 // (1 = the value at the mean distance from the Sun); 24 float32 weighted in the same way:
 // the share that each band would also receive if Earth cast no shadow, for its KEEP masks;
 // 24 float32: the same if the band did not shade itself;
 // 45 dates of 39 uint16.
 for(auto&l:layouts){
  const auto all=year(l.tracks,l.root,mainIndex(l.area)<0?FEWER:SAMPLES);float shadow[4]={},night[4][8]={},self[4][8]={};string table;
  for(int k=0;k<DATES;k++){
   const Result&r=all[k];const double w=flux(k*180./DATES)/DATES;
   auto word=[&](double x){if(!(x>=0&&x<=1.00001))abort();uint16_t w=min(65535.,round(x*65535));table.append((char*)&w,2);};
   for(int c=0;c<4;c++){shadow[c]+=r.shadow[c]*w;for(size_t i=0;i<KEEP[c].size();i++){int m=KEEP[c][i];word(r.share[c][m]);night[c][i]+=r.night[c][m]*w;self[c][i]+=r.self[c][m]*w;}}
   for(int m=1;m<16;m++)word(4*r.earth[m]);
  }
  fwrite(shadow,4,4,stdout);for(int c=0;c<4;c++)fwrite(night[c],4,KEEP[c].size(),stdout);for(int c=0;c<4;c++)fwrite(self[c],4,KEEP[c].size(),stdout);fwrite(table.data(),1,table.size(),stdout);
 }
}
