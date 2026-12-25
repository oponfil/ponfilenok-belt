// Ponfilenok Belt | The panel: its shape, its turn and the room that it needs. Shared by the programs in this folder.
//
// A panel is a flat parallelogram that faces the Sun. The simulator uses a rhombus with the acute angle ANGLE, which gives BELT the most light. Its size
// is the area S in km2. Lengths with "per root" are for S = 1 and grow with the square root of S.
//
// One side, the base, lies along the orbit as seen from the Sun. The other one leans towards the next panel by "lean", 90 degrees
// minus the acute angle. Seen from the Sun an orbit is an ellipse, and neighbours of one orbit come closest at the ends of its long
// axis. There a panel turns about the line to the Sun by up to "turn", so that the slanted sides of neighbours move apart.
// Elsewhere the turn is turn * cos^2 u, where u is counted along the orbit from the end of the long axis. For every orbit and date
// "turn" is the smallest one with which neighbours never shade each other. In orbits that are seen almost from the edge this is
// impossible. There it is "lean", which leaves the least shade.
//
// In the formulas s2 is the squared sine of the angle between the Sun and the normal of the orbit, and g = cos^2 u. With the
// velocity v and the normal n of the orbit and the direction s to the Sun, all of length 1, s2 = 1 - (n.s)^2 and g = (v.s)^2 / s2.
//
// The rules are conservative, like those of the squares in earlier versions. For an angle of 90 degrees they give the same layouts.
// For a ray from another point of the solar disk the tangent of an orbit in the sky turns by up to TX and its normal by up to TY.
// In simulator.src "panel" and "packing" hold the same rules.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
constexpr double R=6378.137,TOP=12352.49483676733,D=M_PI/180,T=2*M_PI;
constexpr double DELTA=23.72*D,ALPHA=.272*D,GAP=.001; // largest angle of the Sun from its mean direction, radius of its disk, free gap per root
constexpr double BOTTOM=1442,HIGHEST=2429,FLOOR=800;  // lower end of BELT, its first orbit, lowest altitude of any panel edge, km
inline double tilt(double h){return std::asin(std::pow((R+h)/TOP,3.5));}               // inclination less 90 degrees
const double CLOSE=std::cos(tilt(2430)+DELTA),TX=ALPHA/CLOSE,TY=TX+ALPHA;
constexpr double ANGLE=50; // acute angle of the rhombus, degrees
// The areas with a button in the simulator, km2. The last two are found by "layout limits": BELT without any shade, and panel edges
// 800 km above the surface. The areas between them, for the graph, are calculated with fewer samples.
constexpr double LIT=241000,LARGEST=11750000,MAIN[]={1,10,100,1000,10000,LIT,LARGEST};
inline int mainIndex(double area){const auto i=std::find(std::begin(MAIN),std::end(MAIN),area);return i==std::end(MAIN)?-1:int(i-std::begin(MAIN));}
struct Panel{
 double lean,side,base,height,shear,wide,tight; // per root; "wide" is the width across the slanted sides, "tight" the smallest distance of neighbours
 explicit Panel(double angle=ANGLE,double ratio=1){ // ratio: base divided by the slanted side
  lean=(90-angle)*D;side=1/std::sqrt(ratio*std::cos(lean));base=ratio*side;height=side*std::cos(lean);shear=side*std::sin(lean);wide=base*std::cos(lean);tight=1.01*base;
 }
 // Room that two neighbours need across their slanted sides. t is half the angle between them, seen from Earth.
 double room(double t,double g,double s2)const{const double k=t*std::sqrt(1-s2)/(1-s2*g),x=k+TX;return wide*(1+x*x/2)+side*(k+TY*std::sqrt(g))+GAP;}
 // The smallest turn with which neighbours at the distance c stay apart everywhere on the orbit, or -1.
 double least(double c,double t,double s2)const{
  constexpr int SPOTS=40;double turn=0,slack[SPOTS+1];
  for(int i=0;i<=SPOTS;i++){const double g=double(i)/SPOTS,need=room(t,g,s2)/(c*std::sqrt(1-s2*g));if(!(need<=1))return -1;slack[i]=std::acos(need);if(lean-slack[i]>1e-12){if(!i)return -1;turn=std::max(turn,(lean-slack[i])/g);}}
  for(int i=1;i<=SPOTS;i++)if(turn*i/SPOTS>lean+slack[i])return -1;
  return turn;
 }
 double turn(double c,double t,double s2)const{const double v=least(c,t,s2);return v<0?lean:v;}
 // Smallest distance of neighbours without shade up to the angle f between the Sun and the normal. a is the orbit radius per root.
 double spacing(double f,double a)const{
  // The largest angle needs the most room, except with large panels, which also need it when the Sun is on the normal.
  const double s2=std::sin(f)*std::sin(f);const auto fits=[&](double c){const double t=std::asin(c/2/a);return least(c,t,s2)>=0&&least(c,t,0)>=0;};double lo=tight,hi=4;if(fits(lo))return lo;
  for(int i=0;i<30;i++){const double m=(lo+hi)/2;(fits(m)?hi:lo)=m;}return hi;
 }
 // How far panels with the turn f reach outwards and inwards from their orbit, where its radius of curvature in the sky is rho.
 void strip(double f,double rho,double&up,double&down)const{
  const double c=std::cos(f),s=std::sin(f);up=down=0;
  for(int i:{-1,1}){const double X=(i*base+shear)/2,x=std::fabs(X*c-height/2*s),y=std::fabs(height/2*c+X*s),z=y+x*TX+y*TY*TY/2,w=x+y*TY;down=std::max(down,z);up=std::max(up,z+w*w/(rho+z+std::sqrt((rho+z)*(rho+z)+w*w)));}
 }
 // A point of the panel from two numbers between -1/2 and 1/2, in the frame of its sides: x along the base, y across it.
 double pointX(double p,double q)const{return p*base+q*shear;}
 double pointY(double q)const{return q*height;}
 bool covers(double x,double y)const{return std::fabs(y)<=height/2&&std::fabs(x-y*shear/height)<=base/2;}
 double radius()const{return std::hypot(base+shear,height)/2;}
};
// Turns of one orbit for any angle of the Sun, from a table. It is convex, so the straight lines between its values never give too little.
struct Turns{
 std::vector<double> v;
 Turns(){}
 Turns(const Panel&p,double a,int n,double root,double e=0):v(257){const double t=M_PI/n,c=2*a*std::sin(t)/root*(1-e);for(size_t i=0;i<v.size();i++)v[i]=p.turn(c,t,std::min(1-1e-12,double(i)/(v.size()-1)));}
 double operator()(double s2)const{const double x=std::min(std::max(s2,0.),1.)*(v.size()-1);const int i=std::min<int>(x,v.size()-2);return v[i]+(x-i)*(v[i+1]-v[i]);}
};
// One orbit of a stack without light pressure: its outline and the strip that its panels sweep in the sky, for some angles between
// the Sun and the normal of the orbit up to the largest one, and for some directions. root: square root of the area of a panel.
constexpr int SHARES=11,PLACES=31;
struct Ring{double h=0;int n=0;double line[SHARES*PLACES],up[SHARES*PLACES],down[SHARES*PLACES];};
inline Ring ringAt(const Panel&p,double h,double root){
 Ring r;r.h=h;const double a=R+h,q=tilt(h)+DELTA,c=p.spacing(q,a/root),t=std::asin(c*root/2/a);r.n=int(M_PI/t+.001);
 for(int i=0,k=0;i<SHARES;i++){
  const double f=q*i/(SHARES-1),s2=std::sin(f)*std::sin(f),turn=p.turn(c,t,s2);
  for(int j=0;j<PLACES;j++,k++){const double u=T/4*j/(PLACES-1),l=1-s2*std::sin(u)*std::sin(u),g=std::cos(u)*std::cos(u)/l;p.strip(turn*g,a/root*std::pow(1-s2*g,1.5)/std::cos(f),r.up[k],r.down[k]);r.line[k]=a*std::sqrt(l);r.up[k]*=root;r.down[k]*=root;}
 }
 return r;
}
inline double between(const Ring&low,const Ring&high){double m=1e9;for(int i=0;i<SHARES*PLACES;i++)m=std::min(m,high.line[i]-low.line[i]-low.up[i]-high.down[i]);return m;}
// Direction to the Sun k days / 180 after perihelion in the frame of the orbits: the ascending node of all orbits is at -y, and
// an orbit with the tilt q has the normal (cos q, 0, -sin q).
struct Vec{double x,y,z;};
inline Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec operator*(Vec a,double k){return {a.x*k,a.y*k,a.z*k};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit(Vec a){return a*(1/std::sqrt(dot(a,a)));}
inline Vec sunAt(double M){
 const double e=23.4393*D,l=M+282.9*D,L=l+.0334*std::sin(M),dec=std::asin(std::sin(e)*std::sin(L)),az=std::atan2(std::cos(e)*std::sin(L),std::cos(L))-l;
 return {std::cos(dec)*std::cos(az),std::cos(dec)*std::sin(az),std::sin(dec)};
}
inline double sunRadius(double M){return .26656*D/(1-.0167*std::cos(M));}
// The place at the phase u of a circular orbit of the radius a, with s and c, the sine and cosine of the tilt, and the direction of motion.
inline Vec place(double a,double s,double c,double u){const double S=std::sin(u);return {a*s*S,a*std::cos(u),a*c*S};}
inline Vec motion(double s,double c,double u){const double C=std::cos(u);return {s*C,-std::sin(u),c*C};}
// The sides of a panel: "x" runs along its base and "y" across it, both perpendicular to sunlight.
struct Sides{Vec x,y;};
// v: direction of motion, n: normal of the orbit, turns: the turn of the orbit as a function of s2.
template<class F> Sides sidesOf(Vec v,Vec n,Vec sun,const F&turns){
 const double c=dot(n,sun),s2=1-c*c,z=dot(v,sun),f=turns(s2)*std::min(1.,z*z/s2);const Vec x=unit(v-sun*z),y=cross(sun,x);const double C=std::cos(f),S=std::sin(f);return {x*C+y*S,y*C-x*S};
}
// The orbits of layout.bin, see layout.cpp. Belts by their internal number: 0 BELT (B), 1 lower (A), 2 upper (C), 3 outer (D).
inline int bandOf(double h){return h<BOTTOM?1:h<2434?0:h<3272?2:3;}
struct Track{double h,a,s,c;int n,band;Turns turns;const std::vector<float>*dates;Vec normal;
 // The turn on the date M. A single orbit of BELT has its own turns.
 double turn(double M,double s2)const{if(!dates||dates->empty())return turns(s2);const int N=dates->size();double x=M/T-std::floor(M/T);x*=N;const int i=int(x)%N;x-=std::floor(x);return (*dates)[i]*(1-x)+(*dates)[(i+1)%N]*x;}
 Track(double h,int n,double root,double e=0,const std::vector<float>*dates=nullptr):h(h),a(R+h),s(std::sin(tilt(h))),c(std::sqrt(1-s*s)),n(n),band(bandOf(h)),turns(Panel(),R+h,n,root,e),dates(band?nullptr:dates),normal{c,0,-s}{}
};
struct Layout{double area,root;std::vector<float> dates,shadows;std::vector<Track> tracks;};
inline std::vector<Layout> readLayouts(const char*name){
 std::ifstream in(name,std::ios::binary);const auto get=[&](auto&v){in.read((char*)&v,sizeof v);if(!in){std::fprintf(stderr,"bad layout file\n");std::exit(1);}};
 double angle,step;int32_t count;get(angle);get(step);get(count);if(angle!=ANGLE){std::fprintf(stderr,"layout.bin has another angle\n");std::exit(1);}std::vector<Layout> v(count);
 for(auto&l:v){double floor;int32_t n,days;get(l.area);get(floor);get(n);l.root=std::sqrt(l.area);std::vector<std::pair<double,int32_t>> o(n);for(auto&[h,k]:o){get(h);get(k);}get(days);for(int i=0;i<days;i++){float x[3];get(x);l.dates.push_back(x[0]);l.shadows.push_back(x[1]);l.shadows.push_back(x[2]);}for(auto&[h,k]:o)l.tracks.emplace_back(h,k,l.root,0,&l.dates);}
 return v;
}
// The panels of one orbit on one date.
struct Row{const Track*g;Vec sun;double now;
 Row(const Track&g,double M,Vec sun):g(&g),sun(sun){const double z=dot(g.normal,sun);now=g.turn(M,1-z*z);}
 Vec at(double u)const{return place(g->a,g->s,g->c,u);}
 Sides sides(double u)const{return sidesOf(motion(g->s,g->c,u),g->normal,sun,[&](double){return now;});}
};
// Distance along the ray x + v t to the first panel of an orbit, or 1e18. z is the part of v along sunlight, u0 the phase of the panel
// 0. The panels are met in the plane of each panel. Between two panels the miss distance changes by at most L per radian, so
// panels that cannot be reached are skipped.
inline double meet(const Panel&p,const Row&r,double u0,int first,double root,Vec x,Vec v,double z){
 const Track&g=*r.g;const double step=T/g.n,L=g.a/std::fabs(z),sx=dot(r.sun,x),reach=root*p.radius()*1.000001;double best=1e18;
 for(int i=first;i<g.n;){
  const double u=u0+i*step;const Vec q=r.at(u);const double t=(dot(r.sun,q)-sx)/z;const Vec m=x+v*t-q;const double free=std::sqrt(dot(m,m))-reach;
  if(free<=0){if(t>1e-9&&t<best){const Sides e=r.sides(u);if(p.covers(dot(m,e.x)/root,dot(m,e.y)/root))best=t;}++i;}
  else i+=std::max(1,int(std::min(1e9,free/(L*step))));
 }
 return best;
}
struct Random{uint64_t s;double operator()(){s+=0x9E3779B97F4A7C15ull;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>11)*0x1p-53;}};
