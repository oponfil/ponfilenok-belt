// Exact geometry of the single outer BELT orbit: squares per orbit and Earth shadows.
// Build: clang++ -std=c++17 -O3 -pthread large.cpp -o large
// Run:   ./large > ../data/large.bin
//        ./large check     (count limits, reach towards Earth, convergence)
//
// Used for every size at which BELT has one orbit, from 142 km up to the largest
// side whose edges stay 800 km above the surface, the lower limit of the belts.
// Count: the largest number of evenly spaced squares that never shade each other.
// For 360 dates and 720 orbit phases the projected squares are separated along one
// of their sides, also for rays from the edge of the solar disk, with a margin of
// 0.1% of the side. No bound or packing rule is involved.
// Earth: areas are averaged over the whole orbit for each of 180 dates. Squares are
// evenly spaced, so this is the count times the average for one square.
// File, for each side: int32 count, then 180 pairs of float32 (panel area in Earth's
// shadow, area of Earth's incident beam intercepted by panels), both in square km.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <atomic>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr double R=6378.137, A=R+2429, top=12352.49483676733,T=2*M_PI, D=M_PI/180,GAP=.001,FLOOR=800;
constexpr int FIRST=142,DATES=180;
const double s=pow(A/top,3.5),c=sqrt(1-s*s),eps=23.4393*D;
template<class F> void parallel(int n,F f){
 atomic<int> next{0};vector<thread> pool;
 for(int i=max(1,int(thread::hardware_concurrency())-2);i--;)pool.emplace_back([&]{for(int k;(k=next++)<n;)f(k);});
 for(auto &t:pool)t.join();
}
struct P{
 double x,y;
 P operator+(P q)const{return{x+q.x,y+q.y};}
 P operator-(P q)const{return{x-q.x,y-q.y};}
 P operator*(double d)const{return{x*d,y*d};}
 double dot(P q)const{return x*q.x+y*q.y;}
 double cross(P q)const{return x*q.y-y*q.x;}
};
double edge(P p,P q){
 // Split at limb crossings. Inside segments contribute triangle areas,
 // outside segments contribute signed sectors of the Earth disk.
 P v=q-p;double a=v.dot(v),b=v.dot(p),h=b*b-a*(p.dot(p)-R*R);
 double pts[4]={0},sum=0;int n=1;
 if(h>0){
  double u=sqrt(h);
  for(double t:{(-b-u)/a,(-b+u)/a})if(t>0&&t<1)pts[n++]=t;
 }
 pts[n++]=1;
 for(int i=1;i<n;i++){
  P l=p+v*pts[i-1],r=p+v*pts[i],m=(l+r)*.5;
  sum+=m.dot(m)<R*R?l.cross(r):R*R*atan2(l.cross(r),l.dot(r));
 }
 return .5*sum;
}
// Sun-facing view of the orbit on one date: z points to the Sun.
struct View{
 double alpha,uz,vz;P u,v;
 View(double M){
  double l=M+282.9*D,L=l+.0334*sin(M),dec=asin(sin(eps)*sin(L)),az=atan2(cos(eps)*sin(L),cos(L))-l;
  double ca=cos(az),sa=sin(az),cd=cos(dec),sd=sin(dec);
  alpha=.26656*D/(1-.0167*cos(M));
  u={-sa*s,-sd*ca*s+cd*c};v={ca,-sd*sa};uz=cd*ca*s+sd*c;vz=cd*sa;
 }
};
struct Square{P m,t;double z;}; // centre, unit vector along the projected tangent, depth
Square square(const View&w,double p){
 double S=sin(p),C=cos(p);P t=w.u*C-w.v*S;
 return {(w.u*S+w.v*C)*A,t*(1/sqrt(t.dot(t))),A*(w.uz*S+w.vz*C)};
}
// Largest side of n evenly spaced squares that never shade each other.
double limit(int n){
 double best=1e9;
 for(int k=0;k<360;k++){
  View w(T*k/360);
  for(int q=0;q<720;q++){
   double p=T*q/720;Square a=square(w,p);
   for(int j=1;j<=(n<=24?n/2:3);j++){
    Square b=square(w,p+T*j/n);P d=b.m-a.m;
    double apart=max({fabs(d.dot(a.t)),fabs(d.cross(a.t)),fabs(d.dot(b.t)),fabs(d.cross(b.t))});
    double extent=.5*(1+fabs(a.t.dot(b.t))+fabs(a.t.cross(b.t)));
    best=min(best,(apart-tan(w.alpha)*fabs(b.z-a.z))/extent);
   }
  }
 }
 return best;
}
// Lowest altitude of any panel point, and the smallest distance of any panel point
// from Earth's silhouette for rays from the whole solar disk.
struct Reach{double low,limb;};
Reach reach(double side){
 Reach out={1e9,1e9};
 for(int k=0;k<360;k++){
  View w(T*k/360);
  for(int q=0;q<720;q++){
   Square a=square(w,T*q/720);
   double x=max(0.,fabs(a.m.dot(a.t))-side/2),y=max(0.,fabs(a.m.cross(a.t))-side/2),r=hypot(x,y);
   out.low=min(out.low,hypot(r,a.z)-R);out.limb=min(out.limb,r*cos(w.alpha)-fabs(a.z)*sin(w.alpha)-R);
  }
 }
 return out;
}
// Mean area of one square in Earth's shadow [0] and in front of Earth [1].
void shadows(double side,double M,int phases,int rays,double*areas){
 View w(M);const double half=.5*side;areas[0]=areas[1]=0;
 struct Ray{P t;double ca,sa;};vector<Ray> sample;
 for(int j=0;j<rays;j++){
  double azimuth=j*2.399963229728653,beta=w.alpha*sqrt((j+.5)/rays);
  sample.push_back({{cos(azimuth),sin(azimuth)},cos(beta),sin(beta)});
 }
 for(int i=0;i<phases;i++){
  Square a=square(w,T*(i+.5)/phases);
  if(sqrt(a.m.dot(a.m))>R+side/sqrt(2.)+A*w.alpha)continue;
  P dx=a.t*half,dy={-dx.y,dx.x};
  for(auto r:sample){
   // Project onto the plane perpendicular to this individual solar ray.
   auto proj=[&](P q,double depth)->P{return {q.dot(r.t)*r.ca-depth*r.sa,r.t.cross(q)};};
   P m=proj(a.m,a.z),x=proj(dx,0),y=proj(dy,0);
   P b=m-x-y,d=m+x-y,e=m-x+y,f=m+x+y;
   areas[a.z>0]+=clamp((edge(b,d)+edge(d,f)+edge(f,e)+edge(e,b))/r.ca,0.,side*side)/(double(phases)*rays);
  }
 }
}
int main(int argc,char**argv){
 vector<double> most(301);parallel(297,[&](int i){most[i+4]=limit(i+4)/(1+GAP);});
 auto count=[&](int side){int n=300;while(most[n]<side)if(--n<4)abort();return n;};
 int last=FIRST,lit=FIRST;
 while(reach(lit+1).limb>=GAP*(lit+1))lit++;
 for(int lo=lit,hi=5000;hi-lo>1;){int m=(lo+hi)/2;(reach(m).low>=FLOOR?lo:hi)=m;last=lo;}
 if(argc>1){
  printf("fully sunlit up to %d km, edges above %g km up to %d km\n",lit,FLOOR,last);
  for(int n=4;n<=40;n++)printf("%d squares: up to %.1f km\n",n,most[n]);
  for(int side:{lit+1,500,1000,2000,3000,last})for(double M:{1.2,2.9}){
   double a[2],b[2];shadows(side,M,360,32,a);shadows(side,M,1440,256,b);int n=count(side);
   printf("side %d n %d M %.1f shadow share %.6f %.6f  Earth share %.6f %.6f\n",side,n,M,a[0]/side/side,b[0]/side/side,n*a[1]/(M_PI*R*R),n*b[1]/(M_PI*R*R));
  }
  return 0;
 }
 vector<string> blocks(last-FIRST+1);
 parallel(blocks.size(),[&](int i){
  int side=FIRST+i;int32_t n=count(side);string&b=blocks[i];b.append((char*)&n,4);
  for(int k=0;k<DATES;k++){
   double a[2]={};if(side>lit)shadows(side,T*k/DATES,360,32,a);
   for(double x:a){float v=n*x<1e-5?0:n*x;b.append((char*)&v,4);}
  }
 });
 for(auto &b:blocks)fwrite(b.data(),1,b.size(),stdout);
}
