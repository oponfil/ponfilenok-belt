// Ponfilenok Belt | Where the heat of the panels goes
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread heat.cpp -o heat
// Run:   ./heat ../data/layout.bin > ../data/heat.bin
//        ./heat ../data/layout.bin print 100   (one area in km2 as text)
//
// Both faces of a panel radiate evenly in all directions (Lambert's law). For each belt
// the program follows rays from random points of its panels and records what they meet
// first: a panel of belt A, B, C or D, Earth, or open space. By reciprocity the same
// numbers give the light that the panels receive from Earth and from each other.
//
// The panels have the layout of layout.bin and the shape and the turns of panel.hpp. Dates are uniform over the year. Orbits
// have different periods, so every ray meets every other orbit at an independent random phase.
//
// Output, little-endian uint16, scaled by 65535. For each area of layout.bin, for each
// selection of belts 1..15 without empty ones (B = 1, A = 2, C = 4, D = 8, where A is the lower belt and B is BELT), for each belt in
// it, six numbers averaged over both faces:
//   shares of the rays that reach B, A, C, D and Earth, and the share that reaches Earth
//   multiplied by the cosine of the solar zenith angle there (0 at night).
// Then seven int16 with the same scale: the last share for the face towards the Sun only,
// which turns light into electricity. It depends on the mean anomaly M of the date as
//   c0 + c1 cos M + c2 sin M + c3 cos 2M + c4 sin 2M + c5 cos 3M + c6 sin 3M.
// Times the albedo of Earth it is the reflected light in units of direct sunlight.
#include <atomic>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include "panel.hpp"
using namespace std;
constexpr int JOBS=64,MOST=JOBS*2048,FEWER=MOST/8; // samples per belt for the main areas and for the others, two rays each and one towards Earth
const Panel panel;
struct Result{double v[16][4][6]={},front[16][4][7]={};bool has[4]={};};
Result trace(const Layout&l){
 const int kind=mainIndex(l.area),SAMPLES=kind<0?FEWER:MOST;const uint64_t seed=kind<0?llround(100*l.area):kind; // the same points in every run
 const auto&rings=l.tracks;const double d=l.root;const int N=rings.size();
 Result r;vector<int> own[4];double panels[4]={};
 for(int i=0;i<N;i++){own[rings[i].band].push_back(i);panels[rings[i].band]+=rings[i].n;r.has[rings[i].band]=true;}
 // Evenly spread points in seven dimensions (additive recurrence).
 double phi=1.1,shift[4][7];for(int i=0;i<60;i++)phi=pow(1+phi,1./8);
 Random first{0x9E3779B97F4A7C15ull*(seed+1)};for(auto&b:shift)for(double&s:b)s=first();
 atomic<int> next{0};mutex lock;vector<thread> pool;
 for(int w=max(1,int(thread::hardware_concurrency())-2);w--;)pool.emplace_back([&]{
  Result part;
  for(int job;(job=next++)<4*JOBS;){
   const int b=job%4;if(!r.has[b])continue;Random random{0xD1B54A32D192ED03ull*(job+1)+seed};
   for(int k=job/4;k<SAMPLES;k+=JOBS){
    double p[7];for(int i=0;i<7;i++){const double y=shift[b][i]+k*pow(phi,-i-1);p[i]=y-floor(y);}
    const double M=T*p[0];const Vec sun=sunAt(M);vector<Row> rows;rows.reserve(N);for(auto&g:rings)rows.emplace_back(g,M,sun);
    double pick=p[1]*panels[b];size_t j=0;while(j+1<own[b].size()&&pick>=rings[own[b][j]].n)pick-=rings[own[b][j++]].n;
    const int self=own[b][j];const Row&g=rows[self];const double u=T*p[2];const Sides f=g.sides(u);
    const Vec x=g.at(u)+f.x*(d*panel.pointX(p[3]-.5,p[4]-.5))+f.y*(d*panel.pointY(p[4]-.5));
    const auto look=[&](Vec v,double z,double*near){for(int c=0;c<4;c++)near[c]=1e18;for(int i=0;i<N;i++){const bool mine=i==self;const double t=meet(panel,rows[i],mine?u:T*random(),mine,d,x,v,z);near[rings[i].band]=min(near[rings[i].band],t);}};
    const double q=sqrt(p[5]);double near[4];
    for(int face=0;face<2;face++){
     const double z=max(1e-6,sqrt(1-p[5]))*(face?-1:1);const Vec v=f.x*(q*cos(T*p[6]))+f.y*(q*sin(T*p[6]))+sun*z;look(v,z,near);
     const double B=dot(x,v),C=dot(x,x)-R*R,earth=B<0&&B*B>C?-B-sqrt(B*B-C):1e18,day=earth<1e17?max(0.,dot(x+v*earth,sun)/R):0;
     for(int m=1;m<16;m++)if(m>>b&1){
      double best=earth;int to=earth<1e17?4:5;
      for(int c=0;c<4;c++)if(m>>c&1&&near[c]<best){best=near[c];to=c;}
      if(to<5)part.v[m][b][to]+=.5/SAMPLES;
      if(to==4)part.v[m][b][5]+=.5/SAMPLES*day;
     }
    }
    // Sunlight reflected by Earth onto the front face: one ray, spread evenly over the disk of Earth.
    const double far=sqrt(dot(x,x)),open=1-sqrt(1-R*R/(far*far)),ca=1-p[5]*open,sa=sqrt(max(0.,1-ca*ca));
    const Vec down=x*(-1/far),side=unit(f.x-down*dot(f.x,down)),v=down*ca+side*(sa*cos(T*p[6]))+cross(down,side)*(sa*sin(T*p[6]));
    const double z=dot(v,sun),B=dot(x,v),earth=-B-sqrt(max(0.,B*B-dot(x,x)+R*R)),day=dot(x+v*earth,sun)/R;
    if(z<=1e-6||day<=0)continue;
    look(v,z,near);const double w=z*day*2*open/SAMPLES,wave[7]={1,2*cos(M),2*sin(M),2*cos(2*M),2*sin(2*M),2*cos(3*M),2*sin(3*M)};
    for(int m=1;m<16;m++)if(m>>b&1){bool seen=true;for(int c=0;c<4;c++)seen&=!(m>>c&1)||near[c]>earth;if(seen)for(int i=0;i<7;i++)part.front[m][b][i]+=w*wave[i];}
   }
  }
  lock_guard<mutex> guard(lock);for(size_t i=0;i<sizeof(r.v)/8;i++)((double*)r.v)[i]+=((double*)part.v)[i];for(size_t i=0;i<sizeof(r.front)/8;i++)((double*)r.front)[i]+=((double*)part.front)[i];
 });
 for(auto&t:pool)t.join();return r;
}
int main(int argc,char**argv){
 if(argc<2)return 1;
 const auto layouts=readLayouts(argv[1]);const bool print=argc>3&&string(argv[2])=="print";
 if(print)puts("belts belt  to B      A      C      D      Earth  daylight  front: c0 to c6");
 for(size_t k=0;k<layouts.size();k++){
  if(print&&layouts[k].area!=atof(argv[3]))continue;
  const Result r=trace(layouts[k]);
  for(int m=1;m<16;m++){
   bool ok=true;for(int c=0;c<4;c++)ok&=!(m>>c&1)||r.has[c];if(!ok)continue;
   for(int b=0;b<4;b++)if(m>>b&1){
    if(print){printf("%5d    %c ",m,"BACD"[b]);for(double v:r.v[m][b])printf(" %.4f",v);for(double v:r.front[m][b])printf(" %.5f",v);puts("");continue;}
    for(double v:r.v[m][b]){const uint16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}
    for(double v:r.front[m][b]){const int16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}
   }
  }
 }
}
