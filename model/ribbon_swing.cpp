// Ponfilenok Belt | Swing and twist of a ribbon, and how much the swing of two neighbours differs
// Build: clang++ -std=c++17 -O3 ribbon_swing.cpp -o ribbon_swing
// Run:   ./ribbon_swing length width g/m2 altitude eccentricity damping offset [orbits] [hold]   (km, km, g/m2, km, 1, 1, % of the sides)
// Prints these numbers and then: the largest tilt from the vertical in the plane of the orbit, the same after the damping, the tilt out
//   of the plane and the twist in degrees, the largest damping torques in N m against the twist and against both tilts, how much the ends
//   of two neighbours differ in the plane and across it in m, how much their twist differs in degrees, and the room in m that this
//   swing takes between them at the slowest point of the orbit. Elsewhere the motion itself leaves more.
//
// A stiff flat ribbon, turned by the pull of Earth, on an orbit with J2. Runge-Kutta, 800 steps per orbit. Its long side points to the
// middle of Earth. "damping" is that of a weak torque against the turn relative to the orbit, as a share of the critical damping at the
// speed of the orbit. "hold" is the stiffness against the twist that the beam adds, in units of that of the pull of Earth, with critical
// damping: 10 in pressure_check.cpp, 0 without it. Its torque is limited as there, with 30% of deflected light raised by up to 20 degrees.
// "offset" is the distance between the middle of the light pressure and the centre of mass, in % of both sides, in
// opposite directions for the two neighbours. Sunlight then turns them, from three sides in turn. All values are the largest ones,
// with damping after the first two thirds of the time. The room counts along the motion and also along the light: a twisted ribbon
// has one edge in front of its orbit and one behind it, and light at an angle needs more room to pass between two of them.
// The Sun stays at its largest angle all the time, so this room is an upper estimate. The flights of pressure_check.cpp are exact.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace std;
double hold=0;
constexpr double MU=398600.4418,R=6378.137,J2=1.08262668e-3,D=M_PI/180,P=1361/299792458.;
struct V{double x,y,z;};
V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
V operator*(V a,double k){return{a.x*k,a.y*k,a.z*k};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V unit(V a){return a*(1/sqrt(dot(a,a)));}
struct State{V r,v,a,b,c,w;}; // place, speed, axes along the length, along the motion and normal to the ribbon, turn in these axes per second
struct Ribbon{double I1,I2,I3,damping,long_,wide,force,angle;int from;double wide_;}; // "angle" between the Sun and the normal, on the side "from"; moments of inertia per kg in m2, offsets in m, light pressure per kg
State add(State s,const State&d,double h){s.r=s.r+d.r*h;s.v=s.v+d.v*h;s.a=s.a+d.a*h;s.b=s.b+d.b*h;s.c=s.c+d.c*h;s.w=s.w+d.w*h;return s;}
// The Sun as far from the normal of the orbit as it gets: at the solstices, over the most northern or southern point, or over the node.
V sunOf(const Ribbon&q,V n){const V node=unit(cross({0,0,1},n));return n*cos(q.angle)+(q.from==2?node:cross(n,node)*(q.from?-1:1))*sin(q.angle);}
State rate(const Ribbon&q,const State&s,double*torque=nullptr){
 State d;const double r2=dot(s.r,s.r),r=sqrt(r2),k=-MU/(r2*r),j=1.5*J2*MU*R*R/(r2*r2*r),z=5*s.r.z*s.r.z/r2,om=sqrt(MU/(r2*r));
 d.r=s.v;d.v={k*s.r.x+j*s.r.x*(z-1),k*s.r.y+j*s.r.y*(z-1),k*s.r.z+j*s.r.z*(z-3)};
 const V u=s.r*(1/r),n=unit(cross(s.r,s.v));const double x=dot(u,s.a),y=dot(u,s.b),t=dot(u,s.c),g=3*om*om;
 V T={g*y*t*(q.I3-q.I2),g*t*x*(q.I1-q.I3),g*x*y*(q.I2-q.I1)};
 if(q.damping){const V e=n*om;const V m{-2*q.damping*om*q.I1*(s.w.x-dot(e,s.a)),-2*q.damping*om*q.I2*(s.w.y-dot(e,s.b)),-2*q.damping*om*q.I3*(s.w.z-dot(e,s.c))};T=T+m;if(torque){torque[0]=fabs(m.x);torque[1]=hypot(m.y,m.z);}}
 if(q.force){
  // 7% of the light in the plane is mirrored, 7% + 1 across it pushes.
  const V sun=sunOf(q,n);const double c=dot(s.c,sun);const V F=(sun+s.c*-c)*(-.93*c*q.force)+s.c*(-(1.07*c*c)*q.force);
  const V arm=s.a*q.long_+s.b*q.wide,M=cross(arm,F);T=T+V{dot(M,s.a),dot(M,s.b),dot(M,s.c)};
 }
 if(hold&&q.force){const double k=sqrt(hold),most=.3*sin(20*D)/8*q.wide_*q.force*fabs(dot(s.c,sunOf(q,n))),m=max(-most,min(most,q.I1*(hold*om*om*dot(s.c,cross(n,u))-2*k*om*(s.w.x-dot(n,s.a)*om))));T.x+=m;if(torque)torque[0]=fabs(m);}
 d.w={(T.x+(q.I2-q.I3)*s.w.y*s.w.z)/q.I1,(T.y+(q.I3-q.I1)*s.w.z*s.w.x)/q.I2,(T.z+(q.I1-q.I2)*s.w.x*s.w.y)/q.I3};
 const V W=s.a*s.w.x+s.b*s.w.y+s.c*s.w.z;d.a=cross(W,s.a);d.b=cross(W,s.b);d.c=cross(W,s.c);return d;
}
void step(const Ribbon&q,State&s,double h){
 const State A=rate(q,s),B=rate(q,add(s,A,h/2)),C=rate(q,add(s,B,h/2)),E=rate(q,add(s,C,h));
 s=add(add(add(add(s,A,h/6),B,h/3),C,h/3),E,h/6);s.a=unit(s.a);s.c=unit(cross(s.a,s.b));s.b=cross(s.c,s.a);
}
int main(int n,char**g){
 if(n<8){puts("ribbon_swing length width g/m2 altitude eccentricity damping offset [orbits] [hold]");return 1;}
 const double L=atof(g[1])*1e3,W=atof(g[2])*1e3,rho=atof(g[3])/1000,h=atof(g[4]),e=atof(g[5]),damping=atof(g[6]),offset=atof(g[7])/100;const int orbits=n>8?atoi(g[8]):600;hold=n>9?atof(g[9]):0;
 const double a=R+h,cosi=-pow(a/(R+5974.35783676733),3.5),sini=sqrt(1-cosi*cosi),om=sqrt(MU/(a*a*a));
 double pitch=0,roll=0,twist=0,torque=0,along=0,across=0,late=0,tilting=0,need=0,turned=0;const double H=2*M_PI/om/800;
 for(int from=0;from<3;from++){
  Ribbon q{W*W/12,L*L/12,(W*W+L*L)/12,damping,-offset*L,-offset*W,offset?P/rho:0,min(asin(-cosi)+23.72*D,1.55),from,W},p=q;p.long_=offset*L;p.wide=offset*W;
  State s;const V x={1,0,0},y={0,cosi,sini};s.r=x*(a*(1-e));s.v=y*(a*om*sqrt((1+e)/(1-e)));s.a=x;s.b=y;s.c=cross(x,y);
  s.w={0,0,om*(1+2*e/(3*(L*L-W*W)/(L*L+W*W)-1))};State o=s; // close to the swing that the eccentric orbit forces
  const double slow=om*sqrt(1-e*e)/((1+e)*(1+e)); // neighbours are closest where the orbit turns slowest
  for(int k=0;k<orbits*800;k++){
   step(q,s,H);step(p,o,H);const V u=unit(s.r),m=unit(cross(s.r,s.v)),t=cross(m,u);
   pitch=max(pitch,fabs(atan2(dot(s.a,t),dot(s.a,u))));roll=max(roll,fabs(asin(dot(s.a,m))));
   if(damping&&k<=orbits*2/3*800)continue;
   twist=max({twist,fabs(asin(dot(s.c,t))),fabs(asin(dot(o.c,t)))});double M[2]={};rate(q,s,M);torque=max(torque,M[0]);tilting=max(tilting,M[1]);late=max(late,fabs(atan2(dot(s.a,t),dot(s.a,u))));
   const V d=(o.a+s.a*-1)*(L/2);along=max(along,fabs(dot(d,t)));across=max(across,fabs(dot(d,m)));turned=max(turned,fabs(asin(dot(o.c,t))-asin(dot(s.c,t))));
   // The room between the edges that face each other, at both ends, along the motion and along the light. Each of the two can be ahead.
   const V sun=sunOf(q,m);const double slope=dot(sun,t)/dot(sun,m);
   for(const State*f:{&s,&o}){const State&b=f==&s?o:s;for(int end:{-1,1}){const V c=(f->a+b.a*-1)*(end*L/2)+(f->b+b.b)*(-W/2);const double plain=-dot(c,t)+W*(dot(s.v,t)/dot(s.r,u)/slow-1);need=max({need,W-plain,W-plain-dot(c,m)*slope});}}
  }
 }
 printf("%g,%g,%g,%g,%g,%g,%g,%.3f,%.3f,%.4f,%.3f,%.3g,%.3g,%.2f,%.2f,%.3f,%.2f\n",L/1000,W/1000,rho*1000,h,e,damping,offset*100,pitch/D,late/D,roll/D,twist/D,torque*rho*L*W,tilting*rho*L*W,along,across,turned/D,need);
}
