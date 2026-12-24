// Ponfilenok Belt | Independent check of the orbits under light pressure
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread pressure_check.cpp -o pressure_check
// Run:   node ../tests/pressure_layout.js 300 30 1 > layout.txt
//        ./pressure_check layout.txt orbits [bands] [years]   (motion of all orbits, by default ABCD and 3 years)
//        ./pressure_check layout.txt light     (path of the deflected light)
//        ./pressure_check layout.txt row       (the same as a line of ../data/fan.csv)
//
// orbits: integrates the motion of a panel of every orbit step by step (Runge-Kutta, 30 s) in the gravity field of
//   Earth with J2, under light pressure and the recoil of its beam. In the shadow of Earth both are absent. From the
//   page the program takes only the planned altitudes and shifts. Once a day it measures one revolution: mean radius,
//   shift (eccentricity vector), node and inclination. Then "solve" finds the beam for the next day, separately for 96
//   parts of the orbit. The same beam does everything: it moves the shift along the plan and keeps the altitude and the
//   plane. It never has more light than the panel deflects, less the share that meets other panels, and its whole fan
//   passes 100 km above Earth. If the light is not enough, the altitude comes first, then the shift, then the plane.
//   The flight starts close to the state that repeats every year. The result for A and B is the smallest gap between
//   neighbouring orbits on every day, in 96 directions of the sky and for rays from five lines across the solar disk.
//   For C and D it is the smallest distance along the radius.
// light: follows deflected rays from every band through all the shifted orbits, with the directions that steer the
//   panels on each date. Prints which bands they meet and how many meet Earth.
//
// The beam is a fan. It cannot be brighter than the Sun, whose disk has the angular radius RHO, and a flat panel cannot
// shine along itself. If the beam is not wider than the Sun sideways, it takes the angles from 0 to FAN above the panel,
// towards the Sun, with sin^2 FAN = pi sin^2 RHO / RHO. The light at the angle g is proportional to sin g.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace std;
using Z=complex<double>;
constexpr double R=6378.137,TOP=12352.49483676733,T=2*M_PI,D=M_PI/180,MU=398600.4418,J2=1.08262668e-3,YEAR=365.2422*86400;
constexpr double P=1361/299792458.,NODE=282.9*D+T/4;
constexpr int DATES=64;
constexpr double RHO=.26656*D;const double FAN=asin(sin(RHO)*sqrt(M_PI/RHO)),LEAN=2/3.*sin(FAN),FLAT=(1-pow(cos(FAN),3))/3/(sin(FAN)*sin(FAN)/2); // means of sin g and cos g
constexpr double LOST[]={.093,.094,.056,.026}; // share of the light of B, A, C and D (0 to 3) that meets panels and pushes them, as in the page
struct V{double x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,double k){return {a.x*k,a.y*k,a.z*k};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V unit(V a){return a*(1/sqrt(dot(a,a)));}
struct Ring{double h;int panels;Z shift[DATES],speed[DATES];};
vector<Ring> rings;double mass,deflected,absorptance,side;
int bandOf(double h){return h<1442?1:h<2434?0:h<3272?2:3;}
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
// True if the ray from p along v stays 100 km above Earth.
bool passes(V p,V v){const double t=dot(v,p);return t>=0||dot(p,p)-t*t>=(R+100)*(R+100);}
// Direction of the beam across sunlight that starts at the angle b around the Sun. The whole fan is turned away from
// Earth in steps of a third of a degree. "part" is the share of the light in it, the rest leaves in opposite beams.
V beam(const Frame&f,V p,double b,double&part){
 part=1;if(fabs(atan2(dot(p,f.y),dot(p,f.x)))<f.night){part=fabs(cos(b));b=cos(b)<0?T/2:0;}
 const V want=f.flat*-cos(b)-f.y*sin(b),out=unit(p-f.sun*dot(p,f.sun)),along=cross(f.sun,out);double q=atan2(dot(want,along),dot(want,out));
 for(const double step=(q>0?-1:1)*D/3;;q+=step){const V v=out*cos(q)+along*sin(q);if(passes(p,v)&&passes(p,v*cos(FAN/2)+f.sun*sin(FAN/2))&&passes(p,v*cos(FAN)+f.sun*sin(FAN)))return v;}
}
V recoil(const Frame&f,V p,double b){double part;const V v=beam(f,p,b,part);return v*-part;}
// Steady force in the plane that changes the orbit as much as the force "at" does over one turn.
template<class F> Z steady(double a,const Frame&f,F at){
 constexpr int N=120;Z sum=0;
 for(int i=0;i<N;i++){const double u=T*(i+.5)/N;const V r=f.x*cos(u)+f.y*sin(u),t=f.y*cos(u)-f.x*sin(u);if(dark(r*a,f.sun))continue;const V F0=at(r*a);sum+=Z(0,1)*polar(1.,u)*(2*dot(F0,t)-Z(0,1)*dot(F0,r))/(1.5*N);}
 return sum;
}
Frame frameOf(double h,double M){
 const double inclination=T/4+tilt(h);return frame(R+h,M,cross(V{cos(NODE+M),sin(NODE+M),0},V{-sin(NODE+M)*cos(inclination),cos(NODE+M)*cos(inclination),sin(inclination)}));
}
// The beam that gives the force needed by the planned shift, less the light pressure: its share of the sunlight and angle.
// If the deflected light cannot give it, the nearest one.
struct Aim{double use,angle;};
Aim aimAt(const Ring&r,const Frame&f,double M){
 const double a=R+r.h,q=tilt(r.h),push=(1-deflected)*(2-absorptance)+deflected*(1+LEAN),n=sqrt(MU/a)/a,turn=.75*n*J2*(R/a)*(R/a)*(5*sin(q)*sin(q)-1),light=P/mass*1e-3*sunlight(M),most=deflected*FLAT*(1-LOST[bandOf(r.h)]);
 // First in the frame of the node, then in that of the Sun.
 const Z z=between(r.shift,M),need=(between(r.speed,M)-Z(0,1)*turn*z)*Z(0,1)*(n*a/1.5)/light,axis(dot(f.x,V{cos(NODE+M),sin(NODE+M),0}),dot(f.y,V{cos(NODE+M),sin(NODE+M),0})*-1);
 const Z force=need*conj(axis/abs(axis))-steady(a,f,[&](V){return f.sun*-push;});
 constexpr int B=36;Z g[B];for(int i=0;i<B;i++)g[i]=steady(a,f,[&](V p){return recoil(f,p,T*i/B);});
 double miss=1e99;Aim out{0,0};
 for(int i=0;i<B;i++){
  const Z u=g[i],w=g[(i+1)%B];const double d=imag(conj(u)*w),s=imag(conj(force)*w)/d,c=imag(conj(u)*force)/d;
  if(d>0&&s>=0&&c>=0&&s+c<=most)return {s+c,T*(i+c/max(1e-12,s+c))/B};
  const double q=max(0.,min(1.,real(conj(w-u)*(force/most-u))/max(1e-30,norm(w-u)))),m=abs(force-most*(u+(w-u)*q));if(m<miss){miss=m;out={most,T*(i+q)/B};}
 }
 return out;
}
// Change of the five elements by a force: relative orbit radius, eccentricity vector from the node (2), inclination and
// node times sin(inclination). Gauss equations for the eccentricity z, times the share of time spent at this place.
using Five=array<double,5>;
Five gauss(V F,V r,V t,V W,double c,double s,Z z){
 const double fr=dot(F,r),ft=dot(F,t),fn=dot(F,W),x=z.real(),y=z.imag(),o=1/(1+x*c+y*s),w=o*o;
 return {w*2*(ft/o+fr*(x*s-y*c)),w*(ft*((1+o)*c+o*x)+fr*s),w*(ft*((1+o)*s+o*y)-fr*c),w*o*fn*c,w*o*fn*s};
}
constexpr int PARTS=96;
// The orbit of one day, in equal steps of the angle from the node. A recoil of one unit of sunlight outwards (away from
// the Sun-Earth line) or along (around it) changes the elements by "out" and "side". "most" is the largest angle between
// the beam and the direction outwards at which the whole fan passes Earth. "press" is the effect of the light pressure.
struct Day{V sun,N,Q,W,outward[PARTS],along[PARTS];double light,lit[PARTS],most[PARTS];Five out[PARTS],side[PARTS],press;};
void prepare(Day&d,double h,double M,Z e){
 const double inclination=T/4+tilt(h);d.sun=sunAt(M);d.light=sunlight(M);d.N={cos(NODE+M),sin(NODE+M),0};d.Q={-d.N.y*cos(inclination),d.N.x*cos(inclination),sin(inclination)};d.W=cross(d.N,d.Q);d.press={};
 for(int k=0;k<PARTS;k++){
  const double u=T*(k+.5)/PARTS,c=cos(u),s=sin(u),a=(R+h)*(1-norm(e))/(1+e.real()*c+e.imag()*s),reach=sqrt(a*a-(R+100)*(R+100));const V r=d.N*c+d.Q*s,t=d.Q*c-d.N*s;
  int lit=0;for(int j=0;j<16;j++){const double v=T*(k+(j+.5)/16)/PARTS;lit+=!dark((d.N*cos(v)+d.Q*sin(v))*a,d.sun);}d.lit[k]=lit/16.;
  const double z=dot(r,d.sun);const V flat=r-d.sun*z;const double away=sqrt(dot(flat,flat));d.outward[k]=flat*(1/away);d.along[k]=cross(d.sun,d.outward[k]);
  double m=-1;for(double f:{0.,.5,1.})m=max(m,(max(0.,-a*z)*sin(f*FAN)-reach)/(a*away*cos(f*FAN)));d.most[k]=acos(max(-1.,min(1.,m)))-.05*D;
  d.out[k]=gauss(d.outward[k],r,t,d.W,c,s,e);d.side[k]=gauss(d.along[k],r,t,d.W,c,s,e);
  const Five p=gauss(d.sun*-1,r,t,d.W,c,s,e);for(int j=0;j<5;j++)d.press[j]+=p[j]*d.lit[k]/PARTS;
 }
}
// The recoil on every part of the orbit that changes the elements by "want" with the least light. It is never larger than
// "cap", the light that the panel has. Newton's method for the dual problem with the multipliers l. SOFT is the price of
// a miss: a large one for the altitude, a small one for the plane. The result always exists, and "miss" is SOFT times l.
constexpr double SOFT[5]={1e-5,1e-3,1e-3,3e-2,3e-2};
bool solve(const Day&d,const Five&want,double cap,Five&l,array<double,2>*f){
 const auto eval=[&](const Five&l,Five&g,double H[5][5]){
  for(int i=0;i<5;i++){g[i]=SOFT[i]*l[i]-want[i];for(int j=0;j<5;j++)H[i][j]=i==j?SOFT[i]:0;}
  for(int k=0;k<PARTS;k++){
   f[k]={0,0};if(d.lit[k]<=0)continue;double x=0,y=0;for(int i=0;i<5;i++){x+=l[i]*d.out[k][i];y+=l[i]*d.side[k][i];}const double size=hypot(x,y);if(size<1e-300)continue;
   // The nearest recoil (X, Y) that the light can give. The beam goes to (-x, -y), within "most" of the direction outwards.
   // Two beams past both edges of Earth push outwards together, so the possible recoils form a disk cut by a chord.
   double X=x,Y=y,a=1,b=0,c=1;const double most=d.most[k]; // a, b, c: derivative of (X, Y)
   const auto limit=[&]{const double q=cap/size,ux=x/size,uy=y/size;X=x*q;Y=y*q;a=q*(1-ux*ux);b=-q*ux*uy;c=q*(1-uy*uy);};
   if(most>=T/4){
    if(size>cap)limit();
    const double chord=cap*cos(T/2-most),half=cap*sin(T/2-most);if(X>chord){X=chord;Y=y;a=b=0;c=1;if(fabs(Y)>half){Y=Y>0?half:-half;c=0;}}
   }else{
    const double angle=atan2(-y,-x),over=fabs(angle)-most;
    if(over<=0){if(size>cap)limit();}
    else{const double g=over<T/4?size*cos(over):0,q=angle>0?most:-most,ux=-cos(q),uy=-sin(q),w=min(g,cap);X=ux*w;Y=uy*w;a=b=c=0;if(g>0&&g<cap){a=ux*ux;b=ux*uy;c=uy*uy;}}
   }
   const double w=d.lit[k]/PARTS;f[k]={X,Y};const Five&p=d.out[k],&q=d.side[k];
   for(int i=0;i<5;i++){g[i]+=w*(X*p[i]+Y*q[i]);for(int j=0;j<5;j++)H[i][j]+=w*(a*p[i]*p[j]+b*(p[i]*q[j]+q[i]*p[j])+c*q[i]*q[j]);}
  }
 };
 Five g;double H[5][5];if(l==Five{})for(int i=0;i<5;i++)l[i]=want[i]+1e-6;eval(l,g,H);
 for(int it=0;it<60;it++){
  double err=0;for(double q:g)err=max(err,fabs(q));if(err<1e-7*cap)return true;
  double A[5][6],trace=0,slope=0;Five step,next,g1;for(int i=0;i<5;i++)trace+=H[i][i];
  for(int i=0;i<5;i++){for(int j=0;j<5;j++)A[i][j]=H[i][j]+(i==j?1e-9*trace+1e-12:0);A[i][5]=-g[i];}
  for(int i=0;i<5;i++){int p=i;for(int j=i;j<5;j++)if(fabs(A[j][i])>fabs(A[p][i]))p=j;swap(A[i],A[p]);for(int j=0;j<5;j++)if(j!=i){const double q=A[j][i]/A[i][i];for(int c=i;c<6;c++)A[j][c]-=q*A[i][c];}}
  for(int i=0;i<5;i++){step[i]=A[i][5]/A[i][i];slope+=step[i]*g[i];}
  double s=1,lo=0,hi=0;for(int k=0;k<26;k++){ // line search by the slope
   for(int i=0;i<5;i++)next[i]=l[i]+s*step[i];eval(next,g1,H);double now=0;for(int i=0;i<5;i++)now+=g1[i]*step[i];
   if(fabs(now)<=.3*fabs(slope))break;if(now<0){lo=s;s=hi>0?(lo+hi)/2:2*s;}else{hi=s;s=(lo+hi)/2;}
  }
  l=next;g=g1;
 }
 return false;
}
constexpr int SKY=96,ACROSS=5;constexpr double STEP=30,DAY=86400,CORRECT=10*DAY;
struct Sample{vector<double> edge,radius;};
struct Path{vector<Sample> at;double off=0,height=0,plane=0,use=0,clear=1e9;int days=0,lack=0;};
// Motion of one panel. "start" and "later" are the errors of the node and the inclination in km, at the start and after a year.
Path fly(const Ring&r,double years,Z start,Z*later=nullptr){
 const double a0=R+r.h,q=tilt(r.h),inclination=T/4+q,n=sqrt(MU/a0)/a0,turn=.75*n*J2*(R/a0)*(R/a0)*(5*sin(q)*sin(q)-1),push=(1-deflected)*(2-absorptance)+deflected*(1+LEAN),cap=deflected*FLAT*(1-LOST[bandOf(r.h)]);
 // Shift on a date and its rate of change, cubic between the 64 dates of the page.
 const auto plan=[&](double M,Z&rate){
  double j=fmod(M/T,1.)*DATES;const int i=j,k=(i+1)%DATES;const double s=j-i,H=YEAR/DATES;const Z a=r.shift[i],b=r.shift[k],p=r.speed[i]*H,q=r.speed[k]*H;
  rate=((a-b)*(6*s*s-6*s)+p*(3*s*s-4*s+1)+q*(3*s*s-2*s))/H;return a*(1+2*s)*(1-s)*(1-s)+p*s*(1-s)*(1-s)+b*s*s*(3-2*s)+q*s*s*(s-1);
 };
 Path out;Z none;const Z z0=plan(0,none);double a=a0,i0=inclination,node=0,t=0;Z e=z0;V x,v,sun{0,0,1};
 const auto place=[&]{const V N{cos(NODE+node),sin(NODE+node),0},Q{-sin(NODE+node)*cos(i0),cos(NODE+node)*cos(i0),sin(i0)};const double p=a*(1-norm(e)),speed=sqrt(MU/p);x=N*(p/(1+e.real()));v=N*(-speed*e.imag())+Q*(speed*(1+e.real()));t=0;};
 Day day;array<double,2> f[PARTS]={};vector<V> beam(PARTS,V{0,0,0});double light=0;bool forces=false;
 const auto pull=[](V x,V F){const double q=dot(x,x),k=-MU/(q*sqrt(q)),c=1.5*J2*R*R/q,z=5*x.z*x.z/q;return V{x.x*k*(1+c*(1-z)),x.y*k*(1+c*(1-z)),x.z*k*(1+c*(3-z))}+F;};
 const auto step=[&]{
  V F{0,0,0};if(forces&&!dark(x,sun)){double u=atan2(dot(x,day.Q),dot(x,day.N))/T*PARTS-.5;if(u<0)u+=PARTS;const int i=u;const double w=u-i;F=(sun*-push+beam[i%PARTS]*(1-w)+beam[(i+1)%PARTS]*w)*light;}
  const V k1=pull(x,F),v2=v+k1*(STEP/2),k2=pull(x+v*(STEP/2),F),v3=v+k2*(STEP/2),k3=pull(x+v2*(STEP/2),F),v4=v+k3*STEP,k4=pull(x+v3*STEP,F);
  x=x+(v+v2*2+v3*2+v4)*(STEP/6);v=v+(k1+k2*2+k3*2+k4)*(STEP/6);t+=STEP;
 };
 // One revolution: the mean elements and the track, in the frame that turns with the Sun over the year.
 struct Mean{double a,i,node;Z e;};vector<V> track;
 const auto measure=[&](bool keep){
  Mean m{0,0,0,0},last{};V from=x;double turned=0;const double begin=t;track.clear();
  for(int k=0,extra=0;k<5000;k++){
   if(keep){const double b=-T*(t-begin)/YEAR;track.push_back({x.x*cos(b)-x.y*sin(b),x.x*sin(b)+x.y*cos(b),x.z});}
   if(turned<T){
    const V h=cross(x,v),e=cross(v,h)*(1/MU)-unit(x);const double node=atan2(h.x,-h.y),i=acos(h.z/sqrt(dot(h,h)));
    const Mean c{1/sqrt(dot(x,x)),i,remainder(node-NODE-T*t/YEAR,T),Z(dot(e,{cos(node),sin(node),0}),dot(e,{-sin(node)*cos(i),cos(node)*cos(i),sin(i)}))};
    if(k){const double s=acos(min(1.,dot(unit(x),unit(from)))),g=min(1.,(T-turned)/s),w=min(s,T-turned)/2;const auto mean=[&](auto p,auto q){return w*(p+(p+(q-p)*g));};m.a+=mean(last.a,c.a);m.i+=mean(last.i,c.i);m.node+=mean(last.node,c.node);m.e+=mean(last.e,c.e);turned+=s;}
    last=c;from=x;
   }
   if(turned>=T&&(!keep||++extra==3))break;step();
  }
  m.i/=T;m.node/=T;m.e/=T;m.a=T/m.a/(1-norm(m.e));return m; // from the mean of 1/r: J2 makes the mean radius differ from the semi-major axis
 };
 // Start values. "goal" is the inclination that turns the plane once a year in this field without light.
 double goal=inclination;const double react=max(.3,-pow(sin(inclination),2)/cos(inclination))*T/YEAR;
 for(int pass=0;pass<4;pass++){
  const bool end=pass==3;for(int k=0;k<8;k++){place();const Mean m=measure(false);a+=a0-m.a;e+=z0-m.e;node+=(end?start.real()/a0/sin(inclination):0)-m.node;i0+=goal+(end?start.imag()/a0:0)-m.i;}
  place();if(end)break;const Mean m=measure(false);const double t0=t;while(t<10*DAY)step();goal-=(measure(false).node-m.node)*sin(inclination)/(t-t0)/react;
 }
 Five l{};double sumA=0;Z sumE=0,before=0;forces=true;
 for(int k=0;later||t<years*YEAR;k++){
  const double M=T*t/YEAR,middle=M+T*DAY/2/YEAR;Z rate;const Z z=plan(middle,rate);prepare(day,r.h,middle,z);sun=day.sun;light=P/mass*1e-3*day.light;
  const Mean m=k?measure(!later):Mean{a0,goal+start.imag()/a0,start.real()/a0/sin(inclination),z0};
  const double ea=(a0-m.a)/a0,en=-m.node*sin(inclination);const Z ee=plan(k?M+T/2/n*T/YEAR:M,none)-m.e;
  if(later){const Z now(-en*a0,(m.i-goal)*a0);if(k==366){*later=before+(now-before)*.2422;return out;}before=now;}
  else if(k){
   out.height=max(out.height,fabs(ea*a0));out.off=max(out.off,abs(ee)*a0);out.plane=max(out.plane,hypot(en,m.i-goal)*a0);
   Sample s;s.edge.resize(SKY*ACROSS);s.radius.resize(SKY);const V S=sunAt(M),ex=unit(cross({0,0,1},S)),ey=cross(S,ex);const double disk=RHO/(1-.0167*cos(M));
   for(int j=0;j<ACROSS;j++)for(int i=0;i<SKY;i++){
    const double c=disk*(2.*j/(ACROSS-1)-1);const V w=(ex*cos(T*i/SKY)+ey*sin(T*i/SKY))*cos(c)+S*sin(c);size_t top=1;double best=-1e9;for(size_t q=1;q+1<track.size();q++){const double y=dot(track[q],w);if(y>best){best=y;top=q;}}
    const double l=dot(track[top-1],w),n=dot(track[top+1],w),bend=l-2*best+n;s.edge[j*SKY+i]=bend<0?best-(l-n)*(l-n)/(8*bend):best;
   }
   const V e0=unit(cross({0,0,1},cross(track[0],track[5]))),e2=cross(unit(cross(track[0],track[5])),e0);double c=atan2(dot(track[0],e2),dot(track[0],e0));
   for(size_t q=0;q+1<track.size();q++){ // radius at equal angles from the node
    const double turn=remainder(atan2(dot(track[q+1],e2),dot(track[q+1],e0))-c,T),from=c/T*SKY,len=turn/T*SKY;for(double g=ceil(from);g<from+len;g++){const double w=(g-from)/len;s.radius[((int(g)%SKY)+SKY)%SKY]=sqrt(dot(track[q],track[q]))*(1-w)+sqrt(dot(track[q+1],track[q+1]))*w;}c+=turn;
   }
   out.at.push_back(std::move(s));for(V q:track){const double g=dot(q,S);if(g<0)out.clear=min(out.clear,sqrt(dot(q,q)-g*g)+g*tan(disk)-R);}
  }
  // The rates of the elements that the recoil must give. An error disappears in about ten days, that of the plane in more.
  sumA+=ea*DAY/CORRECT;sumE+=ee*(DAY/CORRECT);
  const double unit1=n*a0/light;const Z we=rate-Z(0,1)*turn*z+(ee+sumE*.15)/CORRECT;Five want{(ea+sumA*.15)/CORRECT,we.real(),we.imag(),en/(react*CORRECT)*.25/CORRECT,en/CORRECT};
  for(int j=0;j<5;j++)want[j]=want[j]*unit1-push*day.press[j];
  if(!solve(day,want,cap,l,f))l={};
  out.lack+=1e-3*hypot(l[1],l[2])>.015*cap;double sum=0;for(int j=0;j<PARTS;j++){beam[j]=day.outward[j]*f[j][0]+day.along[j]*f[j][1];sum+=hypot(f[j][0],f[j][1])/PARTS;}out.use+=sum/cap;out.days++;
  while(t<(k+1)*DAY)step();
 }
 return out;
}
// The planes sway within a year. Newton's method finds the start from which the same sway repeats every year.
Z settle(const Ring&r){
 Z s=0,to,p,q;fly(r,1,s,&to);Z err=to,best=0;double least=abs(err);constexpr double D1=2;fly(r,1,D1,&p);fly(r,1,Z(0,D1),&q);
 double a=(p-to).real()/D1-1,c=(p-to).imag()/D1,b=(q-to).real()/D1,e=(q-to).imag()/D1-1;
 for(int k=0;k<6&&least>.05;k++){
  const double det=a*e-b*c;Z move((-err.real()*e+err.imag()*b)/det,(-err.imag()*a+err.real()*c)/det);if(abs(move)>8)move*=8/abs(move);
  s+=move;fly(r,1,s,&to);const Z now=to-s,miss=now-err-Z(a*move.real()+b*move.imag(),c*move.real()+e*move.imag());const double n=norm(move);
  a+=miss.real()*move.real()/n;b+=miss.real()*move.imag()/n;c+=miss.imag()*move.real()/n;e+=miss.imag()*move.imag()/n;err=now;if(abs(err)<least){least=abs(err);best=s;}
 }
 return best;
}
struct Random{uint64_t s;double operator()(){s+=0x9E3779B97F4A7C15ull;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>11)*0x1p-53;}};
template<class F> void everywhere(int n,F job){atomic<int> next{0};vector<thread> pool;for(unsigned t=0;t<max(1u,thread::hardware_concurrency());t++)pool.emplace_back([&]{for(int i;(i=next++)<n;)job(i);});for(auto&t:pool)t.join();}
// Shading begins when two orbits are closer than NEED sides in the sky (as in core_A.py, without its 0.1% of play).
constexpr double NEED=1.0065;
void orbits(const string&bands,double years){
 vector<int> list;for(char b:string("ABCD"))if(bands.find(b)!=string::npos)for(size_t i=0;i<rings.size();i++)if("BACD"[bandOf(rings[i].h)]==b)list.push_back(i);
 vector<Path> paths(list.size());vector<Z> start(list.size());everywhere(list.size(),[&](int q){start[q]=settle(rings[list[q]]);});
 // The plane reacts weakly, so many starts are almost equally good. Neighbours take similar ones: the median of nine orbits.
 everywhere(list.size(),[&](int q){
  vector<double> x,y;for(int i=max(0,q-4);i<=min<int>(list.size()-1,q+4);i++)if(bandOf(rings[list[i]].h)==bandOf(rings[list[q]].h)){x.push_back(start[i].real());y.push_back(start[i].imag());}
  const auto middle=[](vector<double>&v){sort(v.begin(),v.end());return (v[(v.size()-1)/2]+v[v.size()/2])/2;};paths[q]=fly(rings[list[q]],years,{middle(x),middle(y)});
 });
 for(size_t from=0,to;from<list.size();from=to){
  const int b=bandOf(rings[list[from]].h);for(to=from;to<list.size()&&bandOf(rings[list[to]].h)==b;)to++;
  struct Pair{double gap,middle;int day;size_t q;};vector<Pair> pairs;Path all;double use=0;
  for(size_t q=from;q<to;q++){
   const Path&A=paths[q];all.off=max(all.off,A.off);all.height=max(all.height,A.height);all.plane=max(all.plane,A.plane);all.clear=min(all.clear,A.clear);all.lack+=A.lack;all.days+=A.days;use+=A.use;if(q+1==to)break;
   const Path&B=paths[q+1];Pair p{1e9,1e9,0,q};for(size_t t=0;t<min(A.at.size(),B.at.size());t++){const auto&x=b<2?A.at[t].edge:A.at[t].radius,&y=b<2?B.at[t].edge:B.at[t].radius;for(size_t i=0;i<x.size();i++){const double d=y[i]-x[i];if(d<p.gap){p.gap=d;p.day=t+1;}if(b<2&&int(i/SKY)==ACROSS/2)p.middle=min(p.middle,d);}}
   pairs.push_back(p);
  }
  sort(pairs.begin(),pairs.end(),[](const Pair&a,const Pair&b){return a.gap<b.gap;});
  printf("band %c, %zu orbits, smallest %s between neighbours in km:\n","BACD"[b],to-from,b<2?"gaps as seen from the whole Sun (from its centre)":"distances along the radius");
  for(size_t i=0;i<min<size_t>(3,pairs.size());i++){const Pair&p=pairs[i];printf("  %.1f and %.1f   %.4f",rings[list[p.q]].h,rings[list[p.q+1]].h,p.gap);if(b<2)printf(" (%.4f)",p.middle);printf(" on day %d\n",p.day);}
  if(b<2)printf("  pairs that shade each other: %td\n",count_if(pairs.begin(),pairs.end(),[](const Pair&p){return p.gap<NEED*side;}));
  printf("  largest errors: altitude %.0f m, shift %.0f m, plane %.1f km. Light used for steering %.0f%% on average, not enough on %.1f%% of the days",1e3*all.height,1e3*all.off,all.plane,100*use/all.days,100.*all.lack/all.days);
  if(!b)printf(". Closest to the half-shadow of Earth %.1f km",all.clear);puts("");
 }
}
// Works in the plane of each date, in the frame of the stars.
void light(bool row){
 constexpr int JOBS=64,RAYS=2000,SOURCES=12;double panels[4]={},met[4][4]={},all[4]={};long earth=0;mutex lock;for(auto&r:rings)panels[bandOf(r.h)]+=r.panels;
 everywhere(JOBS*4,[&](int job){
  const int band=job%4,date=job/4;if(!panels[band])return;
  Random random{0x9E3779B97F4A7C15ull*(job+77)};const double M=T*date/JOBS;const V sun=sunAt(M),N{cos(NODE+M),sin(NODE+M),0},E{-sin(NODE+M),cos(NODE+M),0};
  struct Place{V e1,e2,shift;int n,band;double a;};vector<Place> at;for(auto&r:rings){const double a=R+r.h,i=T/4+tilt(r.h);const V Q=E*cos(i)+V{0,0,sin(i)};const Z z=between(r.shift,M)*-a;at.push_back({N*a,Q*a,N*z.real()+Q*z.imag(),r.panels,bandOf(r.h),a});}
  const auto edges=[&](const Place&g,double u){V t=g.e2*cos(u)-g.e1*sin(u);t=unit(t-sun*dot(t,sun));return array<V,2>{t,cross(sun,t)};};
  // Orbits that the rays start from, with the beam of the date.
  struct Source{size_t ring;Frame f;Aim aim;};vector<Source> from;
  for(int k=0;k<SOURCES;k++){double pick=panels[band]*(k+random())/SOURCES;size_t self=0,last=0;for(;self<at.size();self++)if(at[self].band==band){last=self;if(pick<at[self].n)break;pick-=at[self].n;}self=last;const Frame f=frameOf(rings[self].h,M);from.push_back({self,f,aimAt(rings[self],f,M)});}
  double got[4]={},sent=0;long down=0;
  for(int k=0;k<RAYS;k++){
   const Source&src=from[k%SOURCES];const size_t self=src.ring;const Place&g=at[self];const double u=T*random();const V p=g.e1*cos(u)+g.e2*sin(u)+g.shift;if(dark(p,sun))continue;
   sent++;const auto f=edges(g,u);const V x=p+f[0]*(side*(random()-.5))+f[1]*(side*(random()-.5));
   // The steering beam, or one of two opposite beams along the edge of Earth for the rest of the light.
   double part;V b=beam(src.f,p,src.aim.angle,part);if(random()*deflected>=part*src.aim.use/(FLAT*(1-LOST[band])))b=unit(cross(sun,p))*(random()<.5?-1:1);
   const double turn=RHO*(2*random()-1),lift=asin(sin(FAN)*sqrt(random()));b=b*cos(turn)+cross(sun,b)*sin(turn);
   const V v=b*cos(lift)+sun*sin(lift);const double t0=dot(v,x);if(t0<0&&dot(x,x)-t0*t0<R*R)down++;
   // In the plane of the sky the ray is a line. Each orbit crosses it at two points, and only squares near them can be met.
   const V side2=cross(sun,b);double first=1e99;int target=-1;const double sx=dot(sun,x);
   for(size_t j=0;j<at.size();j++){
    const Place&o=at[j];const double A=dot(o.e1,side2),B=dot(o.e2,side2),C=dot(x-o.shift,side2),amp=sqrt(A*A+B*B);const double step=T/o.n,u0=j==self?u:T*random();
    if(fabs(C)>amp+side)continue;const double mid=atan2(B,A),w=acos(max(-1.,min(1.,C/amp)));
    for(double c:{mid-w,mid+w}){
     const double slope=max(.02,fabs(sin(w)));const int around=min(o.n/2,int(1.5*side/(o.a*slope*step))+2),near=lround((c-u0)/step);
     for(int i=near-around;i<=near+around;i++){
      if(j==self&&i%o.n==0)continue;const double uu=u0+i*step;const V m0=o.e1*cos(uu)+o.e2*sin(uu)+o.shift;const double t=(dot(sun,m0)-sx)/dot(sun,v);if(!(t>1e-9&&t<first))continue;const V m=x+v*t-m0;if(dot(m,m)>=side*side/2)continue;
      const auto e=edges(o,uu);if(fabs(dot(m,e[0]))<=side/2&&fabs(dot(m,e[1]))<=side/2){first=t;target=o.band;}
     }
    }
   }
   if(target>=0)got[target]++;
  }
  lock_guard<mutex> guard(lock);const double w=sunlight(M);for(int b=0;b<4;b++)met[band][b]+=w*got[b];all[band]+=w*sent;earth+=down;
 });
 if(row){printf("%g",side);for(double n:panels)printf(",%.0f",n*side*side);for(int b=0;b<4;b++)for(int c=0;c<4;c++)printf(",%.5f",all[b]?met[b][c]/all[b]:0);puts("");return;}
 for(int b=0;b<4;b++)if(all[b]){double sum=0;printf("light of band %c that meets","BACD"[b]);for(int c=0;c<4;c++){sum+=met[b][c];printf(" %c %.2f%%","BACD"[c],100*met[b][c]/all[b]);}printf(", in all %.2f%%\n",100*sum/all[b]);}
 printf("rays that meet Earth: %ld\n",earth);
}
int main(int argc,char**argv){
 if(argc<3){puts("pressure_check layout.txt orbits [bands] [years] | light | row");return 1;}
 ifstream in(argv[1]);size_t n=0;in>>n>>mass>>deflected>>absorptance>>side;rings.resize(n);
 for(auto&r:rings){
  in>>r.h>>r.panels;for(Z&z:r.shift){double a,b;in>>a>>b;z={a,b};}
  // Rate of change of the shift, from its Fourier series.
  for(int j=0;j<DATES;j++){r.speed[j]=0;for(int k=1-DATES/2;k<DATES/2;k++){Z c=0;for(int i=0;i<DATES;i++)c+=r.shift[i]*polar(1./DATES,-T*k*i/DATES);r.speed[j]+=c*Z(0,k*T/YEAR)*polar(1.,T*k*j/DATES);}}
 }
 if(!in||!n){puts("bad layout");return 1;}
 const string what=argv[2];if(what=="orbits")orbits(argc>3?argv[3]:"ABCD",argc>4?atof(argv[4]):3);else light(what=="row");
}
