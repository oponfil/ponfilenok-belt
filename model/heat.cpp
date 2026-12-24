// Ponfilenok Belt | Where the heat of the panels goes
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread heat.cpp -o heat
// Run:   ./heat ../data/bands.bin > ../data/heat.bin
//        ./heat ../data/bands.bin print 331   (one size as text)
//
// Both faces of a panel radiate evenly in all directions (Lambert's law). For each band
// the program follows rays from random points of its panels and records what they meet
// first: a panel of band A, B, C or D, Earth, or open space. By reciprocity the same
// numbers give the light that the panels receive from Earth and from each other.
//
// The squares have the layout of bands.bin, face the Sun and keep one edge along the
// projected orbital tangent. Dates are uniform over the year. Orbits have different
// periods, so every ray meets every other orbit at an independent random phase.
//
// Output, little-endian uint16, scaled by 65535. For each side from 1 to 3035 km, for each
// band selection 1..15 without empty bands (B = 1, A = 2, C = 4, D = 8, where A is the lower belt and B is BELT), for each band in
// it, six numbers averaged over both faces:
//   shares of the rays that reach B, A, C, D and Earth, and the share that reaches Earth
//   multiplied by the cosine of the solar zenith angle there (0 at night).
// Then seven int16 with the same scale: the last share for the face towards the Sun only,
// which turns light into electricity. It depends on the mean anomaly M of the date as
//   c0 + c1 cos M + c2 sin M + c3 cos 2M + c4 sin 2M + c5 cos 3M + c6 sin 3M.
// Times the albedo of Earth it is the reflected light in units of direct sunlight.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr double R=6378.137,TOP=12352.49483676733,T=2*M_PI,D=M_PI/180;
constexpr int LAST=3035,SAMPLES=32768; // samples per band, two rays each and one towards Earth
struct V{double x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,double k){return {a.x*k,a.y*k,a.z*k};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct Ring{double a,s,c;int n,band;};
V place(const Ring&g,double u){const double S=g.a*sin(u);return {S*g.s,g.a*cos(u),S*g.c};}
struct Frame{V t,w;};   // panel edges, both perpendicular to sunlight
Frame edges(const Ring&g,double u,V sun){
 V t{cos(u)*g.s,-sin(u),cos(u)*g.c};t=t-sun*dot(t,sun);t=t*(1/sqrt(dot(t,t)));return {t,cross(sun,t)};
}
V sunAt(double M){
 const double e=23.4393*D,l=M+282.9*D,L=l+.0334*sin(M),dec=asin(sin(e)*sin(L)),az=atan2(cos(e)*sin(L),cos(L))-l;
 return {cos(dec)*cos(az),cos(dec)*sin(az),sin(dec)};
}
// Distance along the ray x + v t to the first square of an orbit, or 1e18.
// The squares are met in the plane of each square. Between two squares the miss distance
// changes by at most L per radian, so squares that cannot be reached are skipped.
double meet(const Ring&g,double u0,int first,double d,V x,V v,double z,V sun){
 const double step=T/g.n,L=g.a*sqrt(1/(z*z)),sx=dot(sun,x);double best=1e18;
 for(int i=first;i<g.n;){
  const double u=u0+i*step;const V q=place(g,u);const double t=(dot(sun,q)-sx)/z;
  const V m=x+v*t-q;const double miss=sqrt(dot(m,m)),free=miss-d*.7072;
  if(free<=0){
   if(t>1e-9&&t<best){const Frame f=edges(g,u,sun);if(fabs(dot(m,f.t))<=d/2&&fabs(dot(m,f.w))<=d/2)best=t;}
   ++i;
  }else i+=max(1,int(min(1e9,free/(L*step))));
 }
 return best;
}
struct Result{double v[16][4][6]={},front[16][4][7]={};bool has[4]={};};
Result trace(int d,const vector<Ring>&rings){
 Result r;vector<int> own[4];double panels[4]={};
 for(size_t i=0;i<rings.size();i++){own[rings[i].band].push_back(i);panels[rings[i].band]+=rings[i].n;r.has[rings[i].band]=true;}
 uint64_t streams[2]={0x9E3779B97F4A7C15ull*(d+1),0xD1B54A32D192ED03ull*(d+1)}; // heat, reflected light
 auto random=[&](int stream=0){uint64_t&state=streams[stream];state+=0x9E3779B97F4A7C15ull;uint64_t z=state;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>11)*0x1p-53;};
 // Evenly spread points in seven dimensions (additive recurrence).
 double phi=1.1;for(int i=0;i<60;i++)phi=pow(1+phi,1./8);
 for(int b=0;b<4;b++)if(r.has[b]){
  double shift[7];for(double&s:shift)s=random();
  for(int k=0;k<SAMPLES;k++){
   double p[7];for(int i=0;i<7;i++){const double y=shift[i]+k*pow(phi,-i-1);p[i]=y-floor(y);}
   const V sun=sunAt(T*p[0]);
   double pick=p[1]*panels[b];size_t j=0;while(j+1<own[b].size()&&pick>=rings[own[b][j]].n)pick-=rings[own[b][j++]].n;
   const int self=own[b][j];const Ring&g=rings[self];const double u=T*p[2];const Frame f=edges(g,u,sun);
   const V x=place(g,u)+f.t*(d*(p[3]-.5))+f.w*(d*(p[4]-.5));
   const double q=sqrt(p[5]);
   for(int face=0;face<2;face++){
    const double z=max(1e-6,sqrt(1-p[5]))*(face?-1:1);const V v=f.t*(q*cos(T*p[6]))+f.w*(q*sin(T*p[6]))+sun*z;
    double near[4]={1e18,1e18,1e18,1e18};
    const double B=dot(x,v),C=dot(x,x)-R*R,earth=B<0&&B*B>C?-B-sqrt(B*B-C):1e18;
    for(size_t i=0;i<rings.size();i++){const bool mine=int(i)==self;near[rings[i].band]=min(near[rings[i].band],meet(rings[i],mine?u:T*random(),mine,d,x,v,z,sun));}
    const double day=earth<1e17?max(0.,dot(x+v*earth,sun)/R):0;
    for(int m=1;m<16;m++)if(m>>b&1){
     double best=earth;int to=earth<1e17?4:5;
     for(int c=0;c<4;c++)if(m>>c&1&&near[c]<best){best=near[c];to=c;}
     if(to<5)r.v[m][b][to]+=.5/SAMPLES;
     if(to==4)r.v[m][b][5]+=.5/SAMPLES*day;
    }
   }
   // Sunlight reflected by Earth onto the front face: one ray, spread evenly over the disk of Earth.
   const double far=sqrt(dot(x,x)),open=1-sqrt(1-R*R/(far*far)),ca=1-p[5]*open,sa=sqrt(max(0.,1-ca*ca));
   const V down=x*(-1/far),e1=f.t-down*dot(f.t,down),side=e1*(1/sqrt(dot(e1,e1)));
   const V v=down*ca+side*(sa*cos(T*p[6]))+cross(down,side)*(sa*sin(T*p[6]));
   const double z=dot(v,sun),B=dot(x,v),earth=-B-sqrt(max(0.,B*B-dot(x,x)+R*R)),day=dot(x+v*earth,sun)/R;
   if(z<=1e-6||day<=0)continue;
   double near[4]={1e18,1e18,1e18,1e18};
   for(size_t i=0;i<rings.size();i++){const bool mine=int(i)==self;near[rings[i].band]=min(near[rings[i].band],meet(rings[i],mine?u:T*random(1),mine,d,x,v,z,sun));}
   const double w=z*day*2*open/SAMPLES,M=T*p[0];
   const double wave[7]={1,2*cos(M),2*sin(M),2*cos(2*M),2*sin(2*M),2*cos(3*M),2*sin(3*M)};
   for(int m=1;m<16;m++)if(m>>b&1){
    bool seen=true;for(int c=0;c<4;c++)seen&=!(m>>c&1)||near[c]>earth;
    if(seen)for(int i=0;i<7;i++)r.front[m][b][i]+=w*wave[i];
   }
  }
 }
 return r;
}
int main(int argc,char**argv){
 if(argc<2)return 1;
 ifstream file(argv[1],ios::binary);vector<char> bytes((istreambuf_iterator<char>(file)),{});
 vector<vector<Ring>> sizes(LAST+1);size_t at=0;
 for(int d=1;d<=LAST;d++){
  int32_t n;memcpy(&n,&bytes.at(at),4);at+=4;
  for(int i=0;i<n;i++,at+=12){double h;int32_t m;memcpy(&h,&bytes.at(at),8);memcpy(&m,&bytes.at(at+8),4);const double s=pow((R+h)/TOP,3.5);sizes[d].push_back({R+h,s,sqrt(1-s*s),m,h<1442?1:h<2434?0:h<3272?2:3});}
  at+=16+192+45*78;
 }
 if(at!=bytes.size())return 1;
 if(argc>3&&string(argv[2])=="print"){
  const Result r=trace(atoi(argv[3]),sizes.at(atoi(argv[3])));
  puts("bands band  to B      A      C      D      Earth  daylight  front: c0 to c6");
  for(int m=1;m<16;m++)for(int b=0;b<4;b++)if(m>>b&1&&r.v[m][b][4]>0){bool ok=true;for(int c=0;c<4;c++)ok&=!(m>>c&1)||r.has[c];if(!ok)continue;
   printf("%5d    %c ",m,"BACD"[b]);for(double v:r.v[m][b])printf(" %.4f",v);for(double v:r.front[m][b])printf(" %.5f",v);puts("");}
  return 0;
 }
 vector<Result> all(LAST+1);atomic<int> next{1};vector<thread> pool;
 for(unsigned i=0;i<max(1u,thread::hardware_concurrency());i++)pool.emplace_back([&]{for(int d;(d=next++)<=LAST;)all[d]=trace(d,sizes[d]);});
 for(auto&t:pool)t.join();
 for(int d=1;d<=LAST;d++)for(int m=1;m<16;m++){
  bool ok=true;for(int c=0;c<4;c++)ok&=!(m>>c&1)||all[d].has[c];
  if(ok)for(int b=0;b<4;b++)if(m>>b&1){
   for(double v:all[d].v[m][b]){const uint16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}
   for(double v:all[d].front[m][b]){const int16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}
  }
 }
}
