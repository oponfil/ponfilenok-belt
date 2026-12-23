// Ponfilenok Belt | Independent check of the orbits under light pressure
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread pressure_check.cpp -o pressure_check
// Run:   node ../tests/pressure_layout.js 300 30 1 > layout.txt
//        ./pressure_check layout.txt orbits    (motion of neighbouring orbits over three years)
//        ./pressure_check layout.txt light     (path of the deflected light)
//
// orbits: integrates the motion of panels step by step (Runge-Kutta, 30 s) in the gravity field of Earth
//   with J2, under light pressure and the recoil of the real beam, which leaves at 90 degrees to sunlight and
//   turns away from Earth where Earth is in the way. In the shadow of Earth both are absent. From the page the program
//   takes only the planned altitudes and shifts. It finds the beams itself. Every 5.7 days a panel compares its
//   orbit with the plan and corrects a deviation within 20 days. For A and B the program prints the smallest gap between
//   neighbouring orbits as seen from the Sun, for C and D the smallest distance along the radius.
// light: follows deflected rays from every band through all the shifted orbits. The rays spread
//   like the disk of the Sun, otherwise they would pass all panels exactly edge-on. Prints how many meet a panel or Earth.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace std;
using Z=complex<double>;
constexpr double R=6378.137,TOP=12352.49483676733,T=2*M_PI,D=M_PI/180,MU=398600.4418,J2=1.08262668e-3,YEAR=365.2422*86400;
constexpr double P=1361/299792458.,NODE=282.9*D+T/4,DAYS=20*86400.;
constexpr int DATES=64,SKY=48;
struct V{double x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,double k){return {a.x*k,a.y*k,a.z*k};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V unit(V a){return a*(1/sqrt(dot(a,a)));}
struct Ring{double h;int panels;Z shift[DATES],speed[DATES];};
vector<Ring> rings;double mass,deflected,absorptance,side;
int bandOf(double h){return h<1442?1:h<2430?0:h<3272?2:3;}
Z between(const Z*v,double M){double j=fmod(M/T,1.)*DATES;const int i=j;j-=i;return v[i]*(1-j)+v[(i+1)%DATES]*j;}
// Direction of the Sun in the frame of the stars, M is the mean anomaly.
V sunAt(double M){const double l=M+282.9*D+.0334*sin(M),e=23.4393*D;return {cos(l),cos(e)*sin(l),sin(e)*sin(l)};}
double sunlight(double M){double E=M;for(int i=0;i<9;i++)E=M+.0167*sin(E);return pow(1-.0167*cos(E),-2);}
double tilt(double h){return asin(pow((R+h)/TOP,3.5));}
bool dark(V p,V sun){const double z=dot(p,sun);return z<0&&dot(p,p)-z*z<R*R;}
// Frame of an orbit on one date: x and y in its plane, x towards the Sun, y along the motion there.
struct Frame{V sun,x,y,flat;double night;};
Frame frame(double a,double M,V normal){
 Frame f;f.sun=sunAt(M);f.x=unit(f.sun-normal*dot(f.sun,normal));f.y=cross(normal,f.x);f.flat=unit(f.x-f.sun*dot(f.x,f.sun));
 const double edge=sqrt(1-R*R/(a*a))/dot(f.x,f.sun);f.night=edge<1?acos(edge):0;return f;
}
// Recoil of the full beam that starts at the angle b around the Sun, turned away from Earth in steps of a third of a degree.
V recoil(const Frame&f,V p,double b){
 double part=1;if(fabs(atan2(dot(p,f.y),dot(p,f.x)))<f.night){part=fabs(cos(b));b=cos(b)<0?T/2:0;}
 const V want=f.flat*-cos(b)-f.y*sin(b),out=unit(p-f.sun*dot(p,f.sun)),along=cross(f.sun,out);double q=atan2(dot(want,along),dot(want,out));
 for(const double step=(q>0?-1:1)*D/3;;q+=step){const V v=out*cos(q)+along*sin(q);const double t=dot(v,p);if(t>=0||dot(p,p)-t*t>=(R+100)*(R+100))return v*-part;}
}
// Steady force in the plane that changes the orbit as much as the force "at" does over one turn.
template<class F> Z steady(double a,const Frame&f,F at){
 constexpr int N=120;Z sum=0;
 for(int i=0;i<N;i++){const double u=T*(i+.5)/N;const V r=f.x*cos(u)+f.y*sin(u),t=f.y*cos(u)-f.x*sin(u);if(dark(r*a,f.sun))continue;const V F0=at(r*a);sum+=Z(0,1)*polar(1.,u)*(2*dot(F0,t)-Z(0,1)*dot(F0,r))/(1.5*N);}
 return sum;
}
struct Start{double a,tilt;Z e;};
struct Path{vector<array<double,SKY>> edge,radius;Z e;double a=0,node=0,off=0,clear=1e9,steer=0;long n=0;};
// Motion of one panel. Every "every" steps one revolution is measured.
Path fly(const Ring&r,Start o,double time,long every){
 constexpr double dt=30;const double a=R+r.h,q=tilt(r.h),inclination=T/4+q,push=(1-deflected)*(2-absorptance)+deflected,n=sqrt(MU/a)/a,turn=.75*n*J2*(R/a)*(R/a)*(5*sin(q)*sin(q)-1);
 const V N{cos(NODE),sin(NODE),0},Q{-sin(NODE)*cos(inclination+o.tilt),cos(NODE)*cos(inclination+o.tilt),sin(inclination+o.tilt)};
 const double p=o.a*(1-norm(o.e)),speed=sqrt(MU/p);V x=N*(p/(1+o.e.real())),v=N*(-speed*o.e.imag())+Q*(speed*(1+o.e.real())),last=x,sun{},sunStart{};
 Path out;vector<V> track;Z fix=0,sumE=0,lastE;double turned=0,sumA=0,sumN=0,lastA=0,lastN=0,use=0,angle=0,light=1,begin=0,climb=0;bool open=false;int extra=0;Frame f{};
 for(long k=0;k*dt<time;k++){
  const double t=k*dt,M=T*t/YEAR;
  if(k%2880==0){ // the beam for this day
   const V normal=cross(V{cos(NODE+M),sin(NODE+M),0},V{-sin(NODE+M)*cos(inclination),cos(NODE+M)*cos(inclination),sin(inclination)});f=frame(a,M,normal);sun=f.sun;light=P/mass*1e-3*sunlight(M);
   // The force that the planned shift needs, less the light pressure, in the frame of the node and then of the Sun.
   const Z z=between(r.shift,M),need=(between(r.speed,M)-Z(0,1)*turn*z)*Z(0,1)*(n*a/1.5)/light+fix/light,axis(dot(f.x,V{cos(NODE+M),sin(NODE+M),0}),dot(f.y,V{cos(NODE+M),sin(NODE+M),0})*-1);
   const Z force=need*conj(axis/abs(axis))-steady(a,f,[&](V){return sun*-push;});
   constexpr int B=36;Z g[B];for(int i=0;i<B;i++)g[i]=steady(a,f,[&](V p){return recoil(f,p,T*i/B);});
   // The beam that gives this force, or the nearest one that the deflected light can give.
   double miss=1e99;use=0;for(int i=0;i<B;i++){
    const Z u=g[i],w=g[(i+1)%B];const double d=imag(conj(u)*w),s=imag(conj(force)*w)/d,c=imag(conj(u)*force)/d;
    if(d>0&&s>=0&&c>=0&&s+c<=deflected){use=s+c;angle=T*(i+c/max(1e-12,s+c))/B;break;}
    const double q=max(0.,min(1.,real(conj(w-u)*(force/deflected-u))/max(1e-30,norm(w-u)))),m=abs(force-deflected*(u+(w-u)*q));if(m<miss){miss=m;use=deflected;angle=T*(i+q)/B;}
   }
   out.steer+=use;out.n++;
  }
  const bool night=dark(x,sun);V F{0,0,0};if(!night){F=sun*(-push*light);if(use>0)F=F+recoil(f,x,angle)*(use*light);}
  F=F+unit(v)*climb; // a small part of the beam along the orbit keeps its altitude
  const auto pull=[&](V x){const double q=dot(x,x),k=-MU/(q*sqrt(q)),c=1.5*J2*R*R/q,z=5*x.z*x.z/q;return V{x.x*k*(1+c*(1-z)),x.y*k*(1+c*(1-z)),x.z*k*(1+c*(3-z))}+F;};
  if(k%every==0){open=true;extra=0;turned=sumA=sumN=0;sumE=0;track.clear();begin=t;sunStart=sun;}
  if(open){
   // The orbital plane turns with the Sun. Undo the turn since the start of this revolution.
   const double back=-T*(t-begin)/YEAR;track.push_back({x.x*cos(back)-x.y*sin(back),x.x*sin(back)+x.y*cos(back),x.z});
   const V h=cross(x,v),e=cross(v,h)*(1/MU)-unit(x);const double node=atan2(h.x,-h.y),i=acos(h.z/sqrt(dot(h,h)));
   const Z e1(dot(e,{cos(node),sin(node),0}),dot(e,{-sin(node)*cos(i),cos(node)*cos(i),sin(i)}));
   const double a1=1/(2/sqrt(dot(x,x))-dot(v,v)/MU),n1=remainder(node-NODE-M,T);
   if(track.size()>1){const double step=acos(min(1.,dot(unit(x),unit(last)))),w=max(0.,min(step,T-turned))/2;sumE+=w*(e1+lastE);sumA+=w*(a1+lastA);sumN+=w*(n1+lastN);turned+=step;}
   last=x;lastE=e1;lastA=a1;lastN=n1;
   if(turned>=T&&++extra==3){
    open=false;out.e=sumE/T;out.a=sumA/T;out.node=sumN/T;const Z off=between(r.shift,T*begin/YEAR)-out.e;out.off=max(out.off,abs(off)*a);
    // A steady force f changes e by -1.5 i f / (n a) in a unit of time, and a force along the orbit changes a by 2 f / n.
    fix=Z(0,1)*off/DAYS*(n*a)/1.5;if(every<1<<30)climb=(a-out.a)/DAYS*n/2;
    const V ex=unit(cross({0,0,1},sunStart)),ey=cross(sunStart,ex);array<double,SKY> edge,radius;
    for(int i=0;i<SKY;i++){
     const V w=ex*cos(T*i/SKY)+ey*sin(T*i/SKY);size_t top=1;for(size_t q=1;q+1<track.size();q++)if(dot(track[q],w)>dot(track[top],w))top=q;
     const double l=dot(track[top-1],w),m=dot(track[top],w),n=dot(track[top+1],w),bend=l-2*m+n;edge[i]=bend<0?m-(l-n)*(l-n)/(8*bend):m;
    }
    const V h0=unit(cross(x,v)),e0=unit(cross({0,0,1},cross(track[0],track[5]))),e2=cross(unit(cross(track[0],track[5])),e0);(void)h0;
    for(int i=0;i<SKY;i++){ // radius at equal angles from the node
     const double goal=T*i/SKY;radius[i]=0;for(size_t q=0;q+1<track.size();q++){const double c=atan2(dot(track[q],e2),dot(track[q],e0)),d1=remainder(goal-c,T),d2=remainder(goal-atan2(dot(track[q+1],e2),dot(track[q+1],e0)),T);if(d1>=0&&d2<0&&d1-d2<1){const double w=d1/(d1-d2);radius[i]=sqrt(dot(track[q],track[q]))*(1-w)+sqrt(dot(track[q+1],track[q+1]))*w;break;}}
    }
    out.edge.push_back(edge);out.radius.push_back(radius);
    for(V q:track){const double s=dot(q,sunStart);if(s<0)out.clear=min(out.clear,sqrt(dot(q,q)-s*s)-R);}
   }
  }
  const V k1=pull(x),v2=v+k1*(dt/2),k2=pull(x+v*(dt/2)),v3=v+k2*(dt/2),k3=pull(x+v2*(dt/2)),v4=v+k3*dt,k4=pull(x+v3*dt);
  x=x+(v+v2*2+v3*2+v4)*(dt/6);v=v+(k1+k2*2+k3*2+k4)*(dt/6);
 }
 return out;
}
struct Random{uint64_t s;double operator()(){s+=0x9E3779B97F4A7C15ull;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>11)*0x1p-53;}};
template<class F> void everywhere(int n,F job){atomic<int> next{0};vector<thread> pool;for(unsigned t=0;t<max(1u,thread::hardware_concurrency());t++)pool.emplace_back([&]{for(int i;(i=next++)<n;)job(i);});for(auto&t:pool)t.join();}
void orbits(){
 constexpr int PAIRS=10;vector<int> list;
 for(int b:{1,0,2,3}){vector<int> own;for(size_t i=0;i<rings.size();i++)if(bandOf(rings[i].h)==b)own.push_back(i);if(own.size()<2)continue;
  const int pairs=min<int>(PAIRS,own.size()-1);for(int i=0;i<pairs;i++)for(int j=0;j<2;j++)list.push_back(own[pairs<2?0:long(i)*(own.size()-2)/(pairs-1)]+j);}
 vector<Path> paths(list.size());
 everywhere(list.size(),[&](int q){
  const Ring&r=rings[list[q]];Start o{R+r.h,0,r.shift[0]};
  // Start values that give the planned size and shift, and an orbital plane that follows the Sun over a year.
  const auto aim=[&]{for(int i=0;i<40;i++){const Path p=fly(r,o,.0005*YEAR,1<<30);o.e+=(r.shift[0]-p.e)*.5;o.a+=(R+r.h-p.a)*.5;}};
  const auto drift=[&](double tilt){Start s=o;s.tilt=tilt;return fly(r,s,1.001*YEAR,long(YEAR/30)).node-fly(r,s,.0005*YEAR,1<<30).node;};
  aim();for(int pass=0;pass<2;pass++){double a=o.tilt,fa=drift(a),b=a+1e-5;for(int i=0;i<3;i++){const double fb=drift(b);if(fabs(fb-fa)<1e-13)break;const double c=b-fb*(b-a)/(fb-fa);a=b;fa=fb;b=c;}o.tilt=b;aim();}
  paths[q]=fly(r,o,3*YEAR,long(YEAR/64/30));
 });
 for(int b:{1,0,2,3}){
  const bool nested=b<2;double worst=1e9,off=0,clear=1e9,steer=0;int n=0;printf("band %c, altitudes in km and the smallest %s in km\n","ABCD"[b],nested?"gap as seen from the Sun":"distance along the radius");
  for(size_t q=0;q<list.size();q+=2)if(bandOf(rings[list[q]].h)==b){
   const auto&A=nested?paths[q].edge:paths[q].radius,&B=nested?paths[q+1].edge:paths[q+1].radius;double gap=1e9;for(size_t t=0;t<A.size();t++)for(int i=0;i<SKY;i++)if(A[t][i]>0&&B[t][i]>0)gap=min(gap,B[t][i]-A[t][i]);
   const double own=max(paths[q].off,paths[q+1].off);printf("  %.1f and %.1f   %.3f   deviation from the plan %.1f\n",rings[list[q]].h,rings[list[q+1]].h,gap,own);worst=min(worst,gap);
   for(int j=0;j<2;j++){const Path&p=paths[q+j];off=max(off,p.off);clear=min(clear,p.clear);steer+=p.steer/p.n;n++;}
  }
  if(!n)continue;
  printf("  smallest %.3f km, largest deviation from the planned shift %.2f km, light used for steering %.1f%%",worst,off,100*steer/n);if(!b)printf(", closest to the shadow of Earth %.1f km",clear);puts("");
 }
}
// Coordinates that turn with the mean Sun, as in heat.cpp: x points at the mean Sun, z north.
void light(){
 constexpr int JOBS=64,RAYS=2000;double panels[4]={},met[4][2]={};long earth=0;mutex lock;for(auto&r:rings)panels[bandOf(r.h)]+=r.panels;
 everywhere(JOBS*4,[&](int job){
  const int band=job%4,date=job/4;if(!panels[band])return;
  Random random{0x9E3779B97F4A7C15ull*(job+77)};const double M=T*date/JOBS,l=M+282.9*D;const V s=sunAt(M),sun{s.x*cos(l)+s.y*sin(l),-s.x*sin(l)+s.y*cos(l),s.z};
  struct Place{V e1,e2,shift;int n,band;double a;};vector<Place> at;for(auto&r:rings){const double a=R+r.h,q=tilt(r.h);const Z z=between(r.shift,M)*-a;at.push_back({V{0,a,0},V{sin(q)*a,0,cos(q)*a},V{0,1,0}*z.real()+V{sin(q),0,cos(q)}*z.imag(),r.panels,bandOf(r.h),a});}
  const auto edges=[&](const Place&g,double u){V t=g.e2*cos(u)-g.e1*sin(u);t=unit(t-sun*dot(t,sun));return array<V,2>{t,cross(sun,t)};};
  double alone=0,together=0;long down=0;
  for(int k=0;k<RAYS;k++){
   double pick=panels[band]*random();size_t self=0;for(;self+1<at.size();self++)if(at[self].band==band){if(pick<at[self].n)break;pick-=at[self].n;}
   if(at[self].band!=band)continue;
   const Place&g=at[self];const double u=T*random();const V p=g.e1*cos(u)+g.e2*sin(u)+g.shift;if(dark(p,sun))continue;const auto f=edges(g,u);const V x=p+f[0]*(side*(random()-.5))+f[1]*(side*(random()-.5));
   // A beam in any direction around the Sun, turned away from Earth.
   const V out=unit(p-sun*dot(p,sun)),along=cross(sun,out);double q=T*(random()-.5);const double step=(q>0?-1:1)*D/3;V b;
   for(;;q+=step){b=out*cos(q)+along*sin(q);const double t=dot(b,p);if(t>=0||dot(p,p)-t*t>=(R+100)*(R+100))break;}
   const double lean=.00465*sqrt(random())*cos(T*random());const V v=unit(b+sun*lean);const double t0=dot(v,x);if(t0<0&&dot(x,x)-t0*t0<R*R)down++;
   // In the plane of the sky the ray is a line. Each orbit crosses it at two points, and only squares near them can be met.
   const V side1=b,side2=cross(sun,b);bool own=false,other=false;const double sx=dot(sun,x);
   for(size_t j=0;j<at.size();j++){
    const Place&o=at[j];const double A=dot(o.e1,side2),B=dot(o.e2,side2),C=dot(x-o.shift,side2),amp=sqrt(A*A+B*B);const double step=T/o.n,u0=j==self?u:T*random();
    if(fabs(C)>amp+side)continue;const double mid=atan2(B,A),w=acos(max(-1.,min(1.,C/amp)));
    for(double c:{mid-w,mid+w}){
     const double slope=max(.02,fabs(sin(w)));const int around=min(o.n/2,int(1.5*side/(o.a*slope*step))+2),first=lround((c-u0)/step);
     for(int i=first-around;i<=first+around;i++){
      if(j==self&&i%o.n==0)continue;const double uu=u0+i*step;const V m0=o.e1*cos(uu)+o.e2*sin(uu)+o.shift;const double t=(dot(sun,m0)-sx)/dot(sun,v);if(!(t>1e-9))continue;const V m=x+v*t-m0;if(dot(m,m)>=side*side/2)continue;
      const auto e=edges(o,uu);if(fabs(dot(m,e[0]))<=side/2&&fabs(dot(m,e[1]))<=side/2)(o.band==band?own:other)=true;
     }
    }
    if(own)break;
   }
   (void)side1;alone+=own;together+=own||other;
  }
  lock_guard<mutex> guard(lock);met[band][0]+=alone;met[band][1]+=together;earth+=down;
 });
 for(int b=0;b<4;b++)if(panels[b])printf("band %c: %.2f%% of the deflected light meets panels of its own band, %.2f%% panels of any band\n","ABCD"[b],100*met[b][0]/(JOBS*RAYS),100*met[b][1]/(JOBS*RAYS));
 printf("rays that meet Earth: %ld\n",earth);
}
int main(int argc,char**argv){
 if(argc<3){puts("pressure_check layout.txt orbits|light");return 1;}
 ifstream in(argv[1]);size_t n=0;in>>n>>mass>>deflected>>absorptance>>side;rings.resize(n);
 for(auto&r:rings){
  in>>r.h>>r.panels;for(Z&z:r.shift){double a,b;in>>a>>b;z={a,b};}
  // Rate of change of the shift, from its Fourier series.
  for(int j=0;j<DATES;j++){r.speed[j]=0;for(int k=1-DATES/2;k<DATES/2;k++){Z c=0;for(int i=0;i<DATES;i++)c+=r.shift[i]*polar(1./DATES,-T*k*i/DATES);r.speed[j]+=c*Z(0,k*T/YEAR)*polar(1.,T*k*j/DATES);}}
 }
 if(!in||n<2){puts("bad layout");return 1;}
 if(string(argv[2])=="orbits")orbits();else light();
}
