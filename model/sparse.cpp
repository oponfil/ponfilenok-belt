// Ponfilenok Belt | Heat of belts with fewer orbits
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread sparse.cpp -o sparse
// Run:   ./sparse ../data/layout.bin > ../data/sparse.bin
//        ./sparse ../data/layout.bin print    (as text)
//
// Under light pressure a belt holds fewer orbits than in layout.bin. Its panels then hide Earth and
// each other less. The program follows heat rays as heat.cpp does, for each belt alone with panels of 1 km2.
// Every other orbit of the belt is there with the probability q. The panel's own orbit always is.
//
// Output, little-endian float32: for each belt B, A, C, D, for q = 0, 0.5 and 1, four numbers as in heat.cpp:
// shares that reach the belt itself and Earth, the last one weighted by the solar zenith angle, and that for
// the face towards the Sun.
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include "panel.hpp"
using namespace std;
constexpr int DATES=24,PARTS=8,RAYS=192000; // rays per belt and face
const Panel panel;
int main(int argc,char**argv){
 if(argc<2)return 1;
 const auto layouts=readLayouts(argv[1]);const double root=layouts[0].root;vector<const Track*> belts[4];double panels[4]={};
 for(auto&g:layouts[0].tracks){belts[g.band].push_back(&g);panels[g.band]+=g.n;}
 static double heat[4][3][4]={};atomic<int> next{0};vector<thread> pool;const double keep[3]={0,.5,1};mutex lock;
 for(int w=max(1,int(thread::hardware_concurrency())-2);w--;)pool.emplace_back([&]{
  double sum[4][3][4]={};
  for(int job;(job=next++)<4*DATES*PARTS;){
   const int band=job%4,day=job/4%DATES;const auto&rings=belts[band];const int N=rings.size();Random random{0x9E3779B97F4A7C15ull*(job+1)};
   for(int k=0;k<RAYS/DATES/PARTS;k++){
    double pick=panels[band]*random();int self=0;while(self<N-1&&pick>=rings[self]->n)pick-=rings[self++]->n;
    const double M=T*(day+random())/DATES;const Vec light=sunAt(M);const Row g(*rings[self],M,light);const double u=T*random();const Sides f=g.sides(u);
    const double p1=random()-.5,p2=random()-.5;const Vec x=g.at(u)+f.x*(root*panel.pointX(p1,p2))+f.y*(root*panel.pointY(p2));
    const double a=random(),q=sqrt(a),b=T*random();
    for(int face=0;face<2;face++){
     const double z=max(1e-6,sqrt(1-a))*(face?-1:1);const Vec v=f.x*(q*cos(b))+f.y*(q*sin(b))+light*z;
     const double B=dot(x,v),C=dot(x,x)-R*R,earth=B<0&&B*B>C?-B-sqrt(B*B-C):1e18,lit=earth<1e17?max(0.,dot(x+v*earth,light)/R):0;
     int others=0;bool own=false;for(int j=0;j<N;j++){const bool mine=j==self;if(meet(panel,Row(*rings[j],M,light),mine?u:T*random(),mine,root,x,v,z)<earth){if(mine)own=true;else others++;}}
     for(int i=0;i<3;i++){const double open=own?0:pow(1-keep[i],others),each=.5/(RAYS/DATES/PARTS*DATES*PARTS);auto&to=sum[band][i];to[0]+=each*(1-open);if(earth<1e17){to[1]+=each*open;to[2]+=each*open*lit;if(!face)to[3]+=2*each*open*lit;}}
    }
   }
  }
  lock_guard<mutex> guard(lock);for(int i=0;i<48;i++)heat[0][0][i]+=sum[0][0][i];
 });
 for(auto&t:pool)t.join();
 if(argc>2&&string(argv[2])=="print"){for(int b=0;b<4;b++)for(int i=0;i<3;i++){printf("%c, q %.1f:","BACD"[b],keep[i]);for(double v:heat[b][i])printf(" %.4f",v);puts("");}return 0;}
 for(auto&b:heat)for(auto&q:b)for(double v:q){const float w=v;fwrite(&w,4,1,stdout);}
}
