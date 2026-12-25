// Ponfilenok Belt | Orbits of all belts for equal parallelograms of any area, without light pressure
// Build: clang++ -std=c++17 -O3 -pthread layout.cpp -o layout
// Run:   ./layout > ../data/layout.bin
//        ./layout limits          (largest areas: one orbit without shade, edges 800 km above the surface)
//        ./layout check           (real outlines at random dates and places, for the rays from the whole Sun)
//        ./layout curve 50 1 1 241000 > x.csv   (BELT by area with all jumps; angle, base divided by the other side, from, to)
//        ./layout sizes 50 1 1 10 100           (BELT for given areas in km2, as text)
//
// BELT, several orbits. They are stacked from 2,429 km inwards. The rules of panel.hpp leave room for every relative phase, the
// whole solar disk and all dates. The angle between the Sun and the normal of an orbit never exceeds the tilt + DELTA. For eleven
// angles up to this one and 31 directions in the sky the strips that the panels of two orbits sweep must stay apart by 0.1%
// of the root of the area. This gives a layout that is never shaded, but it may miss a few percent of the capacity.
//
// BELT, one orbit. Where only the first orbit fits, the program takes the largest number of evenly spaced panels that never
// shade each other. It compares their real outlines for 180 dates and 360 places, for rays from the whole solar disk, and finds
// the smallest turn for every date in steps of a quarter of a degree.
// Earth: areas are averaged over the whole orbit for each of 180 dates. The panels are evenly spaced, so this is their number
// times the average for one panel.
//
// The other belts repeat the tightest gaps that occur in BELT for any of the areas below: 1% of the base between neighbours on one
// orbit, and the smallest step between two orbits, "step". The step is longer than the long diagonal of a panel, so no two panels
// can touch, whatever their turns and places. The lower belt continues the stack of BELT, so its panels never shade each other or
// BELT, and none of their edges comes closer than 800 km to the surface. The upper and the outer belt cannot avoid shade, because
// their orbits cross in the sky.
//
// File: float64 angle of the panel in degrees, float64 step per root of the area, int32 number of areas. Then for each area:
// float64 area in km2, float64 lowest altitude in the lower belt, int32 number of orbits, for each from the bottom up float64
// altitude and int32 panels, int32 number of dates: 0, or 180 if BELT has one orbit. Then for each date 3 float32: the turn of
// BELT in radians, the area of its panels in Earth's shadow and the area of Earth's sunlight that they take, km2.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include "panel.hpp"
using namespace std;
constexpr double FLUX=1.361e-6; // PW per km2
constexpr int DATES=180;constexpr double EDGE=2434; // upper end of BELT, km
template<class F> void parallel(int n,F f){
 atomic<int> next{0};vector<thread> pool;
 for(int i=max(1,int(thread::hardware_concurrency())-2);i--;)pool.emplace_back([&]{for(int k;(k=next++)<n;)f(k);});
 for(auto&t:pool)t.join();
}
vector<Ring> pack(const Panel&p,double area){
 const double root=sqrt(area);vector<Ring> v;const auto free=[&](const Ring&low,const Ring&high){return between(low,high)-GAP*root;};
 const auto clear=[&](const Ring&r){double m=1e9;for(int i=0;i<SHARES*PLACES;i++)m=min(m,r.line[i]-r.down[i]);return m>=R+GAP*root;};
 Ring r=ringAt(p,HIGHEST,root);if(!clear(r))return v;v.push_back(r);
 for(;;){
  const Ring last=v.back();double lo=BOTTOM,hi=last.h;r=ringAt(p,lo,root);if(free(r,last)<0)break;
  if(v.size()>1){const double guess=last.h-1.3*(v[v.size()-2].h-last.h);if(guess>lo){const Ring x=ringAt(p,guess,root);if(free(x,last)>=0){lo=guess;r=x;}}}
  while(hi-lo>1e-7){const double m=(lo+hi)/2;const Ring x=ringAt(p,m,root);if(free(x,last)>=0){lo=m;r=x;}else hi=m;}
  if(!clear(r))break;v.push_back(r);
 }
 reverse(v.begin(),v.end());return v;
}
// Outlines of the panels in the plane perpendicular to a ray.
struct P{double x,y;P operator+(P q)const{return{x+q.x,y+q.y};}P operator-(P q)const{return{x-q.x,y-q.y};}P operator*(double d)const{return{x*d,y*d};}double dot(P q)const{return x*q.x+y*q.y;}double cross(P q)const{return x*q.y-y*q.x;}};
struct Quad{P p[4];};
// Free gap between two outlines, below zero if they overlap.
double apart(const Quad&A,const Quad&B){
 double best=-1e9;for(const Quad*q:{&A,&B})for(int k:{0,1}){const P d=q->p[k+1]-q->p[k],n=P{-d.y,d.x}*(1/sqrt(d.dot(d)));double a0=1e9,a1=-1e9,b0=1e9,b1=-1e9;for(P v:A.p){a0=min(a0,v.dot(n));a1=max(a1,v.dot(n));}for(P v:B.p){b0=min(b0,v.dot(n));b1=max(b1,v.dot(n));}best=max({best,a0-b1,b0-a1});}
 return best;
}
struct Orbit{double a,s,c;Vec normal;explicit Orbit(double h):a(R+h),s(sin(tilt(h))),c(sqrt(1-s*s)),normal{c,0,-s}{}};
// Corners of the panel at the phase u, in space.
template<class F> void corners(const Panel&p,const Orbit&o,double root,double u,Vec sun,const F&turns,Vec*out){
 const Sides s=sidesOf(motion(o.s,o.c,u),o.normal,sun,turns);const Vec m=place(o.a,o.s,o.c,u);int k=0;
 for(auto [x,y]:{P{-.5,-.5},P{.5,-.5},P{.5,.5},P{-.5,.5}})out[k++]=m+s.x*(root*p.pointX(x,y))+s.y*(root*p.pointY(y));
}
struct View{Vec x,y;explicit View(Vec ray){x=unit(cross({0,0,1},ray));y=cross(ray,x);}P operator()(Vec v)const{return{dot(v,x),dot(v,y)};}};
Quad seen(const View&w,const Vec*c){return{{w(c[0]),w(c[1]),w(c[2]),w(c[3])}};}
// The smallest turn on a date for which n panels never shade each other, or -1. 0.25 degrees finer than the rule of panel.hpp needs.
double turnOf(const Panel&p,int n,double root,double M,int places){
 const Orbit o(HIGHEST);const Vec sun=sunAt(M);const double alpha=sunRadius(M);vector<View> rays{View(sun)};const View w(sun);for(int i=0;i<8;i++)rays.emplace_back(unit(sun*cos(alpha)+(w.x*cos(T*i/8)+w.y*sin(T*i/8))*sin(alpha)));
 const int most=n<=24?n/2:3;constexpr double STEP=.25*D;const int steps=p.lean>1e-9?int(p.lean/STEP)+1:0;
 for(int i=0;i<=steps;i++){
  const double A=min(p.lean,i*STEP);bool good=true;const auto turns=[&](double){return A;};
  for(int k=0;k<places&&good;k++){
   const double u=T*k/places;Vec a[4],b[4];corners(p,o,root,u,sun,turns,a);
   for(int j=1;j<=most&&good;j++){corners(p,o,root,u+T*j/n,sun,turns,b);for(const View&v:rays)if(apart(seen(v,a),seen(v,b))<GAP*root){good=false;break;}}
  }
  if(good)return A;
 }
 return -1;
}
bool fits(const Panel&p,int n,double root,int dates,int places){for(int i=0;i<dates;i++)if(turnOf(p,n,root,T*((i*7)%dates)/dates,places)<0)return false;return true;}
int most(const Panel&p,double root,int dates=DATES,int places=360){
 int lo=3,hi=int(M_PI/asin(min(1.,p.base*root/(2*(R+HIGHEST)))))+1;
 while(hi-lo>1){const int m=(lo+hi)/2;(fits(p,m,root,min(dates,60),min(places,120))?lo:hi)=m;}
 while(lo>3&&!fits(p,lo,root,dates,places))lo--;
 return lo;
}
// Lowest altitude of any panel point on the first orbit, and the smallest distance of any panel point from the edge of Earth in the
// sky, for rays from the whole Sun. h: altitude of the orbit, turns: one for each date.
struct Reach{double low=1e9,limb=1e9;};
double nearest(const Quad&q){ // distance of the origin from an outline, 0 inside
 bool in=true;double best=1e18;for(int k=0;k<4;k++){const P a=q.p[k],d=q.p[(k+1)%4]-a;in&=d.cross(a*-1)>=0;const double t=min(1.,max(0.,-a.dot(d)/d.dot(d)));const P m=a+d*t;best=min(best,m.dot(m));}return in?0:sqrt(best);
}
template<class F> Reach reach(const Panel&p,double h,double root,int dates,const F&turnOn){
 Reach out;const Orbit o(h);
 for(int k=0;k<dates;k++){
  const double M=T*k/dates,alpha=sunRadius(M);const Vec sun=sunAt(M);const View w(sun);const auto turns=turnOn(k,M);
  for(int i=0;i<720;i++){const double u=T*i/720;Vec c[4];corners(p,o,root,u,sun,turns,c);const double r=nearest(seen(w,c)),z=dot(place(o.a,o.s,o.c,u),sun);out.low=min(out.low,hypot(r,z)-R);out.limb=min(out.limb,r*cos(alpha)-fabs(z)*sin(alpha)-R);}
 }
 return out;
}
struct Single{int n;vector<double> turn;};
Reach reachOf(const Panel&p,double root,const struct Single&s);
// The most panels that never shade each other and whose edges stay 800 km above the surface. Turned panels reach further down, and
// fewer panels turn less, so very large ones need more room. n = 0: impossible.
Single single(const Panel&p,double root,int dates=DATES,int places=360){
 for(int n=most(p,root,dates,places);n>3;n--){Single s{n,{}};for(int i=0;i<dates;i++)s.turn.push_back(turnOf(p,n,root,T*i/dates,places));if(root<1000||reachOf(p,root,s).low>=FLOOR)return s;}
 return {0,vector<double>(dates)};
}
Reach reachOf(const Panel&p,double root,const Single&s){return reach(p,HIGHEST,root,s.turn.size(),[&](int k,double){const double A=s.turn[k];return [A](double){return A;};});}
// Lowest altitude of an orbit of the lower belt whose panels stay 800 km above the surface.
double lowest(const Panel&p,double root){
 double lo=FLOOR,hi=BOTTOM;const auto good=[&](double h){const double a=R+h,q=tilt(h)+DELTA,c=p.spacing(q,a/root);const Turns turns(p,a,1,1);const double t=asin(c*root/2/a);return reach(p,h,root,60,[&](int,double){return [&,c,t](double s2){return p.turn(c,t,s2);};}).low>=FLOOR;};
 if(!good(hi))return 9999;while(hi-lo>.01){const double m=(lo+hi)/2;(good(m)?hi:lo)=m;}return hi;
}
// Mean area of one panel in Earth's shadow [0] and in front of Earth [1].
double edge(P p,P q){
 // Split at the limb. Inside segments give triangle areas, outside segments signed sectors of the disk of Earth.
 P v=q-p;double a=v.dot(v),b=v.dot(p),h=b*b-a*(p.dot(p)-R*R);double pts[4]={0},sum=0;int n=1;
 if(h>0){const double u=sqrt(h);for(double t:{(-b-u)/a,(-b+u)/a})if(t>0&&t<1)pts[n++]=t;}pts[n++]=1;
 for(int i=1;i<n;i++){P l=p+v*pts[i-1],r=p+v*pts[i],m=(l+r)*.5;sum+=m.dot(m)<R*R?l.cross(r):R*R*atan2(l.cross(r),l.dot(r));}
 return .5*sum;
}
void shadows(const Panel&p,double root,double M,double A,int phases,int rays,double*areas){
 const Orbit o(HIGHEST);const Vec sun=sunAt(M);const View w(sun);const double alpha=sunRadius(M);areas[0]=areas[1]=0;const auto turns=[A](double){return A;};
 for(int i=0;i<phases;i++){
  const double u=T*(i+.5)/phases;const Vec m=place(o.a,o.s,o.c,u);const P c=w(m);if(sqrt(c.dot(c))>R+root*p.radius()+o.a*alpha)continue;Vec q[4];corners(p,o,root,u,sun,turns,q);
  for(int j=0;j<rays;j++){
   const double z=j*2.399963229728653,b=alpha*sqrt((j+.5)/rays);const View v(unit(sun*cos(b)+(w.x*cos(z)+w.y*sin(z))*sin(b)));const Quad s=seen(v,q);
   double sum=0;for(int k=0;k<4;k++)sum+=edge(s.p[k],s.p[(k+1)%4]);areas[dot(m,sun)>0]+=min(root*root,max(0.,fabs(sum)/cos(b)))/(double(phases)*rays);
  }
 }
}
struct Size{double area,floor;vector<pair<double,int>> orbits;vector<float> days;};
// BELT for one area.
Size beltOf(const Panel&p,double area){
 Size s;s.area=area;const double root=sqrt(area);s.floor=lowest(p,root);const auto v=pack(p,area);for(auto&r:v)s.orbits.push_back({r.h,r.n});if(v.size()>1)return s;
 const Single one=single(p,root);s.orbits={{HIGHEST,one.n}};const bool lit=reachOf(p,root,one).limb>=GAP*root;
 for(int k=0;k<DATES;k++){double a[2]={};if(!lit)shadows(p,root,T*k/DATES,one.turn[k],360,32,a);s.days.push_back(one.turn[k]);for(double x:a)s.days.push_back(one.n*x<1e-5?0:one.n*x);}
 return s;
}
// The other belts around it.
void addOthers(const Panel&p,Size&s,double step){
 const double root=sqrt(s.area),rise=step*root;Ring last=ringAt(p,s.orbits[0].first,root);vector<pair<double,int>> low;
 // The first orbit below also stays under the lower edge of BELT.
 for(double top=BOTTOM-1e-6;s.floor<BOTTOM;){
  double lo=s.floor,hi=min(top,last.h-rise);if(hi<lo)break;Ring r=ringAt(p,hi,root);
  if(between(r,last)<GAP*root){r=ringAt(p,lo,root);if(between(r,last)<GAP*root)break;while(hi-lo>1e-7){const double m=(lo+hi)/2;const Ring x=ringAt(p,m,root);if(between(x,last)>=GAP*root){lo=m;r=x;}else hi=m;}}
  low.insert(low.begin(),{r.h,r.n});last=r;top=r.h;
 }
 for(double h=max(s.orbits.back().first+rise,EDGE);h<TOP-R;h+=rise){const int n=int(M_PI/asin(min(1.,p.tight*root/2/(R+h)))+.001);if(n<4)break;s.orbits.push_back({h,n});}
 s.orbits.insert(s.orbits.begin(),low.begin(),low.end());
}
// The areas of the simulator. The last two are found by "limits": BELT without any shade, and panel edges 800 km above the surface.
// Both limits are searched from below, in steps of 1,000 and 10,000 km2.
double litArea(const Panel&p){const int N=300;vector<char> good(N);const auto S=[](int i){return 30000.+1000*i;};parallel(N,[&](int i){good[i]=reachOf(p,sqrt(S(i)),single(p,sqrt(S(i)))).limb>=GAP*sqrt(S(i));});int i=0;while(i<N&&good[i])i++;return i?S(i-1):0;}
double topArea(const Panel&p){double lo=1e6,hi=4e7;while(hi-lo>10000){const double m=1e4*round((lo+hi)/2e4);if(m<=lo||m>=hi)break;(single(p,sqrt(m)).n?lo:hi)=m;}return lo;}
// Random dates, places and rays from the whole Sun: the smallest free gap between neighbours of one orbit and between
// neighbouring orbits of the lower belt and BELT, seen from the Sun and in space, in shares of the root of the area.
double gapInSpace(const Vec*a,const Vec*b,Vec sun){ // smallest distance between two parallel panels
 const View w(sun);const Quad A=seen(w,a),B=seen(w,b);double flat=apart(A,B);if(flat<=0)flat=0;else{flat=1e9;for(const auto&[X,Y]:{pair{A,B},pair{B,A}})for(int i=0;i<4;i++)for(int k=0;k<4;k++){const P q=X.p[i]-Y.p[k],d=Y.p[(k+1)%4]-Y.p[k];const double t=min(1.,max(0.,q.dot(d)/d.dot(d)));const P m=q-d*t;flat=min(flat,sqrt(m.dot(m)));}}
 return hypot(flat,dot(a[0]-b[0],sun));
}
void check(const Panel&p,const Size&s){
 const double root=sqrt(s.area);constexpr int JOBS=64,TRIES=20000;struct Worst{double own=1e9,ownSpace=1e9,other=1e9,otherSpace=1e9;};vector<Worst> all(JOBS);
 vector<Orbit> orbits;vector<int> n;vector<Turns> turns;for(auto&[h,k]:s.orbits)if(h<EDGE){orbits.emplace_back(h);n.push_back(k);turns.emplace_back(p,R+h,k,root);}
 parallel(JOBS,[&](int job){
  mt19937 gen(job+1);uniform_real_distribution<double> rnd(0,1);Worst&w=all[job];
  for(int i=0;i<TRIES;i++){
   const double M=T*(i%3?rnd(gen):.4+.13*rnd(gen)),z=T*rnd(gen),al=i%4?sunRadius(M):0,u=T*(i%2?rnd(gen):(rnd(gen)<.5?.25:.75)+.05*(rnd(gen)-.5));const Vec sun=sunAt(M);const View base(sun);const View ray(unit(sun*cos(al)+(base.x*cos(z)+base.y*sin(z))*sin(al)));
   const int j=rnd(gen)*orbits.size();const int day=int(M/T*DATES)%DATES;const bool one=!s.days.empty();const auto turn=[&](int k){return [&,k](double s2){return one?double(max(s.days[3*day],s.days[3*((day+1)%DATES)])):turns[k](s2);};};
   Vec a[4],b[4];corners(p,orbits[j],root,u,sun,turn(j),a);corners(p,orbits[j],root,u+T/n[j],sun,turn(j),b);w.own=min(w.own,apart(seen(ray,a),seen(ray,b)));w.ownSpace=min(w.ownSpace,gapInSpace(a,b,sun));
   if(j+1<int(orbits.size())){
    // The nearest place of the next orbit in this view, then places around it.
    const P c=ray(place(orbits[j].a,orbits[j].s,orbits[j].c,u));double best=1e9,v=u;for(double st:{.01,.001,1e-4}){const double from=v;for(int m=-12;m<=12;m++){const P q=ray(place(orbits[j+1].a,orbits[j+1].s,orbits[j+1].c,from+m*st))-c;if(sqrt(q.dot(q))<best){best=sqrt(q.dot(q));v=from+m*st;}}}
    for(int m=0;m<3;m++){corners(p,orbits[j+1],root,v+(2*rnd(gen)-1)*2.2*root/orbits[j].a,sun,turn(j+1),b);w.other=min(w.other,apart(seen(ray,a),seen(ray,b)));w.otherSpace=min(w.otherSpace,gapInSpace(a,b,sun));}
   }
  }
 });
 Worst w;for(auto&x:all){w.own=min(w.own,x.own);w.ownSpace=min(w.ownSpace,x.ownSpace);w.other=min(w.other,x.other);w.otherSpace=min(w.otherSpace,x.otherSpace);}
 printf("%g km2, A and B, gaps in km seen from the Sun (in space): neighbours on an orbit %.4f (%.4f), neighbouring orbits %.4f (%.4f)\n",s.area,w.own,w.ownSpace,w.other,w.otherSpace);
}
// The areas of the simulator: the main ones and those between them for the graph, rounded to three digits. The page needs up to a second
// for each of the smallest areas, and there the power hardly changes, so their steps are larger. With one orbit it is fast.
vector<double> allAreas(){
 vector<double> v(begin(MAIN),end(MAIN));
 for(int k=0;;k+=k<60?30:k<120?10:k<180?3:k<264?2:1){ // 60 for a factor of ten
  const double S=pow(10,k/60.),unit=pow(10,floor(log10(S)+1e-9)-2);char text[40];snprintf(text,40,"%.10g",round(S/unit)*unit);const double x=stod(text);
  if(x>=LARGEST)break;
  if(all_of(begin(MAIN),end(MAIN),[&](double m){return fabs(log(x/m))>(m==LIT?.045:.015);}))v.push_back(x);
 }
 sort(v.begin(),v.end());return v;
}
int main(int argc,char**argv){
 const string mode=argc>1?argv[1]:"";const Panel p(argc>2&&mode!="check"?atof(argv[2]):ANGLE,argc>3&&mode!="check"?atof(argv[3]):1);
 if(mode=="limits"){double v[2]={litArea(p),topArea(p)};
  for(double S:v){const Single s=single(p,sqrt(S));const Reach r=reachOf(p,sqrt(S),s);printf("%.0f km2: %d panels, largest turn %.2f deg, %.3f km from the edge of Earth's shadow (needed %.3f), lowest edge at %.2f km\n",S,s.n,*max_element(s.turn.begin(),s.turn.end())/D,r.limb,GAP*sqrt(S),r.low);}
  return 0;}
 if(mode=="one"){ // one orbit of BELT with the light left after Earth's shadow
  vector<string> out(argc-4);parallel(argc-4,[&](int i){const double S=atof(argv[i+4]),root=sqrt(S);const int free=most(p,root);const Single s=single(p,root);const Reach r=reachOf(p,root,s);double lost=0;for(int k=0;k<DATES;k+=6){double a[2];shadows(p,root,T*k/DATES,s.turn[k],360,32,a);lost+=s.n*a[0]/30;}
   char b[300];snprintf(b,300,"%.0f km2: %d panels (%d without the limit of 800 km), turn up to %.2f deg, %.3f PW, lowest edge at %.1f km",S,s.n,free,*max_element(s.turn.begin(),s.turn.end())/D,(s.n*S-lost)*FLUX,r.low);out[i]=b;});for(auto&x:out)puts(x.c_str());return 0;}
 if(mode=="sizes"){for(int i=4;i<argc;i++){const double S=atof(argv[i]);const auto v=pack(p,S);long n=0;for(auto&r:v)n+=r.n;printf("%g km2: %zu orbits, %ld panels, %.3f PW",S,v.size(),n,n*S*FLUX);if(v.size()<2){n=most(p,sqrt(S));printf("; real outlines: %ld panels, %.3f PW",n,n*S*FLUX);}puts("");}return 0;}
 if(mode=="curve"){
  // Fine steps by area, and both sides of every jump of the number of orbits.
  const double from=atof(argv[4]),to=atof(argv[5]);struct Row{double area;size_t orbits;long panels;double low;};mutex lock;vector<Row> rows;
  const auto row=[&](double S){Row r{S,0,0,HIGHEST};const auto v=pack(p,S);r.orbits=v.size();if(v.size()<2){r.orbits=1;r.panels=most(p,sqrt(S));}else{r.low=v[0].h;for(auto&x:v)r.panels+=x.n;}lock_guard<mutex> guard(lock);rows.push_back(r);return r;};
  const int N=160;vector<double> grid;for(int i=0;i<=N;i++)grid.push_back(from*pow(to/from,double(i)/N));
  parallel(N+1,[&](int i){row(grid[i]);});
  const auto count=[&](double S){return pack(p,S).size();};const int most0=min<size_t>(40,count(from));
  parallel(most0,[&](int i){const size_t k=i+2;double lo=from,hi=to;if(count(lo)<k)return;while(hi/lo>1.00001){const double m=sqrt(lo*hi);(count(m)>=k?lo:hi)=m;}row(lo);row(hi);});
  sort(rows.begin(),rows.end(),[](const Row&a,const Row&b){return a.area<b.area;});puts("area_km2,orbits,panels,lowest_orbit_km,direct_light_PW");
  for(auto&r:rows)printf("%.5f,%zu,%ld,%.2f,%.4f\n",r.area,r.orbits,r.panels,r.low,r.panels*r.area*FLUX);return 0;
 }
 const vector<double> areas=mode=="check"?vector<double>(begin(MAIN),end(MAIN)):allAreas();vector<Size> sizes(areas.size());parallel(areas.size(),[&](int i){sizes[i]=beltOf(p,areas[i]);});
 // The other belts repeat the smallest step of BELT with the main areas.
 double step=1e9;for(auto&s:sizes)if(mainIndex(s.area)>=0)for(size_t i=1;i<s.orbits.size();i++)step=min(step,(s.orbits[i].first-s.orbits[i-1].first)/sqrt(s.area));
 parallel(sizes.size(),[&](int i){addOthers(p,sizes[i],step);});
 if(mode=="check"){for(auto&s:sizes)check(p,s);return 0;}
 const auto put=[](const auto&v){fwrite(&v,sizeof v,1,stdout);};put(ANGLE);put(step);put(int32_t(sizes.size()));
 for(auto&s:sizes){put(s.area);put(s.floor);put(int32_t(s.orbits.size()));for(auto&[h,n]:s.orbits){put(h);put(int32_t(n));}put(int32_t(s.days.size()/3));for(float x:s.days)put(x);}
 for(auto&s:sizes)if(mainIndex(s.area)>=0){int n[4]={};long k[4]={};for(auto&[h,m]:s.orbits){const int b=h<BOTTOM?0:h<EDGE?1:h<3272?2:3;n[b]++;k[b]+=m;}fprintf(stderr,"%g km2, lower belt from %.1f km:",s.area,s.floor);for(int b=0;b<4;b++)fprintf(stderr,"  %c %d orbits %ld panels",'A'+b,n[b],k[b]);fprintf(stderr,"\n");}
 fprintf(stderr,"step %.6f\n",step);
}
