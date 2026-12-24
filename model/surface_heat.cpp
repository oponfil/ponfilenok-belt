// Ponfilenok Belt | Heat and reflected light of the continuous surfaces
// Build: clang++ -std=c++17 -O3 -ffast-math surface_heat.cpp -o surface_heat
// Run:   ./surface_heat > ../data/surface_heat.bin
//        ./surface_heat print ../data/surface.bin   (as text, with a check of the sunlight)
//
// A Sun-synchronous orbit of radius a is tilted by t from the poles: a = TOP sin(t)^(2/7).
// All these circles form one surface, and each band is a part of it. In Cartesian
// coordinates (r/TOP)^7 (x^2 + z^2) = x^2 with xz > 0, so a ray meets the surface where the
// difference of the two sides changes sign.
//
// The sheet is thin and opaque. Every point of it receives sunlight on the side turned to
// the Sun and radiates equally from both sides, evenly in all directions (Lambert's law).
//
// Output, little-endian float32: areas of B, A, C and D in km2 (one side), then for each band
// selection 1..15 (B = 1, A = 2, C = 4, D = 8, where A is the lower belt and B is BELT), for each band in it, 14 numbers:
//   0-4   shares of the heat that reach B, A, C, D and Earth. Every point emits in
//         proportion to the sunlight that it receives over the year
//   5     share of Earth in the view from both sides, averaged over the area
//   6     the same, multiplied by the cosine of the solar zenith angle on Earth
//   7-13  the last number for the side turned to the Sun, as c0 to c6 in heat.cpp
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using namespace std;
constexpr double R=6378.137,TOP=12352.49483676733,T=2*M_PI,D=M_PI/180,STEP=50;
constexpr int SAMPLES=1<<20; // per band
struct V{double x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,double k){return {a.x*k,a.y*k,a.z*k};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V sunAt(double M){
 const double e=23.4393*D,l=M+282.9*D,L=l+.0334*sin(M),dec=asin(sin(e)*sin(L)),az=atan2(cos(e)*sin(L),cos(L))-l;
 return {cos(dec)*cos(az),cos(dec)*sin(az),sin(dec)};
}
double fluxAt(double M){double E=M;for(int i=0;i<9;i++)E=M+.0167*sin(E);return pow(1-.0167*cos(E),-2);}
const double edge[5]={800,1442,2434,3272,TOP-R};
double tilt(double h){return asin(min(1.,pow((R+h)/TOP,3.5)));}
double side(V p){const double q=dot(p,p)/(TOP*TOP);return q*q*q*sqrt(q)*(p.x*p.x+p.z*p.z)-p.x*p.x;}
// Distances along the ray x + v s to Earth and to the nearest sheet of each band.
struct Hit{double near[4],earth;};
Hit look(V x,V v){
 Hit h{{1e18,1e18,1e18,1e18},1e18};
 const double B=dot(x,v),C=dot(x,x)-R*R;if(B<0&&B*B>C)h.earth=-B-sqrt(B*B-C);
 const double end=min(h.earth,-B+sqrt(max(0.,B*B-dot(x,x)+TOP*TOP)));
 double s=.5,g=side(x+v*s);
 while(s<end){
  const double n=min(end,s+STEP),q=side(x+v*n);
  if((g<0)!=(q<0)){
   double a=s,b=n;for(int i=0;i<20;i++){const double c=(a+b)/2;((side(x+v*c)<0)==(g<0)?a:b)=c;}
   const V p=x+v*a;const double r=sqrt(dot(p,p))-R;
   if(p.x*p.z>0&&r>=edge[0]){const int c=r<1442?1:r<2434?0:r<3272?2:3;if(a<h.near[c])h.near[c]=a;}
  }
  s=n;g=q;if(n==end)break;
 }
 return h;
}
double area[4],out[16][4][14],total[16][4],light[16][4];
int main(int argc,char**argv){
 double phi=1.1;for(int i=0;i<60;i++)phi=pow(1+phi,1./7);
 for(int b=0;b<4;b++){
  const int part=b==0?1:b==1?0:b;const double t0=tilt(edge[part]),t1=tilt(edge[part+1]);
  for(int k=0;k<SAMPLES;k++){
   double p[6];for(int i=0;i<6;i++){const double y=.5+k*pow(phi,-i-1);p[i]=y-floor(y);}
   const double M=T*p[0],t=t0+(t1-t0)*p[1],u=T*p[2],a=TOP*pow(sin(t),2./7),da=a*2/7*cos(t)/sin(t);
   const V sun=sunAt(M),e{sin(u)*sin(t),cos(u),sin(u)*cos(t)},x=e*a;
   const V dt=e*da+V{cos(t),0,-sin(t)}*(a*sin(u)),du=V{cos(u)*sin(t),-sin(u),cos(u)*cos(t)}*a;
   V n=cross(dt,du);const double size=sqrt(dot(n,n)),J=size*(t1-t0)*T/SAMPLES;n=n*(1/size);
   if(dot(n,sun)<0)n=n*-1;
   area[b]+=J;
   const double facing=dot(n,sun);const Hit toSun=look(x,sun);double got[16]={};
   for(int m=1;m<16;m++)if(m>>b&1){
    bool free=toSun.earth>1e17;for(int c=0;c<4;c++)free&=!(m>>c&1)||toSun.near[c]>1e17;
    if(free){got[m]=J*facing*fluxAt(M);total[m][b]+=got[m];light[m][b]+=J*facing;}
   }
   const V e1=du*(1/a),e2=cross(n,e1);const double q=sqrt(p[3]);
   for(int face=0;face<2;face++){
    const V v=e1*(q*cos(T*p[4]))+e2*(q*sin(T*p[4]))+n*(max(1e-6,sqrt(1-p[3]))*(face?-1:1));
    const Hit h=look(x,v);const double day=h.earth<1e17?max(0.,dot(x+v*h.earth,sun)/R):0;
    for(int m=1;m<16;m++)if(m>>b&1){
     double best=h.earth;int to=best<1e17?4:5;
     for(int c=0;c<4;c++)if(m>>c&1&&h.near[c]<best){best=h.near[c];to=c;}
     if(to<5)out[m][b][to]+=.5*got[m];
     if(to==4){out[m][b][5]+=.5*J;out[m][b][6]+=.5*J*day;}
    }
   }
   // Sunlight reflected by Earth onto the side turned to the Sun: one ray, spread evenly over the disk of Earth.
   const double open=1-sqrt(1-R*R/(a*a)),ca=1-p[3]*open,sa=sqrt(max(0.,1-ca*ca));
   const V down=e*-1,o=e1-down*dot(e1,down),w1=o*(1/sqrt(dot(o,o)));
   const V v=down*ca+w1*(sa*cos(T*p[5]))+cross(down,w1)*(sa*sin(T*p[5]));
   const double z=dot(v,n);if(z<=1e-6)continue;
   const Hit h=look(x,v);const double day=h.earth<1e17?dot(x+v*h.earth,sun)/R:0;if(day<=0)continue;
   const double w=J*z*day*2*open,wave[7]={1,2*cos(M),2*sin(M),2*cos(2*M),2*sin(2*M),2*cos(3*M),2*sin(3*M)};
   for(int m=1;m<16;m++)if(m>>b&1){
    bool seen=true;for(int c=0;c<4;c++)seen&=!(m>>c&1)||h.near[c]>h.earth;
    if(seen)for(int i=0;i<7;i++)out[m][b][7+i]+=w*wave[i];
   }
  }
  for(int m=1;m<16;m++)if(m>>b&1)for(int i=0;i<14;i++)out[m][b][i]/=i<5?total[m][b]:area[b];
 }
 if(argc>2&&!strcmp(argv[1],"print")){
  static float film[180][16][29];FILE*f=fopen(argv[2],"rb");if(!f||fread(film,sizeof film,1,f)!=1)return 1;fclose(f);
  printf("area, million km2: %.1f %.1f %.1f %.1f\n",area[0]/1e6,area[1]/1e6,area[2]/1e6,area[3]/1e6);
  puts("bands band  sunlight, PW: here, surface.bin | heat to B A C D Earth | Earth, daylight | front c0 to c6");
  for(int m=1;m<16;m++)for(int b=0;b<4;b++)if(m>>b&1){
   double table=0;for(auto&day:film)table+=day[m][b]/180;
   printf("%5d    %c  %.3f %.3f |",m,"BACD"[b],light[m][b]*1.361e-6,table);for(int i=0;i<14;i++)printf(i==5||i==7?" | %.5f":" %.5f",out[m][b][i]);puts("");
  }
  return 0;
 }
 auto put=[](double v){const float w=v;fwrite(&w,4,1,stdout);};
 for(double v:area)put(v);
 for(int m=1;m<16;m++)for(int b=0;b<4;b++)if(m>>b&1)for(double v:out[m][b])put(v);
}
