// Ponfilenok Belt | Annual optical calculations
// Build with clang++ -std=c++17 -O3 -ffast-math annual.cpp -o annual
// The Surface table: ./annual 0 > ../data/surface.bin
// Former grid layouts (not used by the simulator): pass 300, 600, 1200 or 2400 for
// satellite pitch in km, or ./annual 400 48 0 180 200 for a 200 km square grid.
// Valid pitch is 1, 2, 4 or 8 times side. Default side is 300 km.
// Binary output: 180 equally spaced mean anomalies from 0, each containing
// 16 configurations (mask B=1, A=2, C=4, D=8, where A is the lower belt and B is BELT). Each has 29 native float32:
// solar PW for B,A,C,D; PW diverted from Earth; 4x4 marginal shading PW
// (row removed, column restored); PW that B,A,C,D would gain without Earth's shadow; PW that they would gain
// without shading themselves. Multiply solar PW by .30 for electric.
// Sunlight is 1361 W/m2, its value at the mean distance from the Sun. The page
// multiplies each date by the inverse square of the distance.
// Geometric order A-B-C-D used internally. Earth's opaque disk blocks
// the far side. Increasing radius is closer on the near side, and farther
// behind on the far side. Count the first band, then the next distinct one.
// Surface: integrate projected radial intervals for each azimuth, splitting
// at face changes and edge-on projections. Satellites: 200 or 300 km square,
// twice the side for altitude spacing, projected polygon overlaps and Earth limb.
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace std;
constexpr double R=6378.137,D=M_PI/180, r2=R*R;
double top=pow(1.5*sqrt(398600.4418)*1.08262668e-3*r2*365.2422*86400/(2*M_PI),2./7);
double beta(double h){return asin(min(1.,pow((R+h)/top,3.5)));}
double rad2(double t){return top*top*pow(sin(t),4./7);}
struct Ring{double c,s,r,sc;};


#include <random>
#include <cstring>
double H[512];
void clear(){memset(H,0,sizeof(H));}
void save(double unit){
 float out[16][29]={};
 for(int cfg=1;cfg<=15;cfg++){
  double row[29]={};
  int mask=((cfg&1)<<1)|((cfg&2)>>1)|(cfg&12);
  for(int h=1;h<512;h++)if(H[h]){
   int f=mask&h,b=mask&(h>>4);
   if(h&256){ // light heading for Earth
    if(!f&&b){int c=__builtin_ctz(b);row[21+(c<2?1-c:c)]+=unit*H[h];}
    b=0;
   }
   if(!(f|b))continue;
   int a=f?31-__builtin_clz(f):__builtin_ctz(b);
   double val=unit*H[h];
   int ia=a<2?1-a:a;row[ia]+=val;
   if(f==1<<a&&b&&__builtin_ctz(b)==a)row[25+ia]+=val; // the next sheet is the same band
   if(h&256)row[4]+=val;
   f&=~(1<<a);b&=~(1<<a);
   if(f|b){int c=f?31-__builtin_clz(f):__builtin_ctz(b);
   int ic=c<2?1-c:c;
   row[5+4*ia+ic]+=val;}
  }
  for(int k=0;k<29;k++)out[cfg][k]=row[k];
 }
 fwrite(out,sizeof(out),1,stdout);
}
void calc(int nd,int na,int nk){
double sum=0,sh=0,ls=1e10,hs=0,alone[4]={},full[4]={},blocked[4]={},ter[4]={},tot=0,mat[4][4]={};
double lim[]={beta(800),beta(1442),beta(2434),beta(3272),M_PI/2};
vector<Ring> bands[4];
for(int c=0;c<4;c++){
int N=c==3?nk:nk/6;
for(int k=0;k<=N;k++){double t=lim[c]+(lim[c+1]-lim[c])*k/N;bands[c].push_back({cos(t),sin(t),rad2(t),0});}}
for(int j=0;j<nd;j++){clear();
double M=2*M_PI*(j)/nd,l=M+282.9*D,L=l+.0334*sin(M),e=23.4393*D,dec=asin(sin(e)*sin(L)),a=atan2(cos(e)*sin(L),cos(L))-l;
double d0=dec,a0=a;
for(int ksun=0;ksun<12;ksun++){
double ang=2*M_PI*(ksun+.5)/12, r=.26656*D*sqrt(.5)/(1-.0167*cos(M));
dec=asin(sin(d0)*cos(r)+cos(d0)*sin(r)*sin(ang));
a=a0+atan2(sin(r)*cos(ang),cos(d0)*cos(r)-sin(d0)*sin(r)*sin(ang));
double sx=cos(dec)*cos(a),sz=sin(dec),area=0;
for(auto &v:bands) for(auto &k:v)k.sc=1/(k.c*sx-k.s*sz);
double edge=atan2(sx,sz);
for(int i=0;i<na;i++){
double p=M_PI*(i+.5)/na,ux=-sin(a)*cos(p)-cos(a)*sin(dec)*sin(p),uz=cos(dec)*sin(p);
double zero=atan2(ux,uz);

struct Event{double r;int bit;};Event ev[28];int len=0;
for(int c=0;c<4;c++){auto &v=bands[c];double q0=lim[c],q1=lim[c+1];int nk=v.size()-1;
double cuts[4]={q0,q1};int n=2;
if(zero>q0 && zero<q1)cuts[n++]=zero;
if(edge>q0 && edge<q1)cuts[n++]=edge;
sort(cuts,cuts+n);int idx=0;
double last=0;
for(int m=1;m<n;m++){
double l=cuts[m-1],u=cuts[m],t=(l+u)*.5;
int sign=((ux*cos(t)-uz*sin(t))*(sx*cos(t)-sz*sin(t))>0);
int end=m==n-1?nk+1:ceil((u-q0)*nk/(q1-q0));
double mn=1e10,mx=0;
while(idx<end){auto &k=v[idx++]; double q=(k.c*ux-k.s*uz)*k.sc,w=k.r/(1+q*q);mn=min(mn,w);mx=max(mx,w);}
if(l==zero||u==zero){double z=rad2(zero);mx=max(mx,z);mn=min(mn,z);}
if(l==edge||u==edge){mn=0;}
if(mx<mn)continue;

int bit=1<<(c+4*sign);ev[len++]={mn,bit};ev[len++]={mx,bit};
}}
ev[len++]={r2,0};
sort(ev,ev+len,[](Event a,Event b){return a.r<b.r;});
int mask=0;
for(int k=0;k<len-1;k++){
 mask^=ev[k].bit;double w=(ev[k+1].r-ev[k].r)*.5;bool inside=ev[k].r<r2;
 if(!mask||w==0)continue;
 for(int j=0;j<2;j++){
 int front=(mask>>(j*4))&15,back=(mask>>((1-j)*4))&15;
 int all=front|back;if(!all)continue;
 
H[front|(back<<4)|(inside?256:0)]+=w;
}
}
}}
save(M_PI*1.361e-6/(na*12));
}}
// All panels are parallel, oriented to the centre of the solar disk.
// Project along each sample ray to z=0 in a Sun frame. A shear preserves
// the square footprint. Partition overlaps into disjoint rectangles and
// credit each rectangle once. Calculate partially covered Earth-limb cells
// with 16-point midpoint quadrature in x and an exact chord length in y.
struct Panel{double x,y,z;int band;};
double earthArea(double x,double y,double w,double h,double tx,double ty){
 double m=sqrt(x*x+y*y),radius=sqrt(w*w+h*h)*.5;
 double den=1+tx*tx+ty*ty;
 if(m+radius<=R)return w*h;
 if(m-radius>=R*sqrt(den))return 0;
 const double a=1+tx*tx;
 double total=0;
 for(int i=0;i<16;i++){
  double u=x+w*((i+.5)/16-.5);
  double v=u*tx*ty/a,dy=sqrt(max(0.,den*(a*r2-u*u)))/a;
  total+=max(0.,min(y+h*.5,v+dy)-max(y-h*.5,v-dy));
 }
 return total*w/16;
}
void swarm(int nd,int rays,int pitch,int begin,int end,int side){
 const double L=side,half=L/2;
 constexpr int W=260;
 
 vector<Panel> base,v;
 
 for(int j=begin;j<end;j++){
  clear();base.clear();
  double M=2*M_PI*j/nd,l=M+282.9*D,Ls=l+.0334*sin(M),e=23.4393*D;
  double dec=asin(sin(e)*sin(Ls)),az=atan2(cos(e)*sin(Ls),cos(Ls))-l;
  double ca=cos(az),sa=sin(az),cd=cos(dec),sd=sin(dec);
  for(int h=800;h<top-R;h+=2*side){
   double q=beta(h),a=R+h;
   double du=2*asin(pitch/(2*a)); // centre-to-centre chord, one residual interval per ring
   int N=floor(2*M_PI/du),b=h<1442?0:h<2434?1:h<3272?2:3;
   double phi=sqrt(398600.4418/(a*a*a))*(365.2422*86400*j/nd)+((h-800)/(2*side))*2.399963229728653;
   for(int i=0;i<N;i++){
    double u=phi+du*i,x=a*sin(q)*sin(u),y=a*cos(u),z=a*cos(q)*sin(u);
    base.push_back({-sa*x+ca*y,-sd*(ca*x+sa*y)+cd*z,cd*(ca*x+sa*y)+sd*z,b});
   }
  }
  v.resize(base.size());
  for(int k=0;k<rays;k++){
   double t=k*2.399963229728653,alpha=.26656*D/(1-.0167*cos(M))*sqrt((k+.5)/rays);
   double tx=tan(alpha)*cos(t),ty=tan(alpha)*sin(t);
   // Clip footprints to horizontal strips of width L. Sweep the x events
   // of each strip, keeping y boundaries of the active squares in order.
   struct E {double x; int idx;};
   struct Y {double y;int idx,bit;};
   static vector<E> rows[W];vector<Y> active;active.reserve(256);
   for(auto &row:rows)row.clear();
   for(int i=0;i<(int)v.size();i++){
    Panel p=base[i];p.x-=tx*p.z;p.y-=ty*p.z;v[i]=p;
    int y0=floor((p.y-half)/L)+W/2;
    for(int a:{y0,y0+1}){rows[a].push_back({p.x-half,i+1});rows[a].push_back({p.x+half,-(i+1)});}
   }
   for(int j=0;j<W;j++)if(!rows[j].empty()){
    auto &row=rows[j];sort(row.begin(),row.end(),[](const E&a,const E&b){return a.x<b.x;});
    double low=(j-W/2)*L,high=low+L;
    active.clear();
    for(int k=0;k<(int)row.size()-1;k++){
     int idx=abs(row[k].idx)-1;const auto &p=v[idx];int bit=p.band+(p.z<0?4:0);
     if(row[k].idx>0){
      double y0=max(low,p.y-half),y1=min(high,p.y+half);
      if(y1>y0)
      for(Y edge: {Y{y0,idx,bit+1},Y{y1,idx,-bit-1}}){
        int z=active.size();active.emplace_back();while(z>0&&active[z-1].y>edge.y){active[z]=active[z-1];--z;}active[z]=edge;
      }
     }else{
      int write=0;for(int m=0;m<(int)active.size();m++)if(active[m].idx!=idx)active[write++]=active[m];
      active.resize(write);
     }
     double dx=row[k+1].x-row[k].x,u=row[k].x+dx*.5;
     if(dx<=0||active.empty())continue;
     int cnt[9]={},hit=0;
     for(int n=0;n+1<(int)active.size();n++){
      int flag=active[n].bit,ix=abs(flag);
      cnt[ix]+=flag>0?1:-1;
      if(cnt[ix])hit|=1<<(ix-1);else hit&=~(1<<(ix-1));
      double dy=active[n+1].y-active[n].y;
      if(!hit||dy<=0)continue;
      double oc=earthArea(u,active[n].y+dy*.5,dx,dy,tx,ty);
      H[hit]+=dx*dy-oc;H[hit|256]+=oc;
     }
    }
   }
  }
  save(1.361e-6/rays);
 }
}
int main(int argc,char**argv){
 int n=180,mode=argc>1?atoi(argv[1]):0;
 int side=argc>5?atoi(argv[5]):300;
 if(!mode)calc(n,360,900);
 else if((side==200||side==300)&&(mode==side||mode==2*side||mode==4*side||mode==8*side))
   swarm(n,argc>2?max(1,atoi(argv[2])):48,mode,argc>3?atoi(argv[3]):0,argc>4?atoi(argv[4]):n,side);
 else return 1;
}
