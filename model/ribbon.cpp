// Ponfilenok Belt | Sunlight, shade and heat of belts made of ribbons
// Build: clang++ -std=c++17 -O3 -ffast-math -pthread ribbon.cpp -o ribbon
// Run:   ./ribbon ../data/ribbon_plan.bin bands > ../data/ribbon_bands.bin
//        ./ribbon ../data/ribbon_plan.bin heat > ../data/ribbon_heat.bin
//        ./ribbon ../data/ribbon_plan.bin print 5 25   (one design as text: length in km, length by width)
//
// A ribbon is a flat rectangle in the plane of its orbit, with the long side towards the middle of Earth and the short one along
// the motion. Its orbits come from ../tests/ribbon_plan.js. For every length there are the shapes 1:25, 1:50, 1:100 and 1:500.
//
// Ribbons of one orbit lie in one plane and never shade each other. A ray crosses the plane of every other orbit at one point.
// It meets a ribbon there with the probability n * width / (2 pi r), where r is the distance of the point from the middle of Earth,
// if this point lies between the lower and the upper edges. Orbits have different periods, so their phases are independent and
// the probabilities multiply. This is exact except for the shift of the orbits, which is left out as in bands.cpp.
//
// "bands" writes for each length, then for each shape: the annual shadow losses as in bands.bin (24 float32 for Earth's shadow, 24 for the
// belt itself), 4 x 4 float32 with the share of the deflected light of belt c that meets belt b, and the shares for 45 dates as in bands.bin.
// "heat" has the format of heat.bin, for each length, then for each shape. The received share is
// the light divided by that of ribbons in open space with the same angle to the Sun. The annual shadow losses are for a panel area
// of one and contain this angle. Belts are numbered 0 = B, 1 = A, 2 = C, 3 = D. Selections: B = 1, A = 2, C = 4, D = 8.
#include <atomic>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include "panel.hpp"
using namespace std;
constexpr int DATES=45,SHAPES[]={25,50,100,500};constexpr double RHO=.26656*D;
const vector<int> KEEP[4]={{1,5,9,13},{2,6,10,14},{4,5,6,7,12,13,14,15},{8,9,10,11,12,13,14,15}};const int SLOT[]={0,4,8,16};
const double MAIN_LENGTHS[]={2,5,10,20,50,100,300,500};
struct Circle{double a,s,c,n;int band;Vec normal;double share;}; // share: covered part of a circle times its radius
struct Design{double tall,broad;bool main;vector<Circle> rings;double panels[4]={};};
struct Beam{double h,angle[64],part[64];};vector<Beam> beams; // the steering beams of the plan by altitude, for 64 dates
double flux(double M){double E=M;for(int i=0;i<9;i++)E=M+.0167*sin(E);return pow(1-.0167*cos(E),-2);}
Vec unit3(Vec v){return v*(1/sqrt(dot(v,v)));}
vector<Design> read(const char*file){
 ifstream in(file,ios::binary);const auto get=[&](auto v){in.read((char*)&v,sizeof v);return v;};for(int i=0;i<3;i++)get(0.);const int lengths=get(0);vector<Design> out;
 for(int k=0;k<lengths;k++){
  const double tall=get(0.),gap=get(0.),top=get(0.);const int n=get(0);vector<double> h(n);vector<float> e(n);for(double&v:h)v=get(0.);for(float&v:e)v=get(0.f);
  for(int shape:SHAPES){
   Design d{tall,tall/shape,find(begin(MAIN_LENGTHS),end(MAIN_LENGTHS),tall)!=end(MAIN_LENGTHS)};
   for(int i=0;i<n;i++){
    const double a=R+h[i],q=tilt(h[i]),step=2*atan2((d.broad+gap)/2,a*(1+e[i])-tall/2);Circle r{a,sin(q),cos(q),floor(T*(1-2*e[i]-6e-4)/step+.001),h[i]<1442?1:h[i]<=top+1e-6?0:h[i]<3272?2:3};
    r.normal={r.c,0,-r.s};r.share=r.n*d.broad/T;d.panels[r.band]+=r.n;d.rings.push_back(r);
   }
   out.push_back(d);
  }
 }
 beams.resize(get(0));for(Beam&b:beams){b.h=get(0.);for(double&v:b.angle)v=get(uint16_t(0))/1e4;for(double&v:b.part)v=get(uint16_t(0))/1e4;}
 if(!in){fputs("bad plan\n",stderr);exit(1);}return out;
}
// Evenly spread points in up to seven dimensions (additive recurrence).
struct Points{double step[7],shift[7];Points(int dim,uint64_t seed){double phi=1.1;for(int i=0;i<60;i++)phi=pow(1+phi,1./(dim+1));Random random{0x9E3779B97F4A7C15ull*(seed+1)};for(int i=0;i<7;i++){step[i]=pow(phi,-i-1);shift[i]=random();}}double operator()(int k,int i)const{const double v=shift[i]+k*step[i];return v-floor(v);}};
Vec place(const Circle&r,double u,double a){return {a*r.s*sin(u),a*cos(u),a*r.c*sin(u)};}
const Circle&choose(const Design&d,int band,double p,int&self){p*=d.panels[band];int last=0;for(size_t i=0;i<d.rings.size();i++)if(d.rings[i].band==band){last=i;if(p<d.rings[i].n)break;p-=d.rings[i].n;}self=last;return d.rings[last];}
// Every crossing of a ray with another orbit: distance, chance to meet a ribbon, belt.
template<class F> void cross_(const Design&d,int self,Vec x,Vec v,F use){
 for(int i=0;i<int(d.rings.size());i++)if(i!=self){
  const Circle&r=d.rings[i];const double t=-dot(x,r.normal)/dot(v,r.normal);if(!(t>1e-9))continue;const Vec m=x+v*t;const double q=dot(m,m),lo=r.a-d.tall/2,hi=r.a+d.tall/2;if(q>lo*lo&&q<hi*hi)use(t,min(1.,r.share/sqrt(q)),r.band);
 }
}
struct Light{double fan[4][4]={},night[24]={},own[24]={},direct[24]={},share[DATES][39]={},error=0;};
Light light(const Design&d,int seed){
 const int SAMPLES=d.main?24000:6000;Light out;
 for(int j=0;j<DATES;j++){
  const double M=T*j/DATES,f=flux(M)/DATES,disk=RHO/(1-.0167*cos(M));const Vec sun=sunAt(M),ex=unit3(cross(Vec{0,0,1},sun)),ey=cross(sun,ex);
  for(int c=0;c<4;c++)if(d.panels[c]){
   const Points p(5,seed*200+j*4+c);double full=0,got[8]={},dark[8]={},own[8]={};const int slots=KEEP[c].size();
   for(int k=0;k<SAMPLES;k++){
    int self;const Circle&g=choose(d,c,p(k,0),self);const Vec x=place(g,T*p(k,1),g.a+d.tall*(p(k,2)-.5));const double q=disk*sqrt(p(k,3)),w=T*p(k,4);const Vec v=unit3(sun+ex*(q*cos(w))+ey*(q*sin(w)));
    const double z=fabs(dot(g.normal,sun)),b=dot(x,v);const bool lit=b>=0||dot(x,x)-b*b>R*R;double open[4]={1,1,1,1};cross_(d,self,x,v,[&](double,double q,int band){open[band]*=1-q;});full+=z;
    for(int s=0;s<slots;s++){double others=1;for(int b=0;b<4;b++)if(b!=c&&KEEP[c][s]>>b&1)others*=open[b];(lit?got:dark)[s]+=z*others*open[c];if(lit)own[s]+=z*others*(1-open[c]);}
   }
   for(int s=0;s<slots;s++){out.share[j][SLOT[c]+s]=got[s]/full;out.direct[SLOT[c]+s]+=f*got[s]/SAMPLES;out.night[SLOT[c]+s]+=f*dark[s]/SAMPLES;out.own[SLOT[c]+s]+=f*own[s]/SAMPLES;}
  }
  // Light that does not reach Earth.
  const Points p(2,seed*200+190+j);const int RAYS=SAMPLES/2;double kept[16]={};
  for(int k=0;k<RAYS;k++){
   const double q=R*sqrt(p(k,0)),w=T*p(k,1);const Vec x=ex*(q*cos(w))+ey*(q*sin(w))+sun*sqrt(R*R-q*q);double open[4]={1,1,1,1};cross_(d,-1,x,sun,[&](double,double q,int band){open[band]*=1-q;});
   for(int m=1;m<16;m++){double t=1;for(int b=0;b<4;b++)if(m>>b&1)t*=open[b];kept[m]+=1-t;}
  }
  for(int m=1;m<16;m++)out.share[j][23+m]=4*kept[m]/RAYS;
 }
 return out;
}
// Shares of the deflected light of belt c that meets the ribbons of each belt. As in the page: one beam steers, the rest of the light
// leaves forwards and backwards along the orbit. All beams lie in the plane of the orbit, 0 to 7 degrees above the ribbon.
void fan(const Design&d,int seed,double out[4][4]){
 const int SAMPLES=d.main?100000:25000;const double most=asin(sin(RHO)*sqrt(M_PI/RHO)),CLEAR=R+100;
 for(int c=0;c<4;c++)if(d.panels[c]){
  const Points p(6,seed*8+c+9000000);double sum=0;
  for(int k=0;k<SAMPLES;k++){
   const double M=T*p(k,0),u=T*p(k,2);const Vec sun=sunAt(M);int self;const Circle&g=choose(d,c,p(k,1),self);const Vec up={g.s*sin(u),cos(u),g.c*sin(u)},x=up*(g.a+d.tall*(p(k,3)-.5));
   const double z=dot(g.normal,sun),light=fabs(z)*flux(M);const Vec n=g.normal*(z<0?-1:1),X=unit3(sun-g.normal*z),Y=cross(g.normal,X);sum+=light;
   size_t i=0;while(i+2<beams.size()&&beams[i+1].h<g.a-R)i++;const double w=min(1.,max(0.,(g.a-R-beams[i].h)/(beams[i+1].h-beams[i].h))),day=p(k,0)*64;const int j=int(day)%64;const double q=day-int(day);
   double a=0,b=0;for(int m=0;m<4;m++){const Beam&s=beams[i+m/2];const int t=(j+m%2)%64;const double e=(m/2?w:1-w)*(m%2?q:1-q)*s.part[t];a+=e*cos(s.angle[t]);b+=e*sin(s.angle[t]);}
   const double part=min(1.,sqrt(a*a+b*b)),out0=atan2(dot(up,Y),dot(up,X)),lift=asin(sin(most)*sqrt(p(k,4))),limit=acos(-sqrt(1-CLEAR*CLEAR/(g.a*g.a)));
   double turn=atan2(-b,-a)-out0;turn-=T*floor(turn/T+.5);turn=out0+max(-limit,min(limit,turn));if(p(k,5)>part)turn=out0+(p(k,5)>part+(1-part)/2?1:-1)*T/4;
   const Vec v=(X*cos(turn)+Y*sin(turn))*cos(lift)+n*sin(lift);const double B=dot(x,v),C=dot(x,x)-R*R;const double end=B<0&&B*B>C?-B-sqrt(B*B-C):1e18;
   struct Hit{double t,q;int band;};vector<Hit> hits;cross_(d,self,x,v,[&](double t,double q,int band){if(t<end)hits.push_back({t,q,band});});sort(hits.begin(),hits.end(),[](const Hit&a,const Hit&b){return a.t<b.t;});
   double left=light;for(const Hit&h:hits){out[c][h.band]+=left*h.q;left*=1-h.q;}
  }
  for(int b=0;b<4;b++)out[c][b]/=sum;
 }
}
struct Heat{double v[16][4][6]={},front[16][4][7]={};};
Heat heat(const Design&d,int seed){
 const int SAMPLES=d.main?200000:40000;Heat r;
 for(int b=0;b<4;b++)if(d.panels[b]){
  const Points p(6,seed*8+b+5000000);struct Hit{double t,q;int band;};vector<Hit> hits;
  for(int k=0;k<SAMPLES;k++){
   const double M=T*p(k,0),u=T*p(k,2);const Vec sun=sunAt(M);int self;const Circle&g=choose(d,b,p(k,1),self);const Vec x=place(g,u,g.a+d.tall*(p(k,3)-.5)),n=g.normal*(dot(g.normal,sun)<0?-1:1),up=x*(1/sqrt(dot(x,x))),along=cross(n,up);
   const auto look=[&](Vec v,double end){hits.clear();cross_(d,self,x,v,[&](double t,double q,int band){if(t<end)hits.push_back({t,q,band});});sort(hits.begin(),hits.end(),[](const Hit&a,const Hit&b){return a.t<b.t;});};
   const double q=sqrt(p(k,4)),w=T*p(k,5);
   for(int face=0;face<2;face++){
    const Vec v=up*(q*cos(w))+along*(q*sin(w))+n*(max(1e-6,sqrt(1-p(k,4)))*(face?-1:1));const double B=dot(x,v),C=dot(x,x)-R*R,earth=B<0&&B*B>C?-B-sqrt(B*B-C):1e18,day=earth<1e17?max(0.,dot(x+v*earth,sun)/R):0;look(v,earth);
    for(int m=1;m<16;m++)if(m>>b&1){double left=1;for(const Hit&h:hits)if(m>>h.band&1){r.v[m][b][h.band]+=.5/SAMPLES*left*h.q;left*=1-h.q;}if(earth<1e17){r.v[m][b][4]+=.5/SAMPLES*left;r.v[m][b][5]+=.5/SAMPLES*left*day;}}
   }
   // Sunlight reflected by Earth onto the front face: one ray, spread evenly over the disk of Earth.
   const double open=1-sqrt(1-R*R/dot(x,x)),ca=1-p(k,4)*open,sa=sqrt(max(0.,1-ca*ca));const Vec v=up*-ca+n*(sa*cos(w))+along*(sa*sin(w));
   const double z=dot(v,n),B=dot(x,v),earth=-B-sqrt(max(0.,B*B-dot(x,x)+R*R)),day=dot(x+v*earth,sun)/R;if(z<=1e-6||day<=0)continue;
   look(v,earth);const double s=z*day*2*open/SAMPLES,wave[7]={1,2*cos(M),2*sin(M),2*cos(2*M),2*sin(2*M),2*cos(3*M),2*sin(3*M)};
   for(int m=1;m<16;m++)if(m>>b&1){double left=1;for(const Hit&h:hits)if(m>>h.band&1)left*=1-h.q;for(int i=0;i<7;i++)r.front[m][b][i]+=s*left*wave[i];}
  }
 }
 return r;
}
template<class F> void everywhere(int n,F job){atomic<int> next{0};vector<thread> pool;for(int t=max(1,int(thread::hardware_concurrency())-2);t--;)pool.emplace_back([&]{for(int i;(i=next++)<n;)job(i);});for(auto&t:pool)t.join();}
int main(int argc,char**argv){
 if(argc<3){puts("ribbon plan.bin bands | heat | print length shape");return 1;}
 const string what=argv[2];auto designs=read(argv[1]);if(what=="print")designs.erase(remove_if(designs.begin(),designs.end(),[&](const Design&d){return fabs(d.tall-atof(argv[3]))>1e-9||fabs(d.tall/d.broad-atof(argv[4]))>1e-6;}),designs.end());
 // Fewer digits for the lengths of the graph alone, so that the file gets smaller.
 const auto whole=[](const Design&d,double v){const int q=d.main?2:16;if(v>1.0001){fprintf(stderr,"too large: %g\n",v);exit(1);}return min(65535l,lround(v*65535/q)*q);};
 const int n=designs.size();vector<Light> l(n);vector<Heat> h(n);if(what!="heat")everywhere(n,[&](int i){l[i]=light(designs[i],i);fan(designs[i],i,l[i].fan);});if(what!="bands")everywhere(n,[&](int i){h[i]=heat(designs[i],i);});
 for(int i=0;i<n;i++){
  const Design&d=designs[i];const auto floats=[](const double*v,int n){for(int i=0;i<n;i++){const float w=v[i];fwrite(&w,4,1,stdout);}};
  if(what=="print"){
   printf("%g x %g km, ribbons in B A C D: %.0f %.0f %.0f %.0f\n",d.tall,d.broad,d.panels[0],d.panels[1],d.panels[2],d.panels[3]);
   for(int c=0;c<4;c++)for(size_t s=0;s<KEEP[c].size();s++){double sum=0;for(int j=0;j<DATES;j++)sum+=l[i].share[j][SLOT[c]+s]/DATES;if(d.panels[c])printf("light of %c in selection %d: %.3f PW, share %.4f, lost to Earth's shadow %.4f, to its own ribbons %.4f\n","BACD"[c],KEEP[c][s],l[i].direct[SLOT[c]+s]*d.panels[c]*d.tall*d.broad*1.361e-6,sum,l[i].night[SLOT[c]+s],l[i].own[SLOT[c]+s]);}
   for(int m=1;m<16;m++){double sum=0;for(int j=0;j<DATES;j++)sum+=l[i].share[j][23+m]/DATES/4;printf("Earth, selection %d: %.5f\n",m,sum);}
   for(int c=0;c<4;c++)if(d.panels[c])printf("deflected light of %c that meets B A C D: %.4f %.4f %.4f %.4f\n","BACD"[c],l[i].fan[c][0],l[i].fan[c][1],l[i].fan[c][2],l[i].fan[c][3]);
   for(int m:{1,2,4,8,15})for(int b=0;b<4;b++)if(m>>b&1){printf("heat %2d %c",m,"BACD"[b]);for(double v:h[i].v[m][b])printf(" %.4f",v);for(double v:h[i].front[m][b])printf(" %.5f",v);puts("");}
  }else if(what=="bands"){
   floats(l[i].night,24);floats(l[i].own,24);floats(l[i].fan[0],16);for(auto&row:l[i].share)for(double v:row){const uint16_t w=whole(d,v);fwrite(&w,2,1,stdout);}
  }else for(int m=1;m<16;m++){
   bool ok=true;for(int c=0;c<4;c++)ok&=!(m>>c&1)||d.panels[c];if(!ok)continue;
   for(int b=0;b<4;b++)if(m>>b&1){for(double v:h[i].v[m][b]){const uint16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}for(double v:h[i].front[m][b]){const int16_t w=lround(v*65535);fwrite(&w,2,1,stdout);}}
  }
 }
}
