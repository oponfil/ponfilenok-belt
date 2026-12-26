// Ponfilenok Belt | Independent check of the orbits under light pressure
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread pressure_check.cpp -o pressure_check
// Run:   node ../tests/pressure_layout.js 300 30 1 > layout.txt
//        ./pressure_check layout.txt orbits [bands] [years] [flat | passive]   (motion of all orbits, by default ABCD and 3 years.
//          "flat": ribbons that do not swing and twist. "passive": the beam does not hold the twist, only a weak damping is left)
//        ./pressure_check layout.txt neighbours [bands] [years] [difference in %] [free | plane | blind] [gap in m] [passive]   (two panels next to each other on every orbit.
//          "free": no beam corrects the place of the second one. "plane": none corrects it across the plane of a ribbon.
//          "blind": the beam does not know the difference of mass and answers only to errors of place and speed.
//          The gap is that between ribbons at their lower ends where the orbit is slowest, instead of the one in the layout)
//        ./pressure_check layout.txt light     (path of the deflected light)
//        ./pressure_check layout.txt rise      (the same for ribbons of BELT whose beam also holds the plane of the orbit)
//        ./pressure_check layout.txt row       (the same as a line of ../data/fan.csv)
//
// orbits: integrates the motion of a panel of every orbit step by step (Runge-Kutta, 30 s) in the gravity field of
//   Earth with J2, under light pressure and the recoil of its beam. In the shadow of Earth both are absent. From the
//   page the program takes only the planned altitudes and shifts. Once a day it measures one revolution: mean radius,
//   shift (eccentricity vector), node and inclination. Then "solve" finds the beam for the next day, separately for 96
//   parts of the orbit. The same beam does everything: it moves the shift along the plan and keeps the altitude and the
//   plane. It never has more light than the panel deflects, less the share that meets other panels, and its whole fan
//   passes 100 km above Earth. If the light is not enough, the altitude comes first, then the shift, then the plane.
//   The flight starts close to the state that repeats every year. The result for A and B is the smallest free gap between the
//   real outlines of the panels of neighbouring orbits, with their turn, on every day, in 96 directions of the sky and for rays
//   from five lines across the solar disk. Below zero the orbits would shade each other. For C and D it is the smallest distance
//   along the radius.
// neighbours: flies two panels that are next to each other on one orbit. The second one is heavier by "difference". Both send
//   their beam as "solve" says. The second one also corrects its place behind the first with a little more light, all the time.
//   The result is the smallest free gap between the real outlines during one revolution of every day, for rays from the whole Sun.
//   Ribbons also swing and twist, as in ribbon_swing.cpp: Earth turns each of them, light pushes them OFFSET of their sides away from
//   the centre of mass, in opposite directions, and a weak torque damps the turn. All four choices of these directions are flown.
//   Each ribbon also holds its twist with its beam, see HOLDING. The turn changes the pressure on it. The beam corrects this as far as it can.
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
#include <set>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "panel.hpp"
using namespace std;
using Z=complex<double>;
constexpr double MU=398600.4418,J2=1.08262668e-3,YEAR=365.2422*86400;
constexpr double P=1361/299792458.,NODE=282.9*D+T/4;
constexpr int DATES=64;
constexpr double RHO=.26656*D;const double FAN=asin(sin(RHO)*sqrt(M_PI/RHO)),LEAN=2/3.*sin(FAN),FLAT=(1-pow(cos(FAN),3))/3/(sin(FAN)*sin(FAN)/2); // means of sin g and cos g
constexpr double LOST[]={.107,.107,.071,.032}; // share of the light of B, A, C and D (0 to 3) that meets panels and pushes them, as in the page
using V=Vec;
struct Orbit{double h;int panels;Z shift[DATES],speed[DATES];double e;Turns turns;};
const Panel panel;
// A ribbon is a flat rectangle in the plane of its orbit, with the sides "tall" towards the middle of Earth and "broad" along the motion, km.
// It takes the cosine of the angle between the Sun and the normal of the orbit of sunlight. Its beam leaves along the plane, at 0 to FAN
// above it on the side of the Sun. To hold the plane of the orbit the beam rises farther from the plane on one half of the orbit.
bool ribbon=false;double tall=0,broad=0;constexpr double RIBBON_LOST=.05,RISE=20*D;
double border=2434; // the highest altitude of B
int beltOf(double h){return ribbon&&h>=1442-1e-9&&h<=border?0:bandOf(h);}
vector<Orbit> rings;double mass,deflected,absorptance,area,root; // root: square root of the area, km
Z between(const Z*v,double M){double j=fmod(M/T,1.)*DATES;const int i=j;j-=i;return v[i]*(1-j)+v[(i+1)%DATES]*j;}
// Direction of the Sun in the frame of the stars, M is the mean anomaly.
V sunOf(double M){const double l=M+282.9*D+.0334*sin(M),e=23.4393*D;return {cos(l),cos(e)*sin(l),sin(e)*sin(l)};}
double sunlight(double M){double E=M;for(int i=0;i<9;i++)E=M+.0167*sin(E);return pow(1-.0167*cos(E),-2);}
bool dark(V p,V sun){const double z=dot(p,sun);return z<0&&dot(p,p)-z*z<R*R;}
// Frame of an orbit on one date: x and y in its plane, x towards the Sun, y along the motion there.
struct Frame{V sun,x,y,flat;double night;};
Frame frame(double a,double M,V normal){
 Frame f;f.sun=sunOf(M);f.x=unit(f.sun-normal*dot(f.sun,normal));f.y=cross(normal,f.x);f.flat=unit(f.x-f.sun*dot(f.x,f.sun));
 const double edge=sqrt(1-R*R/(a*a))/dot(f.x,f.sun);f.night=edge<1?acos(edge):0;return f;
}
// Share of the deflected light that does not meet panels.
double useful(double h){return ribbon?1-RIBBON_LOST:1-LOST[beltOf(h)];}
// Pressure of sunlight on a ribbon, per unit of light. "n" is the normal of the orbit on the side of the Sun. Mirrored light keeps its speed along the plane.
V pressure(V n,V sun){const double z=dot(n,sun);return (sun-n*z)*(-z*((1-deflected)*absorptance+deflected))-n*(z*z*((1-deflected)*(2-absorptance)+deflected)+z*deflected*LEAN);}
// Pressure and recoil of a ribbon that is turned, so that "n" is its own normal instead of "flat", that of the orbit. It knows its turn and
// asks its beam for the recoil "want" and also for the change of the pressure by the turn. The beam cannot go through the ribbon, and it has
// at most the share "most" of the sunlight that the ribbon receives. Within these limits it gives the nearest recoil.
V turned(V n,V flat,V sun,V want,double most){
 double z=dot(n,sun);if(z<0){n=n*-1;z=-z;most=0;}
 const V F=pressure(n,sun);V v=F+(pressure(flat,sun)+want)*-1;const double s=dot(v,n);if(s<0)v=v-n*s;const double size=sqrt(dot(v,v));
 return F-v*(size>most*z?most*z/size:1);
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
V recoil(const Frame&f,V p,double b){
 if(ribbon){
  const V r=unit(p),n=unit(cross(f.x,f.y)),t=cross(n,r),want=f.x*-cos(b)-f.y*sin(b);const double most=T/2-asin((R+100)/sqrt(dot(p,p))),q=atan2(dot(want,t),dot(want,r)),w=max(-most,min(most,q));
  return (r*cos(w)+t*sin(w))*-fabs(dot(n,f.sun));
 }double part;const V v=beam(f,p,b,part);return v*-part;}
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
Aim aimAt(const Orbit&r,const Frame&f,double M){
 const double a=R+r.h,q=tilt(r.h),push=(1-deflected)*(2-absorptance)+deflected*(1+LEAN),n=sqrt(MU/a)/a,turn=.75*n*J2*(R/a)*(R/a)*(5*sin(q)*sin(q)-1),light=P/mass*1e-3*sunlight(M),most=deflected*FLAT*useful(r.h);
 const V W=unit(cross(f.x,f.y)),lit=W*(dot(W,f.sun)<0?-1:1);
 // First in the frame of the node, then in that of the Sun.
 const Z z=between(r.shift,M),need=(between(r.speed,M)-Z(0,1)*turn*z)*Z(0,1)*(n*a/1.5)/light,axis(dot(f.x,V{cos(NODE+M),sin(NODE+M),0}),dot(f.y,V{cos(NODE+M),sin(NODE+M),0})*-1);
 const Z force=need*conj(axis/abs(axis))-steady(a,f,[&](V){return ribbon?pressure(lit,f.sun):f.sun*-push;});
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
struct Day{V sun,N,Q,W,outward[PARTS],along[PARTS];double light,lit[PARTS],most[PARTS];Five out[PARTS],side[PARTS],press;double cosine=1;V face;};
void prepare(Day&d,double h,double M,Z e){
 const double inclination=T/4+tilt(h);d.sun=sunOf(M);d.light=sunlight(M);d.N={cos(NODE+M),sin(NODE+M),0};d.Q={-d.N.y*cos(inclination),d.N.x*cos(inclination),sin(inclination)};d.W=cross(d.N,d.Q);d.press={};d.face=d.W*(dot(d.W,d.sun)<0?-1:1);d.cosine=ribbon?dot(d.face,d.sun):1;
 for(int k=0;k<PARTS;k++){
  const double u=T*(k+.5)/PARTS,c=cos(u),s=sin(u),a=(R+h)*(1-norm(e))/(1+e.real()*c+e.imag()*s),reach=sqrt(a*a-(R+100)*(R+100));const V r=d.N*c+d.Q*s,t=d.Q*c-d.N*s;
  int lit=0;for(int j=0;j<16;j++){const double v=T*(k+(j+.5)/16)/PARTS;lit+=!dark((d.N*cos(v)+d.Q*sin(v))*a,d.sun);}d.lit[k]=lit/16.;
  const double z=dot(r,d.sun);const V flat=r-d.sun*z;const double away=sqrt(dot(flat,flat));d.outward[k]=flat*(1/away);d.along[k]=cross(d.sun,d.outward[k]);
  double m=-1;for(double f:{0.,.5,1.})m=max(m,(max(0.,-a*z)*sin(f*FAN)-reach)/(a*away*cos(f*FAN)));d.most[k]=acos(max(-1.,min(1.,m)))-.05*D;
  d.out[k]=gauss(d.outward[k],r,t,d.W,c,s,e);d.side[k]=gauss(d.along[k],r,t,d.W,c,s,e);
  if(ribbon){d.outward[k]=r;d.along[k]=t;d.most[k]=T/2-asin((R+100)/a)-.05*D;d.out[k]=gauss(r,r,t,d.W,c,s,e);d.side[k]=gauss(t,r,t,d.W,c,s,e);}
  const Five p=gauss(ribbon?pressure(d.face,d.sun):d.sun*-1,r,t,d.W,c,s,e);for(int j=0;j<5;j++)d.press[j]+=p[j]*d.lit[k]/PARTS;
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
// Corners of a ribbon at the place r with the normal n of its orbit, turned by "pitch" from the vertical in the plane.
array<V,4> corners(V r,V n,double pitch=0){const V up=unit(r),t=cross(n,up),x=t*cos(pitch)-up*sin(pitch),y=up*cos(pitch)+t*sin(pitch);array<V,4> v;int k=0;for(auto [p,q]:{pair{-.5,-.5},{.5,-.5},{.5,.5},{-.5,.5}})v[k++]=x*(broad*p)+y*(tall*q);return v;}
// Swing of a ribbon in the plane of its orbit that the shift z forces: the pull of Earth holds it upright, but it turns evenly.
// Corners of a panel with these sides, from its centre.
array<V,4> corners(const Sides&s){array<V,4> v;int k=0;for(auto [p,q]:{pair{-.5,-.5},{.5,-.5},{.5,.5},{-.5,.5}})v[k++]=s.x*(root*panel.pointX(p,q))+s.y*(root*panel.pointY(q));return v;}
constexpr int SKY=96,ACROSS=5,SPOTS=240;constexpr double STEP=30,DAY=86400,CORRECT=10*DAY;
// One day of an orbit. A and B: edges of the ring in the sky. C and D: heights above the planned radius at equal angles from "node",
// which with "ahead" spans the plane, and the direction to the Sun.
struct Sample{vector<double> outer,inner;vector<float> height;V node,ahead,sun;};
struct Path{double got=0,flat=0,twist=0;double rise=0;int plain=0;vector<array<double,3>> lift;vector<Sample> at;double off=0,height=0,plane=0,use=0,clear=1e9;int days=0,lack=0;};
// How a panel keeps its place next to its neighbour. Light cannot push it along the line to the Sun, so its offset there can be
// reduced only through the pull of Earth, over a whole turn. "gain" gives the push across this line with the smallest sum of its square
// and of FIRM times the square of the offset there, for the six numbers offset and speed * 1/n. "bias" is the answer to a steady push
// of one unit along the line. Both come from the Riccati equation, solved backwards in time until it repeats after a turn.
constexpr double FIRM=1;
struct Hold{V e[2],sun;double P[6][6]={},s[6]={},gain[PARTS][2][6],bias[PARTS][2];};
void prepare(Hold&h,const Day&d,int turns){
 h.sun=ribbon?d.W:d.sun;h.e[0]=unit(cross(h.sun,ribbon?d.N:V{0,0,1}));h.e[1]=cross(h.sun,h.e[0]);constexpr double H=T/PARTS;const double S[3]={h.sun.x,h.sun.y,h.sun.z},E[2][3]={{h.e[0].x,h.e[0].y,h.e[0].z},{h.e[1].x,h.e[1].y,h.e[1].z}};
 const auto rate=[&](const double P[6][6],const double s[6],double u,double dP[6][6],double ds[6]){
  const V r=d.N*cos(u)+d.Q*sin(u);const double q[3]={r.x,r.y,r.z};double A[3][3],C[6][6]={},g[2][6],b[2];
  for(int i=0;i<3;i++)for(int j=0;j<3;j++){A[i][j]=3*q[i]*q[j]-(i==j);C[i][j]=FIRM*((i==j)-S[i]*S[j]);}
  for(int m=0;m<2;m++){for(int j=0;j<6;j++){g[m][j]=0;for(int i=0;i<3;i++)g[m][j]+=E[m][i]*P[i+3][j];}b[m]=0;for(int i=0;i<3;i++)b[m]+=E[m][i]*s[i+3];}
  // X = P * [0 1; A 0]
  double X[6][6];for(int i=0;i<6;i++)for(int j=0;j<3;j++){X[i][j]=0;for(int k=0;k<3;k++)X[i][j]+=P[i][k+3]*A[k][j];X[i][j+3]=P[i][j];}
  for(int i=0;i<6;i++){for(int j=0;j<6;j++)dP[i][j]=X[i][j]+X[j][i]+C[i][j]-g[0][i]*g[0][j]-g[1][i]*g[1][j];
   ds[i]=-g[0][i]*b[0]-g[1][i]*b[1];for(int k=0;k<3;k++)ds[i]+=P[i][k+3]*S[k];if(i<3)for(int k=0;k<3;k++)ds[i]+=A[k][i]*s[k+3];else ds[i]+=s[i-3];}
 };
 // Within the plane of its orbit a ribbon moves independently of its motion across it, and only the first is controlled here. The other one
 // has no weight, so rounding errors in it would never fade. They would grow for years and then spoil the gains. They are removed every day.
 if(ribbon){
  const auto flat=[&](double&x,double&y,double&z){const double q=x*S[0]+y*S[1]+z*S[2];x-=q*S[0];y-=q*S[1];z-=q*S[2];};
  for(int i=0;i<6;i++)for(int m:{0,3})flat(h.P[i][m],h.P[i][m+1],h.P[i][m+2]);
  for(int j=0;j<6;j++)for(int m:{0,3})flat(h.P[m][j],h.P[m+1][j],h.P[m+2][j]);
  for(double&q:h.s)q=0;
 }
 for(int k=turns*PARTS;k--;){
  const int part=k%PARTS;const double u=T*(part+.5)/PARTS;
  double a[6][6],b[6][6],x[6][6],p[6],q[6],y[6];rate(h.P,h.s,u+H,a,p);for(int i=0;i<6;i++){for(int j=0;j<6;j++)x[i][j]=h.P[i][j]+H*a[i][j];y[i]=h.s[i]+H*p[i];}rate(x,y,u,b,q);
  for(int i=0;i<6;i++){for(int j=0;j<6;j++)h.P[i][j]+=H/2*(a[i][j]+b[i][j]);h.s[i]+=H/2*(p[i]+q[i]);}
  for(int m=0;m<2;m++){h.bias[part][m]=0;for(int j=0;j<6;j++)h.gain[part][m][j]=0;for(int i=0;i<3;i++){h.bias[part][m]+=E[m][i]*h.s[i+3];for(int j=0;j<6;j++)h.gain[part][m][j]+=E[m][i]*h.P[i+3][j];}}
 }
}
// The next panel on the same orbit: "heavier" by a share of its mass, "lag" seconds ahead. It returns to its place with up to
// 5% of the light, and "extra" is the largest part used. "gap" is the smallest free gap in the sky, km, "error" the largest
// distance from its place across the line to the Sun, "near" the smallest distance of the centres.
constexpr double OFFSET=.01,DAMPING=.05,SETTLED=3*86400;
// The beam of a ribbon also holds its twist: it rises more on one half of the width than on the other. With one half raised by RISE and the
// other left flat, the torque is deflected * sin(RISE) / 8 of sunlight times the width. HOLDING is the stiffness of this control in units
// of that of the pull of Earth, with critical damping. 0: only the weak damping, as without control.
double HOLDING=10;
// Attitude of a ribbon: axes along its length, along its width and normal to it, and its turn in these axes per second. "side" and "end" are the signs of OFFSET along the width and the length.
struct Turning{
 V a,b,c,w;int side=1,end=1;double push=0;
 // Moments of inertia per mass. "x" is the place, "h" the angular speed of the orbit as a vector, "F" the light pressure per mass on a ribbon facing "face".
 void advance(V x0,V x1,V h,V sun,double light,V facing){
  const double I1=broad*broad/12,I2=tall*tall/12,I3=I1+I2;struct Rate{V a,b,c,w;};
  const auto rate=[&](V a,V b,V c,V w,V x){
   const double r=sqrt(dot(x,x)),g=3*MU/(r*r*r),p=dot(x,a)/r,q=dot(x,b)/r,k=dot(x,c)/r;V T3{g*q*k*(I3-I2),g*k*p*(I1-I3),g*p*q*(I2-I1)};const double d=2*DAMPING*sqrt(MU/(r*r*r));
   T3=T3-V{d*I1*(w.x-dot(h,a)),d*I2*(w.y-dot(h,b)),d*I3*(w.z-dot(h,c))};
   if(light>0){const V F=pressure(dot(c,facing)<0?c*-1:c,sun)*light,M=cross(a*(end*OFFSET*tall)+b*(side*OFFSET*broad),F);T3=T3+V{dot(M,a),dot(M,b),dot(M,c)};}
   if(HOLDING>0&&light>0){
    const double o=sqrt(dot(h,h)),most=deflected*sin(RISE)/8*broad*light*fabs(dot(c,sun)),angle=dot(c,cross(h,x))/(r*o),M=max(-most,min(most,I1*(HOLDING*o*o*angle-2*sqrt(HOLDING)*o*(w.x-dot(h,a)))));
    T3.x+=M;push=4*fabs(M)/(broad*light); // the raised half also pushes the ribbon across its plane
   }
   const V W=a*w.x+b*w.y+c*w.z;return Rate{cross(W,a),cross(W,b),cross(W,c),{(T3.x+(I2-I3)*w.y*w.z)/I1,(T3.y+(I3-I1)*w.z*w.x)/I2,(T3.z+(I1-I2)*w.x*w.y)/I3}};
  };
  const V m=(x0+x1)*.5;const double H=STEP;const Rate A=rate(a,b,c,w,x0),B=rate(a+A.a*(H/2),b+A.b*(H/2),c+A.c*(H/2),w+A.w*(H/2),m),C=rate(a+B.a*(H/2),b+B.b*(H/2),c+B.c*(H/2),w+B.w*(H/2),m),E=rate(a+C.a*H,b+C.b*H,c+C.c*H,w+C.w*H,x1);
  a=unit(a+(A.a+B.a*2+C.a*2+E.a)*(H/6));b=b+(A.b+B.b*2+C.b*2+E.b)*(H/6);w=w+(A.w+B.w*2+C.w*2+E.w)*(H/6);c=unit(cross(a,b));b=cross(c,a);
 }
 array<V,4> corners()const{array<V,4> v;int k=0;for(auto [p,q]:{pair{-.5,-.5},{.5,-.5},{.5,.5},{-.5,.5}})v[k++]=b*(broad*p)+a*(tall*q);return v;}
};
struct Pair{Turning turn[2];int kind=0;double free=0,twist=0;double lit=1;double heavier=0;bool hold=true,across=true,known=true;double side=0,flat=1e9;double lag=0,gap=1e9,error=0,extra=0,near=1e9;V x,v;};
// -ffast-math removes the usual checks for infinite and undefined values, so this one reads the bits.
bool finite(V x){for(double q:{x.x,x.y,x.z}){uint64_t bits;memcpy(&bits,&q,8);if((bits>>52&2047)==2047)return false;}return true;}
// Free gap between two panels seen along a ray: the largest one across any of their sides, as "distance along the side normal".
double apart(const array<V,4>&A,const array<V,4>&B,V ray){
 double best=-1e9;for(const auto*P:{&A,&B})for(int k:{0,1}){const V n=unit(cross((*P)[k+1]-(*P)[k],ray));double a0=1e9,a1=-1e9,b0=1e9,b1=-1e9;for(V q:A){a0=min(a0,dot(q,n));a1=max(a1,dot(q,n));}for(V q:B){b0=min(b0,dot(q,n));b1=max(b1,dot(q,n));}best=max({best,a0-b1,b0-a1});}
 return best;
}
// Place and speed on the same orbit after the time t, with the change of the pull along the way: long ribbons are kilometres apart.
V turnOf(V x,V v){const double q=dot(x,x);return (v-x*(3*dot(x,v)/q))*(-MU/(q*sqrt(q)));}
V ahead(V x,V v,V g,double t){return x+v*t+g*(t*t/2)+turnOf(x,v)*(t*t*t/6);}
V speedAfter(V v,V x,V g,double t){return v+g*t+turnOf(x,v)*(t*t/2);}
// Angle between neighbours that keep a gap in km, as in the page and in ribbon.cpp.
double ribbonLag(const Orbit&r,double gap){const double a=R+r.h;return T/floor(T*(1-2*r.e-6e-4)/(2*atan2((broad+gap)/2,a*(1+r.e)-tall/2))+.001);}
// Motion of one panel. "start" and "later" are the errors of the node and the inclination in km, at the start and after a year.
// "alone" is the turn of a single ribbon.
Path fly(const Orbit&r,double years,Z start,Z*later=nullptr,Pair*pair=nullptr,Turning*alone=nullptr){
 const double a0=R+r.h,q=tilt(r.h),inclination=T/4+q,n=sqrt(MU/a0)/a0,turn=.75*n*J2*(R/a0)*(R/a0)*(5*sin(q)*sin(q)-1),push=(1-deflected)*(2-absorptance)+deflected*(1+LEAN),cap=deflected*FLAT*useful(r.h);
 // Shift on a date and its rate of change, cubic between the 64 dates of the page.
 const auto plan=[&](double M,Z&rate){
  double j=fmod(M/T,1.)*DATES;const int i=j,k=(i+1)%DATES;const double s=j-i,H=YEAR/DATES;const Z a=r.shift[i],b=r.shift[k],p=r.speed[i]*H,q=r.speed[k]*H;
  rate=((a-b)*(6*s*s-6*s)+p*(3*s*s-4*s+1)+q*(3*s*s-2*s))/H;return a*(1+2*s)*(1-s)*(1-s)+p*s*(1-s)*(1-s)+b*s*s*(3-2*s)+q*s*s*(s-1);
 };
 Path out;Z none;const Z z0=plan(0,none);double a=a0,i0=inclination,node=0,t=0;Z e=z0;V x,v,sun{0,0,1};
 const auto place=[&]{const V N{cos(NODE+node),sin(NODE+node),0},Q{-sin(NODE+node)*cos(i0),cos(NODE+node)*cos(i0),sin(i0)};const double p=a*(1-norm(e)),speed=sqrt(MU/p);x=N*(p/(1+e.real()));v=N*(-speed*e.imag())+Q*(speed*(1+e.real()));t=0;};
 Hold hold;Day day;array<double,2> f[PARTS]={};vector<V> beam(PARTS,V{0,0,0}),beam2=beam;Five lost[2]={},seen[2]={};int steps=0;double light=0;bool forces=false;
 const auto pull=[](V x,V F){const double q=dot(x,x),k=-MU/(q*sqrt(q)),c=1.5*J2*R*R/q,z=5*x.z*x.z/q;return V{x.x*k*(1+c*(1-z)),x.y*k*(1+c*(1-z)),x.z*k*(1+c*(3-z))}+F;};
 Turning*const own=!ribbon?nullptr:pair?pair->turn:alone;const auto faceOf=[&](const Turning&q){return dot(q.c,day.face)<0?q.c*-1:q.c;};
 const auto aimed=[&](V x,const vector<V>&beam){double u=atan2(dot(x,day.Q),dot(x,day.N))/T*PARTS-.5;if(u<0)u+=PARTS;const int i=u;const double w=u-i;return beam[i%PARTS]*(1-w)+beam[(i+1)%PARTS]*w;};
 const auto force=[&](V x,const Turning*q=nullptr,V back={0,0,0}){
  if(!forces||dark(x,sun))return V{0,0,0};const V aim=aimed(x,q&&pair&&q!=own?beam2:beam);if(q)return (turned(faceOf(*q),day.face,sun,aim+back,cap)-faceOf(*q)*q->push)*light;return ((ribbon?pressure(day.face,sun):sun*-push)+aim)*light;
 };
 const auto step=[&]{
  const V F=force(x,own),was=x,wasNext=pair?pair->x:x;
  if(pair){
   Pair&p=*pair;const V g=pull(x,F),off=p.x-ahead(x,v,g,p.lag),slip=p.v-speedAfter(v,x,g,p.lag);V G=force(p.x,ribbon?&p.turn[1]:nullptr)*(1/(1+p.heavier));
   const V more=G-force(x+v*p.lag,own);double u=atan2(dot(x,day.Q),dot(x,day.N))/T*PARTS-.5;if(u<0)u+=PARTS;const int part=int(u+.5)%PARTS;
   const V free=ribbon?day.W:sun;const double along=dot(more,free),state[6]={off.x,off.y,off.z,slip.x/n,slip.y/n,slip.z/n};V back=p.known?(more-free*along)*-1:V{0,0,0};
   for(int m=0;m<2;m++){double w=hold.bias[part][m]*along/(n*n);for(int j=0;j<6;j++)w+=hold.gain[part][m][j]*state[j];back=back-hold.e[m]*(w*n*n);}
   // The beam of a ribbon can also push across the plane of the orbit, where the pull of Earth alone would leave a swing undamped.
   if(ribbon&&p.across)back=back-free*((p.known?along:0)+n*n*dot(off,free)*.5+n*dot(slip,free));
   const double size=sqrt(dot(back,back)),cap=.05*light;if(size>cap)back=back*(cap/size);
   if(p.hold&&light>0){G=ribbon?force(p.x,&p.turn[1],back*(1/light))*(1/(1+p.heavier)):G+back;p.extra=max(p.extra,min(size,cap)/light);}
   const V flat=off-free*dot(off,free);if(t>DAY){p.error=max(p.error,sqrt(dot(flat,flat)));p.side=max(p.side,fabs(dot(off,free)));}
   V&x=p.x,&v=p.v;const V k1=pull(x,G),v2=v+k1*(STEP/2),k2=pull(x+v*(STEP/2),G),v3=v+k2*(STEP/2),k3=pull(x+v2*(STEP/2),G),v4=v+k3*STEP,k4=pull(x+v3*STEP,G);
   x=x+(v+v2*2+v3*2+v4)*(STEP/6);v=v+(k1+k2*2+k3*2+k4)*(STEP/6);
  }
  const V k1=pull(x,F),v2=v+k1*(STEP/2),k2=pull(x+v*(STEP/2),F),v3=v+k2*(STEP/2),k3=pull(x+v2*(STEP/2),F),v4=v+k3*STEP,k4=pull(x+v3*STEP,F);
  x=x+(v+v2*2+v3*2+v4)*(STEP/6);v=v+(k1+k2*2+k3*2+k4)*(STEP/6);t+=STEP;
  // What the turn of each ribbon changes in the elements of its orbit, per unit of light.
  if(own&&forces){steps++;for(int i=0;i<(pair?2:1);i++){const V y=i?pair->x:x;if(dark(y,sun))continue;const V up=unit(y),aim=aimed(y,i?beam2:beam),F=turned(faceOf(own[i]),day.face,sun,aim,cap)-faceOf(own[i])*own[i].push+(pressure(day.face,sun)+aim)*-1;const Five g=gauss(F,up,cross(day.W,up),day.W,dot(up,day.N),dot(up,day.Q),e);for(int j=0;j<5;j++)seen[i][j]+=g[j];}}
  if(own&&forces&&!dark(x,sun)){const V n=faceOf(*own);out.got+=max(0.,dot(n,sun))*light;out.flat+=day.cosine*light;}
  if(alone&&forces){const V h=cross(x,v);alone->advance(was,x,h*(1/dot(x,x)),sun,dark(x,sun)?0:light,day.face);out.twist=max(out.twist,fabs(asin(dot(alone->c,unit(cross(unit(h),x))))));}
  if(pair&&ribbon&&forces)for(int i:{0,1}){const V at=i?pair->x:x,h=cross(at,i?pair->v:v);pair->turn[i].advance(i?wasNext:was,at,h*(1/dot(at,at)),sun,dark(at,sun)?0:light,day.face);}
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
 if(alone){const V h=cross(x,v);alone->a=unit(x);alone->c=unit(h);alone->b=cross(alone->c,alone->a);alone->w={0,0,sqrt(dot(h,h))/dot(x,x)};}
 if(pair){pair->lag=T/r.panels/n;const V g=pull(x,V{0,0,0});pair->x=ahead(x,v,g,pair->lag);pair->v=speedAfter(v,x,g,pair->lag);
  if(ribbon){
   if(pair->free>0)pair->lag=ribbonLag(r,pair->free)/n,pair->x=ahead(x,v,g,pair->lag),pair->v=speedAfter(v,x,g,pair->lag);
   for(int i:{0,1}){const V at=i?pair->x:x,h=cross(at,i?pair->v:v);Turning&q=pair->turn[i];q.a=unit(at);q.c=unit(h);q.b=cross(q.c,q.a);q.w={0,0,sqrt(dot(h,h))/dot(at,at)};q.side=(i^(pair->kind&1))?-1:1;q.end=(i^(pair->kind>>1))?-1:1;}
  }
 }
 Five l1{},l2{};double sumA=0;Z sumE=0,before=0;forces=true;
 for(int k=0;later||t<years*YEAR;k++){
  const double M=T*t/YEAR,middle=M+T*DAY/2/YEAR;Z rate;const Z z=plan(middle,rate);prepare(day,r.h,middle,z);if(pair)prepare(hold,day,k?2:12);sun=day.sun;light=P/mass*1e-3*day.light;
  const Mean m=k?measure(!later):Mean{a0,goal+start.imag()/a0,start.real()/a0/sin(inclination),z0};
  const double ea=(a0-m.a)/a0,en=-m.node*sin(inclination);const Z ee=plan(k?M+T/2/n*T/YEAR:M,none)-m.e;
  if(later){const Z now(-en*a0,(m.i-goal)*a0);if(k==366){*later=before+(now-before)*.2422;return out;}before=now;}
  else if(k){
   out.height=max(out.height,fabs(ea*a0));out.off=max(out.off,abs(ee)*a0);out.plane=max(out.plane,hypot(en,m.i-goal)*a0);
   Sample s;const V S=sunOf(M),normal=unit(cross(track[0],track[5])),ex=unit(cross({0,0,1},S)),ey=cross(S,ex);const double disk=RHO/(1-.0167*cos(M));
   if(beltOf(r.h)<2){s.outer.resize(SKY*ACROSS);s.inner.resize(SKY*ACROSS);}else s.height.resize(SPOTS);
   if(beltOf(r.h)<2)for(int j=0;j<ACROSS;j++)for(int i=0;i<SKY;i++){
    const double c=disk*(2.*j/(ACROSS-1)-1);const V w=(ex*cos(T*i/SKY)+ey*sin(T*i/SKY))*cos(c)+S*sin(c);size_t top=1;double best=-1e9;for(size_t q=1;q+1<track.size();q++){const double y=dot(track[q],w);if(y>best){best=y;top=q;}}
    const double l=dot(track[top-1],w),n=dot(track[top+1],w),bend=l-2*best+n;const double edge=bend<0?best-(l-n)*(l-n)/(8*bend):best,c0=dot(normal,S);
    // The corners of the panel at this place. Those before and behind it rise above the curved orbit.
    double most=0,least=0;const V tangent=unit((track[top+1]-track[top-1])*.5+(track[top+1]+track[top-1]-track[top]*2)*(bend<0?(l-n)/(2*bend):0));
    for(V q:ribbon?corners(track[top],normal):corners(sidesOf(tangent,normal,S,r.turns))){most=max(most,dot(q,w));least=min(least,dot(q,w));}
    s.outer[j*SKY+i]=edge+most+pow(ribbon?broad/2:root*panel.radius(),2)/(2*a0*c0*c0);s.inner[j*SKY+i]=edge+least;
   }
   else{
    const V e0=unit(cross({0,0,1},normal)),e2=cross(normal,e0);double c=atan2(dot(track[0],e2),dot(track[0],e0));s.node=e0;s.ahead=e2;s.sun=S;
    for(size_t q=0;q+1<track.size();q++){
     const double turn=remainder(atan2(dot(track[q+1],e2),dot(track[q+1],e0))-c,T),from=c/T*SPOTS,len=turn/T*SPOTS;for(double g=ceil(from);g<from+len;g++){const double w=(g-from)/len;s.height[((int(g)%SPOTS)+SPOTS)%SPOTS]=sqrt(dot(track[q],track[q]))*(1-w)+sqrt(dot(track[q+1],track[q+1]))*w-a0;}c+=turn;
    }
   }
   out.at.push_back(std::move(s));for(V q:track){if(ribbon)q=q*(1-tall/2/sqrt(dot(q,q)));const double g=dot(q,S);if(g<0)out.clear=min(out.clear,sqrt(dot(q,q)-g*g)+g*tan(disk)-R);}
  }
  // The rates of the elements that the recoil must give. An error disappears in about ten days, that of the plane in more.
  sumA+=ea*DAY/CORRECT;sumE+=ee*(DAY/CORRECT);
  const double unit1=n*a0/light;const Z we=rate-Z(0,1)*turn*z+(ee+sumE*.15)/CORRECT;Five want{(ea+sumA*.15)/CORRECT,we.real(),we.imag(),en/(react*CORRECT)*.25/CORRECT,en/CORRECT};
  for(int j=0;j<5;j++)want[j]=want[j]*unit1-(ribbon?1:push)*day.press[j];
  // The plane of a ribbon: the beam rises more on one half of the orbit. The recoil across the plane is -(b + A cos u + B sin u), never less than 0.
  // A turned ribbon knows what its turn has changed on the day before, and plans the opposite.
  if(own){for(int i:{0,1})for(int j=0;j<5;j++){if(steps)lost[i][j]+=(seen[i][j]/steps-lost[i][j])*.5;seen[i][j]=0;}steps=0;}
  const Five plain=want;for(int who=pair&&own?1:0;who>=0;who--){want=plain;if(own)for(int j=0;j<5;j++)want[j]-=lost[who][j];
  double A=0,B=0,room=cap*day.cosine;
  if(ribbon){
   double m[3]={};for(int k=0;k<PARTS;k++){const double u=T*(k+.5)/PARTS,c=cos(u),s=sin(u),o=1/(1+z.real()*c+z.imag()*s),w=o*o*o*day.lit[k]/PARTS;m[0]+=w*c*c;m[1]+=w*c*s;m[2]+=w*s*s;}
   const double q=m[0]*m[2]-m[1]*m[1];A=(want[3]*m[2]-want[4]*m[1])/q;B=(want[4]*m[0]-want[3]*m[1])/q;
   const double size=hypot(A,B),limit=room*(sin(RISE)-LEAN)/2;if(size>limit){A*=limit/size;B*=limit/size;out.plain++;}
   out.lift.push_back({hypot(A,B)/room,A/room,B/room});const double top=min(1.,LEAN+2*min(size,limit)/room);out.rise=max(out.rise,asin(top));room*=sqrt(1-top*top);want[3]=want[4]=0;
  }
  Five&l=who?l2:l1;if(!solve(day,want,room,l,f))l={};
  out.lack+=1e-3*hypot(l[1],l[2])>.015*room;double sum=0;for(int j=0;j<PARTS;j++){(who?beam2:beam)[j]=day.outward[j]*f[j][0]+day.along[j]*f[j][1];sum+=hypot(f[j][0],f[j][1])/PARTS;if(ribbon){const double u=T*(j+.5)/PARTS;(who?beam2:beam)[j]=(who?beam2:beam)[j]-day.W*((dot(day.W,day.face)<0?-1:1)*hypot(A,B)-A*cos(u)-B*sin(u));}}out.use+=sum/(cap*day.cosine);out.days++;}
  if(pair&&!finite(pair->x)){puts("a panel is lost: its place is not a number");exit(1);}
  while(t<(k+1)*DAY){
   step();if(!pair||t-k*DAY>6*3600||(ribbon&&t<SETTLED))continue;
   const V n=unit(cross(x,v));auto A=ribbon?pair->turn[0].corners():corners(sidesOf(v,n,sun,r.turns)),B=ribbon?pair->turn[1].corners():corners(sidesOf(pair->v,n,sun,r.turns));for(V&q:A)q=q+x;for(V&q:B)q=q+pair->x;const V d=pair->x-x;pair->near=min(pair->near,sqrt(dot(d,d)));
   const V e=unit(cross(sun,{0,0,1})),w=cross(sun,e);const double s=sin(RHO/(1-.0167*cos(M)));if(ribbon)for(int i:{0,1})pair->twist=max(pair->twist,fabs(asin(dot(pair->turn[i].c,unit(cross(n,i?pair->x:x))))));pair->gap=min(pair->gap,apart(A,B,sun));if(ribbon){const double q=apart(A,B,n);pair->flat=min(pair->flat,q);pair->gap=min(pair->gap,q);}for(int j=0;j<8;j++)pair->gap=min(pair->gap,apart(A,B,sun+e*(s*cos(T*j/8))+w*(s*sin(T*j/8))));
  }
 }
 return out;
}
// The planes sway within a year. Newton's method finds the start from which the same sway repeats every year.
Z settle(const Orbit&r){
 Z s=0,to,p,q;fly(r,1,s,&to);Z err=to,best=0;double least=abs(err);constexpr double D1=2;fly(r,1,D1,&p);fly(r,1,Z(0,D1),&q);
 double a=(p-to).real()/D1-1,c=(p-to).imag()/D1,b=(q-to).real()/D1,e=(q-to).imag()/D1-1;
 for(int k=0;k<6&&least>.05;k++){
  const double det=a*e-b*c;Z move((-err.real()*e+err.imag()*b)/det,(-err.imag()*a+err.real()*c)/det);if(abs(move)>8)move*=8/abs(move);
  s+=move;fly(r,1,s,&to);const Z now=to-s,miss=now-err-Z(a*move.real()+b*move.imag(),c*move.real()+e*move.imag());const double n=norm(move);
  a+=miss.real()*move.real()/n;b+=miss.real()*move.imag()/n;c+=miss.imag()*move.real()/n;e+=miss.imag()*move.imag()/n;err=now;if(abs(err)<least){least=abs(err);best=s;}
 }
 return best;
}
template<class F> void everywhere(int n,F job){atomic<int> next{0};vector<thread> pool;for(unsigned t=0;t<max(1u,thread::hardware_concurrency());t++)pool.emplace_back([&]{for(int i;(i=next++)<n;)job(i);});for(auto&t:pool)t.join();}
// The starts of a list of orbits. The plane reacts weakly, so many starts are almost equally good. Neighbours take similar ones:
// the median of nine orbits.
vector<Z> starts(const vector<int>&list){
 vector<Z> start(list.size()),out=start;everywhere(list.size(),[&](int q){start[q]=settle(rings[list[q]]);});
 for(int q=0;q<int(list.size());q++){
  vector<double> x,y;for(int i=max(0,q-4);i<=min<int>(list.size()-1,q+4);i++)if(beltOf(rings[list[i]].h)==beltOf(rings[list[q]].h)){x.push_back(start[i].real());y.push_back(start[i].imag());}
  const auto middle=[](vector<double>&v){sort(v.begin(),v.end());return (v[(v.size()-1)/2]+v[v.size()/2])/2;};out[q]={middle(x),middle(y)};
 }
 return out;
}
// Can panels of two neighbouring orbits of C or D touch on this day? All panels are parallel and face the Sun, so they touch only
// if the line between their centres is perpendicular to sunlight and they overlap as seen from the Sun. For every place on the
// first orbit this finds the place on the second one where that line is perpendicular. The result is the distance of the
// centres there divided by the one at which the panels touch, the smallest over the orbit.
double contact(const Sample&A,double a,const function<double(double)>&turns,const Sample&B,double b){
 const auto at=[](const Sample&s,double a,double g){const int i=lround(g);const double w=g-i;const auto h=[&](int k){return double(s.height[((k%SPOTS)+SPOTS)%SPOTS]);};
  const double r=a+h(i)+w*(h(i+1)-h(i-1))/2+w*w*(h(i+1)-2*h(i)+h(i-1))/2,c=g*T/SPOTS;return s.node*(r*cos(c))+s.ahead*(r*sin(c));};
 double least=1e9;const V normal=cross(A.node,A.ahead);
 for(int i=0;i<SPOTS;i++){
  const V p=at(A,a,i),v=unit(at(A,a,i+.5)-at(A,a,i-.5));const double g=atan2(dot(p,B.ahead),dot(p,B.node))/T*SPOTS;
  const V q=at(B,b,g),along=unit(at(B,b,g+.5)-at(B,b,g-.5)),off=q-p;const double way=dot(along,A.sun);if(fabs(way)<1e-6)continue;
  const V d=off-along*(dot(off,A.sun)/way);const Sides s=sidesOf(v,normal,A.sun,turns);const double X=dot(d,s.x)/root,Y=dot(d,s.y)/root;
  // Two equal parallelograms overlap while the offset lies within one of twice the size.
  least=min(least,max(fabs(Y)/panel.height,fabs(X-Y*panel.shear/panel.height)/panel.base));
 }
 return least;
}
void orbits(const string&bands,double years,bool turning){
 vector<int> list;for(char b:string("ABCD"))if(bands.find(b)!=string::npos)for(size_t i=0;i<rings.size();i++)if("BACD"[beltOf(rings[i].h)]==b)list.push_back(i);
 vector<Path> paths(list.size());const auto start=starts(list);vector<Turning> turns(list.size());everywhere(list.size(),[&](int q){turns[q].side=q&1?-1:1;turns[q].end=q&2?-1:1;paths[q]=fly(rings[list[q]],years,start[q],nullptr,nullptr,turning?&turns[q]:nullptr);});
 for(size_t from=0,to;from<list.size();from=to){
  const int b=beltOf(rings[list[from]].h);for(to=from;to<list.size()&&beltOf(rings[list[to]].h)==b;)to++;
  struct Pair{double gap,middle;int day;size_t q;double touch=1e9;};vector<Pair> pairs(to-from-1);Path all;double use=0;
  for(size_t q=from;q<to;q++){
   const Path&A=paths[q];all.off=max(all.off,A.off);all.height=max(all.height,A.height);all.plane=max(all.plane,A.plane);all.clear=min(all.clear,A.clear);all.lack+=A.lack;all.rise=max(all.rise,A.rise);all.plain+=A.plain;all.days+=A.days;use+=A.use;if(q+1==to)break;
  }
  everywhere(to-from-1,[&](int n){
   const size_t q=from+n;const Path&A=paths[q],&B=paths[q+1];const double a=R+rings[list[q]].h,c=R+rings[list[q+1]].h;Pair p{1e9,1e9,0,q};
   for(size_t t=0;t<min(A.at.size(),B.at.size());t++){
    const Sample&x=A.at[t],&y=B.at[t];
    if(b<2)for(size_t i=0;i<x.outer.size();i++){const double d=y.inner[i]-x.outer[i];if(d<p.gap){p.gap=d;p.day=t+1;}if(int(i/SKY)==ACROSS/2)p.middle=min(p.middle,d);}
    else{for(int i=0;i<SPOTS;i++){const double d=y.height[i]-x.height[i]+c-a;if(d<p.gap){p.gap=d;p.day=t+1;}}p.touch=min(p.touch,ribbon?0:contact(x,a,rings[list[q]].turns,y,c));}
   }
   // Upright ribbons cannot touch while their centres are farther apart along the radius than their length.
   if(ribbon&&b>1)p.touch=p.gap/tall;
   pairs[n]=p;
  });
  if(b>1){const auto p=min_element(pairs.begin(),pairs.end(),[](const Pair&a,const Pair&b){return a.touch<b.touch;});printf("band %c, panels of neighbouring orbits %s: centres stay at least %.3f times as far apart as when they touch, %.1f and %.1f\n","BACD"[b],p->touch>1?"never touch":"CAN TOUCH",p->touch,rings[list[p->q]].h,rings[list[p->q+1]].h);}
  sort(pairs.begin(),pairs.end(),[](const Pair&a,const Pair&b){return a.gap<b.gap;});
  printf("band %c, %zu orbits, smallest %s between neighbours in km:\n","BACD"[b],to-from,b<2?"free gaps as seen from the whole Sun (from its centre)":"distances along the radius");
  for(size_t i=0;i<min<size_t>(3,pairs.size());i++){const Pair&p=pairs[i];printf("  %.1f and %.1f   %.4f",rings[list[p.q]].h,rings[list[p.q+1]].h,p.gap);if(b<2)printf(" (%.4f)",p.middle);printf(" on day %d\n",p.day);}
  if(b<2)printf("  pairs that shade each other: %td\n",count_if(pairs.begin(),pairs.end(),[](const Pair&p){return p.gap<0;}));
  printf("  largest errors: altitude %.0f m, shift %.0f m, plane %.1f km. Light used for steering %.0f%% on average, not enough on %.1f%% of the days",1e3*all.height,1e3*all.off,all.plane,100*use/all.days,100.*all.lack/all.days);
  if(!b)printf(". Closest to the half-shadow of Earth %.1f km",all.clear);puts("");
  if(ribbon)printf("  to hold the plane the beam rises up to %.1f degrees on average above it, not enough on %.1f%% of the days\n",all.rise/D,100.*all.plain/all.days);
  if(ribbon&&turning){double sum=0,n=0,twist=0;for(size_t q=from;q<to;q++){const double w=rings[list[q]].panels;sum+=w*paths[q].got/paths[q].flat;n+=w;twist=max(twist,paths[q].twist);}printf("  the ribbons twist by up to %.2f degrees and receive %.2f%% less light than flat ones\n",twist/D,100*(1-sum/n));}
 }
}
void neighbours(const string&bands,double years,double heavier,bool hold,bool across,bool known,double free){
 for(char b:string("ABCD"))if(bands.find(b)!=string::npos){
  vector<int> list;for(size_t i=0;i<rings.size();i++)if("BACD"[beltOf(rings[i].h)]==b)list.push_back(i);if(list.empty())continue;
  if(ribbon){const size_t m=list.size();for(size_t i=0;i<3*m;i++)list.push_back(list[i]);}vector<Pair> pairs(list.size());const auto start=years>1?starts(list):vector<Z>(list.size());everywhere(list.size(),[&](int q){pairs[q].free=free;pairs[q].kind=ribbon?4*q/int(list.size()):0;pairs[q].heavier=heavier;pairs[q].hold=hold;pairs[q].across=across;pairs[q].known=known;const Path o=fly(rings[list[q]],years,start[q],nullptr,&pairs[q]);if(ribbon)pairs[q].lit=o.got/o.flat;});
  size_t worst=0;double error=0,side=0,flat=1e9,extra=0,near=1e9,twist=0;for(size_t q=0;q<pairs.size();q++){side=max(side,pairs[q].side);flat=min(flat,pairs[q].flat);if(pairs[q].gap<pairs[worst].gap)worst=q;error=max(error,pairs[q].error);extra=max(extra,pairs[q].extra);twist=max(twist,pairs[q].twist);near=min(near,pairs[q].near);}
  set<double> dark;for(size_t i=0;i<pairs.size();i++)if(pairs[i].gap<0)dark.insert(rings[list[i]].h); // a ribbon is flown four times on each orbit
  printf("band %c, neighbours on each of %zu orbits, the second one heavier by %.1f%%: smallest free gap as seen from the whole Sun %.2f m at %.1f km, centres at least %.1f m apart, off its place by up to %.2f m along the panel and %.2f m across it, extra light for this up to %.2f%% of sunlight, orbits with shade %zu\n",b,list.size()/(ribbon?4:1),100*heavier,1e3*pairs[worst].gap,rings[list[worst]].h,1e3*near,1e3*error,1e3*side,100*extra,dark.size());
  if(ribbon)printf("  in the plane of the orbit the gap is at least %.2f m, the twist up to %.2f degrees\n",1e3*flat,twist/D);
  if(ribbon){double sum=0,all=0,least=1;for(size_t q=0;q<pairs.size();q++){const double w=rings[list[q]].panels;sum+=w*pairs[q].lit;all+=w;least=min(least,pairs[q].lit);}printf("  the turned ribbons receive %.2f%% less light than flat ones, on one orbit up to %.2f%%\n",100*(1-sum/all),100*(1-least));}
 }
}
// Works in the plane of each date, in the frame of the stars.
void light(bool row){
 const int JOBS=64,RAYS=2000,SOURCES=12;const double reach=root*panel.radius();double panels[4]={},met[4][4]={},all[4]={};long earth=0;mutex lock;for(auto&r:rings)panels[beltOf(r.h)]+=r.panels;
 everywhere(JOBS*4,[&](int job){
  const int band=job%4,date=job/4;if(!panels[band])return;
  Random random{0x9E3779B97F4A7C15ull*(job+77)};const double M=T*date/JOBS;const V sun=sunOf(M),N{cos(NODE+M),sin(NODE+M),0},E{-sin(NODE+M),cos(NODE+M),0};
  struct Place{V e1,e2,shift;int n,band;double a;const Turns*turns;};vector<Place> at;for(auto&r:rings){const double a=R+r.h,i=T/4+tilt(r.h);const V Q=E*cos(i)+V{0,0,sin(i)};const Z z=between(r.shift,M)*-a;at.push_back({N*a,Q*a,N*z.real()+Q*z.imag(),r.panels,beltOf(r.h),a,&r.turns});}
  const auto sides=[&](const Place&g,double u){return sidesOf(g.e2*cos(u)-g.e1*sin(u),unit(cross(g.e1,g.e2)),sun,*g.turns);};
  // Orbits that the rays start from, with the beam of the date.
  struct Source{size_t ring;Frame f;Aim aim;};vector<Source> from;
  for(int k=0;k<SOURCES;k++){double pick=panels[band]*(k+random())/SOURCES;size_t self=0,last=0;for(;self<at.size();self++)if(at[self].band==band){last=self;if(pick<at[self].n)break;pick-=at[self].n;}self=last;const Frame f=frameOf(rings[self].h,M);from.push_back({self,f,aimAt(rings[self],f,M)});}
  double got[4]={},sent=0;long down=0;
  for(int k=0;k<RAYS;k++){
   const Source&src=from[k%SOURCES];const size_t self=src.ring;const Place&g=at[self];const double u=T*random();const V p=g.e1*cos(u)+g.e2*sin(u)+g.shift;if(dark(p,sun))continue;
   sent++;const Sides f=sides(g,u);const double p1=random()-.5,p2=random()-.5;const V x=p+f.x*(root*panel.pointX(p1,p2))+f.y*(root*panel.pointY(p2));
   // The steering beam, or one of two opposite beams along the edge of Earth for the rest of the light.
   double part;V b=beam(src.f,p,src.aim.angle,part);if(random()*deflected>=part*src.aim.use/(FLAT*(1-LOST[band])))b=unit(cross(sun,p))*(random()<.5?-1:1);
   const double turn=RHO*(2*random()-1),lift=asin(sin(FAN)*sqrt(random()));b=b*cos(turn)+cross(sun,b)*sin(turn);
   const V v=b*cos(lift)+sun*sin(lift);const double t0=dot(v,x);if(t0<0&&dot(x,x)-t0*t0<R*R)down++;
   // In the plane of the sky the ray is a line. Each orbit crosses it at two points, and only panels near them can be met.
   const V across=cross(sun,b);double first=1e99;int target=-1;const double sx=dot(sun,x);
   for(size_t j=0;j<at.size();j++){
    const Place&o=at[j];const double A=dot(o.e1,across),B=dot(o.e2,across),C=dot(x-o.shift,across),amp=sqrt(A*A+B*B);const double step=T/o.n,u0=j==self?u:T*random();
    if(fabs(C)>amp+reach)continue;const double mid=atan2(B,A),w=acos(max(-1.,min(1.,C/amp)));
    for(double c:{mid-w,mid+w}){
     const double slope=max(.02,fabs(sin(w)));const int around=min(o.n/2,int(2*reach/(o.a*slope*step))+2),near=lround((c-u0)/step);
     for(int i=near-around;i<=near+around;i++){
      if(j==self&&i%o.n==0)continue;const double uu=u0+i*step;const V m0=o.e1*cos(uu)+o.e2*sin(uu)+o.shift;const double t=(dot(sun,m0)-sx)/dot(sun,v);if(!(t>1e-9&&t<first))continue;const V m=x+v*t-m0;if(dot(m,m)>=reach*reach)continue;
      const Sides e=sides(o,uu);if(panel.covers(dot(m,e.x)/root,dot(m,e.y)/root)){first=t;target=o.band;}
     }
    }
   }
   if(target>=0)got[target]++;
  }
  lock_guard<mutex> guard(lock);const double w=sunlight(M);for(int b=0;b<4;b++)met[band][b]+=w*got[b];all[band]+=w*sent;earth+=down;
 });
 if(row){printf("%g",area);for(double n:panels)printf(",%.0f",n*area);for(int b=0;b<4;b++)for(int c=0;c<4;c++)printf(",%.5f",all[b]?met[b][c]/all[b]:0);puts("");return;}
 for(int b=0;b<4;b++)if(all[b]){double sum=0;printf("light of band %c that meets","BACD"[b]);for(int c=0;c<4;c++){sum+=met[b][c];printf(" %c %.2f%%","BACD"[c],100*met[b][c]/all[b]);}printf(", in all %.2f%%\n",100*sum/all[b]);}
 printf("rays that meet Earth: %ld\n",earth);
}
// The same for ribbons. A ray leaves the plane of its own orbit and cannot meet a panel there. It crosses the plane of every other
// orbit once, and the panels cover the same share of a circle everywhere on the orbit.
// With "rise" the fan is tilted away from the plane of the orbit as the flight of a year needs it to hold this plane.
void ribbonLight(bool row,bool rise){
 const int RAYS=6000;vector<Path> flown(rings.size());
 if(rise){
  vector<int> list;for(size_t i=0;i<rings.size();i++)if(beltOf(rings[i].h)==0)list.push_back(i);const auto start=starts(list);everywhere(list.size(),[&](int q){flown[list[q]]=fly(rings[list[q]],1,start[q]);flown[list[q]].at.clear();});
  vector<double> all;double mean=0;for(int i:list)for(auto [b,A,B]:flown[i].lift){all.push_back(asin(min(1.,LEAN+2*b))/D);mean+=asin(min(1.,LEAN+b))/D;}
  printf("the fan rises by %.1f degrees on average, its middle at the highest point of an orbit:",mean/all.size());for(double g:{5.,6.,7.,8.,9.,10.,12.,15.})printf(" above %g on %.0f%% of the days,",g,100.*count_if(all.begin(),all.end(),[&](double v){return v>g;})/all.size());printf(" at most %.1f\n",*max_element(all.begin(),all.end()));
 }
 double met[4][4]={},all[4]={},panels[4]={};long earth=0;mutex lock;for(auto&r:rings)panels[beltOf(r.h)]+=r.panels;
 everywhere(DATES*4,[&](int job){
  const int band=job%4,date=job/4;if(!panels[band])return;Random random{0x9E3779B97F4A7C15ull*(job+77)};const double M=T*date/DATES;const V sun=sunOf(M);
  struct Place{Frame f;V n;Z z;double a;int panels,band;Aim aim{-1,0};V node{},ahead{};array<double,3> lift{};};vector<Place> at;
  for(auto&r:rings){Place g;g.f=frameOf(r.h,M);g.n=unit(cross(g.f.x,g.f.y));if(dot(g.n,sun)<0)g.n=g.n*-1;const V N{cos(NODE+M),sin(NODE+M),0},Q=cross(unit(cross(g.f.x,g.f.y)),N);const Z z=between(r.shift,M);const V e=N*z.real()+Q*z.imag();g.z={dot(e,g.f.x),dot(e,g.f.y)};g.a=R+r.h;g.panels=r.panels;g.band=beltOf(r.h);g.node=N;g.ahead=Q;if(const auto&l=flown[&r-&rings[0]].lift;!l.empty())g.lift=l[min(l.size()-1,size_t(date*365./DATES))];at.push_back(g);}
  double got[4]={},sent=0;long down=0;
  for(int k=0;k<RAYS;k++){
   double pick=panels[band]*(k+random())/RAYS;size_t self=0,last=0;for(;self<at.size();self++)if(at[self].band==band){last=self;if(pick<at[self].panels)break;pick-=at[self].panels;}self=last;Place&g=at[self];
   if(g.aim.use<0)g.aim=aimAt(rings[self],g.f,M);
   const double u=T*random();const V up=g.f.x*cos(u)+g.f.y*sin(u),t=cross(unit(cross(g.f.x,g.f.y)),up);const double a=g.a*(1-norm(g.z))/(1+g.z.real()*cos(u)+g.z.imag()*sin(u));if(dark(up*a,sun))continue;
   const double Z0=dot(g.n,sun);sent+=Z0;const V x=up*(a+tall*(random()-.5))+t*(broad*(random()-.5));
   V b;if(random()*deflected<g.aim.use/(FLAT*useful(rings[self].h)))b=recoil(g.f,up*a,g.aim.angle)*(-1/Z0);else b=t*(random()<.5?-1:1);
   const double turn=RHO*(2*random()-1),tilted=asin(min(1.,LEAN+max(0.,g.lift[0]-g.lift[1]*dot(up,g.node)-g.lift[2]*dot(up,g.ahead))))-asin(LEAN),lift=tilted+asin(sin(FAN)*sqrt(Z0*random()));b=b*cos(turn)+cross(g.n,b)*sin(turn);const V v=b*cos(lift)+g.n*sin(lift);
   const double t0=dot(v,x);if(t0<0&&dot(x,x)-t0*t0<R*R){down++;continue;}
   double first=1e99;int target=-1;
   for(size_t j=0;j<at.size();j++)if(j!=self){
    const Place&o=at[j];const double q=-dot(x,o.n)/dot(v,o.n);if(!(q>1e-9&&q<first))continue;const V m=x+v*q;const double c=dot(m,o.f.x),s=dot(m,o.f.y),d=hypot(c,s);
    if(fabs(d-o.a*(1-norm(o.z))/(1+(o.z.real()*c+o.z.imag()*s)/d))<tall/2&&random()<broad*o.panels/(T*d)){first=q;target=o.band;}
   }
   if(target>=0)got[target]+=Z0;
  }
  lock_guard<mutex> guard(lock);const double w=sunlight(M);for(int b=0;b<4;b++)met[band][b]+=w*got[b];all[band]+=w*sent;earth+=down;
 });
 if(row){printf("%g,%g",tall,broad);for(double n:panels)printf(",%.0f",n*tall*broad);for(int b=0;b<4;b++)for(int c=0;c<4;c++)printf(",%.5f",all[b]?met[b][c]/all[b]:0);puts("");return;}
 for(int b=0;b<4;b++)if(all[b]){double sum=0;printf("light of band %c that meets","BACD"[b]);for(int c=0;c<4;c++){sum+=met[b][c];printf(" %c %.2f%%","BACD"[c],100*met[b][c]/all[b]);}printf(", in all %.2f%%\n",100*sum/all[b]);}
 printf("rays that meet Earth: %ld\n",earth);
}
int main(int argc,char**argv){
 if(argc<3){puts("pressure_check layout.txt orbits [bands] [years] | neighbours [bands] [years] [difference in %] | light | row");return 1;}
 ifstream in(argv[1]);size_t n=0;if((in>>ws).peek()=='r'){string word;in>>word>>tall>>broad>>border;ribbon=true;}in>>n>>mass>>deflected>>absorptance>>area;root=sqrt(area);rings.resize(n);
 for(auto&r:rings){
  in>>r.h>>r.panels;r.e=0;for(Z&z:r.shift){double a,b;in>>a>>b;z={a,b};r.e=max(r.e,abs(z));}
  if(!ribbon)r.turns=Turns(panel,R+r.h,r.panels,root,r.e);
  // Rate of change of the shift, from its Fourier series.
  for(int j=0;j<DATES;j++){r.speed[j]=0;for(int k=1-DATES/2;k<DATES/2;k++){Z c=0;for(int i=0;i<DATES;i++)c+=r.shift[i]*polar(1./DATES,-T*k*i/DATES);r.speed[j]+=c*Z(0,k*T/YEAR)*polar(1.,T*k*j/DATES);}}
 }
 if(!in||!n){puts("bad layout");return 1;}
 if(string(argv[argc-1])=="passive")HOLDING=0;
 const string what=argv[2];if(what=="neighbours")neighbours(argc>3?argv[3]:"B",argc>4?atof(argv[4]):3,argc>5?atof(argv[5])/100:.01,argc<=6||string(argv[6])!="free",argc<=6||string(argv[6])=="blind",argc<=6,argc>7?atof(argv[7])/1e3:0);else if(what=="orbits")orbits(argc>3?argv[3]:"ABCD",argc>4?atof(argv[4]):3,ribbon&&!(argc>5&&string(argv[5])=="flat"));else if(ribbon)ribbonLight(what=="row",what=="rise");else light(what=="row");
}
