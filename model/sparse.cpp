// Ponfilenok Belt | Heat of bands with fewer orbits
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread sparse.cpp -o sparse
// Run:   ./sparse ../data/bands.bin > ../data/sparse.bin
//        ./sparse ../data/bands.bin print    (as text)
//
// Under light pressure a band holds fewer orbits than in bands.bin. Its panels then hide Earth and
// each other less. The program follows heat rays as heat.cpp does, for each band alone with 1 x 1 km squares.
// Every other orbit of the band is there with the probability q. The panel's own orbit always is.
//
// Output, little-endian float32: for each band A, B, C, D, for q = 0, 0.5 and 1, four numbers as in heat.cpp:
// shares that reach the band itself and Earth, the last one weighted by the solar zenith angle, and that for
// the face towards the Sun.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr double R=6378.137,TOP=12352.49483676733,T=2*M_PI,D=M_PI/180;
constexpr int DATES=24,RAYS=48000; // rays per band and face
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
struct Random{uint64_t s;double operator()(){s+=0x9E3779B97F4A7C15ull;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>11)*0x1p-53;}};
int main(int argc,char**argv){
 if(argc<2)return 1;
 ifstream file(argv[1],ios::binary);vector<char> bytes((istreambuf_iterator<char>(file)),{});
 vector<Ring> bands[4];double panels[4]={};int32_t n;memcpy(&n,&bytes.at(0),4);
 for(int i=0;i<n;i++){double h;int32_t m;memcpy(&h,&bytes.at(4+12*i),8);memcpy(&m,&bytes.at(12+12*i),4);const double s=pow((R+h)/TOP,3.5);const int b=h<1442?1:h<2430?0:h<3272?2:3;bands[b].push_back({R+h,s,sqrt(1-s*s),m,b});panels[b]+=m;}
 static double heat[4][3][4]={};atomic<int> next{0};vector<thread> pool;const double keep[3]={0,.5,1};mutex lock;
 for(unsigned w=0;w<max(1u,thread::hardware_concurrency());w++)pool.emplace_back([&]{
  double sum[4][3][4]={};
  for(int job;(job=next++)<4*DATES;){
   const int band=job/DATES,day=job%DATES;const auto&rings=bands[band];const int N=rings.size();Random random{0x9E3779B97F4A7C15ull*(job+1)};
   for(int k=0;k<RAYS/DATES;k++){
    double pick=panels[band]*random();int self=0;while(self<N-1&&pick>=rings[self].n)pick-=rings[self++].n;
    const V light=sunAt(T*(day+random())/DATES);const Ring&g=rings[self];const double u=T*random();const Frame f=edges(g,u,light);const V x=place(g,u)+f.t*(random()-.5)+f.w*(random()-.5);
    const double a=random(),q=sqrt(a),b=T*random();
    for(int face=0;face<2;face++){
     const double z=max(1e-6,sqrt(1-a))*(face?-1:1);const V v=f.t*(q*cos(b))+f.w*(q*sin(b))+light*z;
     const double B=dot(x,v),C=dot(x,x)-R*R,earth=B<0&&B*B>C?-B-sqrt(B*B-C):1e18,lit=earth<1e17?max(0.,dot(x+v*earth,light)/R):0;
     int others=0;bool own=false;for(int j=0;j<N;j++){const bool mine=j==self;if(meet(rings[j],mine?u:T*random(),mine,1,x,v,z,light)<earth){if(mine)own=true;else others++;}}
     for(int i=0;i<3;i++){const double open=own?0:pow(1-keep[i],others),each=.5/(RAYS/DATES*DATES);auto&to=sum[band][i];to[0]+=each*(1-open);if(earth<1e17){to[1]+=each*open;to[2]+=each*open*lit;if(!face)to[3]+=2*each*open*lit;}}
    }
   }
  }
  lock_guard<mutex> guard(lock);for(int i=0;i<48;i++)heat[0][0][i]+=sum[0][0][i];
 });
 for(auto&t:pool)t.join();
 if(argc>2&&string(argv[2])=="print"){for(int b=0;b<4;b++)for(int i=0;i<3;i++){printf("%c, q %.1f:","ABCD"[b],keep[i]);for(double v:heat[b][i])printf(" %.4f",v);puts("");}return 0;}
 for(auto&b:heat)for(auto&q:b)for(double v:q){const float w=v;fwrite(&w,4,1,stdout);}
}
