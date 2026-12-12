#include <png.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <initializer_list>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <dispatch/dispatch.h>
#include <cstring>
using namespace std;
using Pixel = unsigned char __attribute__((ext_vector_type(4)));
using V = float __attribute__((ext_vector_type(4)));
const V white={1,1,1,0};
inline V col(float x,float y,float z){return V{x,y,z,0};}
inline float sq(float x){return x*x;}
inline float sat(float x){return fminf(1.f,fmaxf(0.f,x));}
inline float sm(float x){x=sat(x);return x*x*(3-2*x);}
inline float ss(float a,float b,float x){return sm((x-a)/(b-a));}
inline float fract(float v){return v-floorf(v);}
inline float fold(float v){return 1-fabsf(fract(v*.5f)*2-1);}
inline float lum(V x){return .27f*x[0]+.63f*x[1]+.1f*x[2];}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline unsigned hash32(unsigned x){x^=x>>16; x*=0x7feb352d; x^=x>>15; x*=0x846ca68b;return x^(x>>16);}
inline float urand(unsigned x){return float(hash32(x))*2.3283064e-10f;}
inline float noise(float x,float y){
 int ax=floorf(x),ay=floorf(y);float fx=sm(x-ax),fy=sm(y-ay);unsigned a=unsigned(ax)+unsigned(ay)*13457;
 return mix(mix(urand(a),urand(a+1),fx),mix(urand(a+13457),urand(a+13458),fx),fy);
}
struct Tex {
 int w,h;vector<Pixel> p;
 void open(const char*fn){
  png_image im{};im.version=PNG_IMAGE_VERSION;
  if(!png_image_begin_read_from_file(&im,fn)){perror(fn);exit(1);}
  im.format=PNG_FORMAT_RGBA; w=im.width;h=im.height;p.resize(w*h);
  if(!png_image_finish_read(&im,nullptr,p.data(),0,nullptr)){fprintf(stderr,"%s\n",im.message);exit(1);}
  png_image_free(&im);
 }
 inline V at(float x,float y)const{
  x=fminf(fmaxf(x,0),w-1.001f); y=fminf(fmaxf(y,0),h-1.001f);
  int i=int(x), j=int(y);x-=i;y-=j;
  const Pixel*d=p.data()+w*j+i;
  return mix(mix(__builtin_convertvector(d[0],V),__builtin_convertvector(d[1],V),x),
             mix(__builtin_convertvector(d[w],V),__builtin_convertvector(d[w+1],V),x),y);
 }
};
Tex hall,wood,room,stillLife,chair,closeBg;
struct Vertex {float x,y,z;};
#include "contour.h"
#if __has_include("dining.h")
#include "dining.h"
#else
template<typename F> void diningParts(F poly){poly({{594,375,4.2},{1088,375,4.2},{1088,680,4.2},{594,680,4.2}});}
#endif
struct Span{float start,finish; V a,b;};
struct Scan{Span s[42];int n=0;};
int W,H;
constexpr float pi=3.141592654f,HW=.905f,HF=1.14f,HC=1.11f;
struct Camera {
 float t,X,Y,Z,dis,focal,roomZ,wallZ,roll,pitch,yaw,stretch,surge,tremor,blue,lighting,exposure;
 float sr,cr,sp,cp,sy,cy,px,py,jx,jy;
 bool macro;
 V r0,rx,ry;
 vector<Scan> scan;
 Camera(float time,float jitx=0,float jity=0,float lensX=0,float lensY=0):t(time),jx(jitx),jy(jity){
  float beats[]={-.11f,.65f,1.47f,2.3f,3.14f,4,4.94f,6.05f,7.20f};
  float phase=0;
  for(int i=0;i<8;i++)phase+=sat((t-beats[i])/(beats[i+1]-beats[i]));
  float step=phase*pi, bounce=cosf(step*2-.52f),walking=ss(.07f,.65f,t)*ss(6.65f,6.04f,t);
  float freeze=ss(6.1f,6.85f,t),grow=ss(6.65f,10.98f,t), rush=ss(12.45f,12.93f,t);
  surge=rush;
  float onset=ss(2.82f,6.63f,t);
  float open=ss(6.6f,11.13f,t);
  float dist=3.f+4.1f*onset+8.f*open+61.f*powf(open,5.1f);
  float pull=ss(7.05f,10.98f,t);
  float shake=(.6f+.4f*cosf(t*3))*grow*ss(11.1f,10.91f,t);
  float sprint=ss(12.45f,12.855f,t);
  float advance=.34f*fminf(t,6.26f)+.41f*ss(2.55f,6.32f,t)+.016f*sinf(step*2-.3f)*walking;
  advance+=.05f*ss(6.15f,6.68f,t)-.07f*ss(6.58f,7.48f,t)+.082f*ss(7.64f,10.98f,t);
  dis=(dist-advance);
  if(t>12.45f)dis=expf(mix(logf(dis),logf(.29f),sprint*sprint*.87f+sprint*.13f));
  // The textures remain fixed to the apartment for the walk, then travel backwards through space.
  Z=advance-1.2f*pull-12.45f*powf(pull,3.7f);
  Z+= (dist-advance-dis)*.83f;
  roomZ=Z+dis;wallZ=Z;
  blue=sat(.45f*onset+.55f*grow)*(1-ss(12.60f,12.82f,t));
  float sway=(.022f*walking)*cosf(step-.84f);
  X=sway+.026f*sinf(1.15f*t+.3f)+.009f*sinf(2.66f*t-.8f)+.033f*ss(3,4.3,t)-.094f*ss(4.32,6.14,t)+.085f*ss(6.08,9.6,t);
  Y=.016f*sinf(1.56f*t+.5f)+.016f*bounce*walking-.022f*ss(3.14,5.2,t)+.04f*ss(5.2,6.6,t)+.004f*sinf(12*t)*walking;
  focal=1032+40*onset+49*ss(5.78,7.5,t)-193*grow+126*rush;
  roll=.0076f*sinf(t*1.58f+.55f)-.0065f*walking*sinf(step)+.002f*cosf(t*7.1f)+.019f*ss(5.1,6.9,t)-.029f*ss(7.4,10.8,t);
  pitch=.045f+.007f*cosf(1.94f*t)+.006f*sinf(step*2+.57f)*walking-.028f*onset-.022f*grow;
  yaw=-X/fmaxf(3.65f,dis+1.14f)+.008f*sinf(2.04f*t)+.0032f*cosf(3.37f*t)+.0013f*sinf(14.6f*t);
  yaw+=.002f*sinf(43*t)*shake; pitch+=.003f*sinf(29*t+.35f)*shake;
  roll+=.011f*shake*sinf(20*t);
  X*=1-sprint;Y*=1-sprint;
  macro=t>=12.8000f;
  exposure=1.f+.018f*sinf(1.9f*t)-.04f*ss(1.9,3.3,t)+.06f*onset;
  if(macro){
    float a=t-12.88f,b=fmaxf(0,a);
    float settle=expf(-5.25f*b),ramp=ss(12.800f,12.894f,t);
    X=.011f*sinf(3.2f*a)+.006f*sinf(a*1.4f)+.0045f*settle*cosf(28*a);
    Y=.006f*cosf(2.9f*a)+.008f*settle*cosf(21*a);
    Z=.027f*settle*cosf(18*a)-.018f*ss(0,1.3f,a)+.031f*ss(1.1,2.17,a);
    roll=.008f*cosf(2.2f*a)+.011f*settle*sinf(33*a);
    pitch=-.006f*sinf(3.8f*a)-.008f*settle*sinf(20*a);yaw=-X*.61f+.002f*cosf(3.8f*a);
    focal=1590*(1.064f+.018f*ss(0,1.78f,a))*(.937f+.063f*ramp);
    exposure=1.f+.15f*expf(-6*b);blue=0;
  }
  // Thin lens. Focus is driven manually between the chair and the edge of the doorway.
  float focus=3.76f+dis-3.f-.43f*ss(1.65f,3,t)-.63f*ss(5.05f,6.01f,t);
  focus=fminf(7.6f,fmaxf(1.64f,focus));
  float radius=.0041f+.0022f*ss(1.45f,2.95f,t);
  if(macro){
    focus=1.65f-.76f*ss(12.86f,13.18f,t)+.13f*ss(13.19f,13.52f,t)-.067f*ss(14,15,t);
    radius=.0041f;
  }
  if(t>12.45f && !macro)focus=fmaxf(1.45f,fminf(dis+1.3f,7.25f));
  float xap=lensX*radius,yap=lensY*radius;
  X+=xap;Y+=yap;yaw-=xap/focus;pitch-=yap/focus;
  sr=sinf(roll);cr=cosf(roll);sp=sinf(pitch);cp=cosf(pitch);sy=sinf(yaw);cy=cosf(yaw);
  px=W*.5f-.5f-jx;py=H*.5f-.5f-jy;
  rx=rot(1,0,0);ry=rot(0,1,0);r0=rot(0,0,1);
  scan.resize(H);
  int component=0;
  auto build=[&](initializer_list<Vertex> pts){
   int part=component++;
   if(macro && part==8)return;
   float spread=0;
   if(macro){
      if(part==6)spread=34.f;
      if(part==7)spread=49.f;
      if(part==9)spread=-34.f;
   }
   add(pts,spread);
  };
  if(macro)chairParts(build);else diningParts(build);
 }
 V rot(float x,float y,float z){
  float a=cr*x-sr*y,b=sr*x+cr*y,c=cp*z-sp*b;
  return col(cy*a+sy*c,cp*b+sp*z,cy*c-sy*a);
 }
 inline V ray(float x,float y)const {
  return r0+rx*(x-px)*(1672.f/W/focal)+ry*(y-py)*(1672.f/W/focal);
 }
 void add(initializer_list<Vertex> p, float spread) {
  struct Proj{float x,y;V st;};
  vector<Proj> ps;
  float miny=H,maxy=0;
  for(auto v:p){
   float shift=spread;
   if(spread!=0)shift*=1-.1f*ss(160,635,v.y);
   float a=(v.x+shift-(macro?835.5f:835.f))*v.z/(macro?1590.f:1000.f)-X;
   float b=(v.y-(macro?470.f:394.f))*v.z/(macro?1590.f:1000.f)-Y;
   float c=v.z+(macro?-Z:(dis-3.f));
   float ux=cy*a-sy*c,uz=sy*a+cy*c,uy=cp*b-sp*uz;
   float w=1/fmaxf(.01f,sp*b+cp*uz);
   float x=(cr*ux+sr*uy)*w*focal*(W/1672.f)+px,y=(-sr*ux+cr*uy)*w*focal*(W/1672.f)+py;
   miny=min(miny,y);maxy=max(maxy,y);
   ps.push_back({x,y,col(v.x*w,v.y*w,w)});
  }
  for(int j=max(0,int(ceil(miny)));j<min(H,int(ceil(maxy)));j++){
    Proj q[120];int n=0;
    for(int i=0;i<ps.size();i++){
     auto a=ps[i],b=ps[(i+1)%ps.size()];
     if((a.y>j)==(b.y>j))continue;
     float u=(j-a.y)/(b.y-a.y);
     q[n++]={mix(a.x,b.x,u),0,mix(a.st,b.st,u)};
    }
    sort(q,q+n,[](auto a,auto b){return a.x<b.x;});
    for(int i=0;i+1<n;i+=2){
     auto &l=scan[j];if(l.n>=42)abort();
     Proj a=q[i],b=q[i+1];
     l.s[l.n++]={a.x,b.x,a.st,(b.st-a.st)/max(.00001f,b.x-a.x)};
    }
  }
 }
};
constexpr float stride=2.52f;
inline V lightTint(float u){return mix(white,col(.61f,.87f,1.19f),u);}
inline float lamp(float z){float p=fract((z-3.36f)/(stride*2)+.5f)-.5f;return 1/(1+sq(p*7));}
inline V plaster(float y,float z,bool right){
 float u=22+fold(z*.81f)*303;
 float v=58+fold((y+.94f)*.43f)*816;
 V a=hall.at(right?1671-u:u,v);
 return mix(a,col(151,128,98),.18f);
}
inline V sideWall(const Camera& c,float y,float z,bool right,float d){
 float offset=(z-2.12f)/stride;
 float k=floorf(offset+.5f);
 float local=(offset-k)*stride;
 float wallToBack=c.roomZ-z, sk=HF-y,up=HC+y;
 float farDoor=ss(.02f,.12f,wallToBack);
 float p=(local+.395f)/.79f;
 float u=1.255f*p/(1+.255f*p);
 float zlight=lamp(z);
 float occ=1-.22f*ss(.20f,0,sk)-.22f*ss(.16f,0,up)-.33f*ss(.24f,0,wallToBack);
 float bounce=(.85f+.13f*ss(1.4f,0,wallToBack))*(1-.13f*ss(1,0,wallToBack))*(1-.09f*ss(0,.5f,local)*ss(1.22f,.63f,local));
 float neutral=.98f*ss(7.5f,0,wallToBack);
 float l= .292f+neutral*.775f+.263f*zlight+.064f*ss(2,0,d);
 V shade=lightTint(c.blue)*((bounce+.04f)*occ*l);
 V a=plaster(y,z,right);
 a*=1+.064f*(noise(z*.89f+2.f,y*.95f)-.5f)+.034f*(noise(z*32,y*33)-.5f);
 a+=col(11,8,3)*(ss(0,.7f,y)*ss(1.35f,.58f,y)*ss(2.4f,.0f,wallToBack));
 float edge=fabsf(local)-.395f;
 if(edge>0 && edge<.14f)a*=1-(.21f*ss(.09f,0,edge)+.19f*ss(.013f,0,edge))*farDoor*ss(-1.02f,-.92f,y);
 // switch and socket on the casing side
 if(local>.40f&&local<.91f){
   float s=(local-.40f)/.51f;
   float x=mix(1220,1138,s), v=394+y*(x-835)/HW;
   if(right && x>1152&&x<1190&&v>306&&v<371)
      a*=mix(white,hall.at(x,v)/col(130,106,75),ss(1152,1158,x)*ss(1190,1183,x)*ss(306,313,v)*ss(371,365,v));
   if(!right && x>1191&&x<1212 && v>725 && v<788){
     V b=hall.at(1670-x,v);
     a=mix(a,b,ss(1191,1197,x)*ss(1212,1208,x)*ss(725,740,v)*ss(788,784,v));
   }
 }
 if(sk<.074f){
   V b=wood.at(415+sk*572,fold(z*.49f)*1250);
   float m=.46f+.31f*ss(.051f,.066f,sk)-.53f*ss(.066f,.071f,sk)-.18f*ss(.012f,0,sk);
   a=mix(a,b*m,ss(.074f,.070f,sk));
 }
 if(up<.027f)a*=.48f+.26f*ss(.004f,.021f,up);
 if(edge<.004f && y>-.952f && farDoor>0){
  float coord=right?mix(1333,1221,u):mix(363,462,u);
  float hori=fabsf(coord-835);
  float v=394+y*hori/HW;
  // complete the upper and lower portions of the doors outside of the reference field
  float ty= v<72?72.f+(72.f-v)*.46f:(v>823?823-(v-823)*.29f:v);
  V door=hall.at(coord,ty);
  float dy=y+.944f;
  float trim=min(min(.395f-fabsf(local),dy),sk);
  if(dy<.077f){
    V casing=wood.at(940+dy*520,521+600*local)*(.45f+.18f*ss(.006f,.017f,dy)-.34f*ss(.037f,.051f,dy)+.28f*ss(.055f,.074f,dy));
    door=mix(casing,door,ss(.055f,.07f,dy));
  }
  if(trim<.006f)door*=.52f+.48f*ss(.001f,.006f,trim);
  if(sk<.018f)door*=.28f+.72f*ss(.002f,.014f,sk);
  float glint=ss(4.f,.20f,wallToBack);
  V dark=mix(door,col(89,55,30)*(.45f+.55f*sat(lum(door)/62)),.51f*ss(130,175,lum(door))*(1-glint));
  a=mix(a,dark,ss(.004f,-.003f,edge)*ss(-.952f,-.945f,y)*farDoor);
 }
 if(!right && local>.33f && local<.49f && y>.12f && y<.235f){
   float hx=462.f+(local-.395f)*128,hy=394+y*412.f;
   float width=8.2f-ss(465.f,471.f,hx)*1.8f;
   float tip=ss(width+1,width-1,fabsf(hy-468.6f))*ss(471,469,hx)*ss(457,461,hx)*farDoor;
   a=mix(a,hall.at(hx,hy),tip);
 }
 a*=shade;
 a+=col(11,15,18)*(1-neutral)*(.37f+.63f*zlight);
 a+=col(5,6,6)*ss(0,12,d);
 return a;
}
inline V overhead(const Camera&c,float x,float z,float dz){
 float r=HW-fabsf(x), edge=ss(.08f,0,r), win=ss(7,0,c.roomZ-z);
 float light=lamp(z)*(.94f-.31f*sq(x));
 V a=plaster(x,z,false)*(.38f+.53f*win+.16f*light)*lightTint(c.blue)*(1-.24f*edge-.2f*ss(.46f,0,c.roomZ-z));
 if(r<.023f)a*=.39f+ss(.01f,.029f,r)*.54f;
 float l=(fract((z-3.36f)/(2*stride)+.5f)-.5f)*2*stride;
 float s=sqrtf(sq(x)+sq(l));
 float power=ss(.22f,.67f,c.roomZ-z);
 if(s<.133f){
   V fixture=col(115,102,85)*(.38f+1.4f*ss(.126f,.114f,s)-1.40f*ss(.107f,.092f,s));
   fixture=mix(fixture,col(266,241,187),ss(.09f,.082f,s));
   a=mix(a,fixture,power*ss(.133f,.126f,s));
 }
 return a+col(29,28,24)*(power/(1+sq(s*3)));
}
inline V floorboards(const Camera& c,float x,float z,float dx,float dy,float d){
 float edge=HW-fabsf(x),toRoom=c.roomZ-z;
 float u=(x/HW*.498f+.50f)*1252,v=fold(z*.614f)*1250;
 V albedo=wood.at(u,v);
 float occ=(1-.35f*ss(.15f,0,edge)-.23f*ss(.018f,0,edge))*(1-.21f*ss(.28f,0,toRoom));
 float sun=ss(6.4f,0,toRoom);
 float lampL=lamp(z);
 V base=albedo*(.24f+.34f*sun+.18f*lampL)*col(.88f,.84f,.88f)*lightTint(c.blue)*occ;
 // project the room's virtual reflection into varnish. Finish is uneven along the grain.
 float fleck=noise(x*216,z*4)-.5f, wave=noise(x*76,z*10)-.5f;
 float scratch=(albedo.x-162.f)*.00093f+fleck*.067f+wave*.027f;
 float rough=.006f+.017f*ss(172,100,albedo.x)+.011f*(1-sun);
 float refx=c.X+(dx+scratch*.095f)*c.dis;
 float refy=2*HF-c.Y-(dy+scratch*.108f)*c.dis;
 float k=ss(.73f+rough*c.dis,.67f-rough*c.dis,fabsf(refx))*ss(-.85f-rough*c.dis,-.65f+rough*c.dis,refy);
 float su=835+1000*(c.X+(dx+scratch*.095f)*(c.dis+1.13f))/4.13f;
 float sv=394+1000*(2*HF-c.Y-(dy+scratch*.108f)*(c.dis+1.13f))/4.13f;
 V env=stillLife.at(su,sv);
 if(k>.02f){
    float rz=1.65f+1.56f*ss(.17f,1.22f,toRoom)+.75f*ss(164,110,albedo.x);
    env=(env*2+stillLife.at(su-rz*.67f,sv+rz*2.26f)+stillLife.at(su+rz*.67f,sv-rz*2.26f)+stillLife.at(su+rz*.56f,sv+rz*.94f)+stillLife.at(su-rz*.56f,sv-rz*.94f))*(1.f/6);
 }
 float scattering=ss(.75f,4.f,toRoom);
 env=mix(env,col(235,221,189),.18f+.65f*scattering);
 float reflect=sat((.641f+scratch*2.7f)*(.56f+.44f*sun));
 V reflected=mix(base*.75f,env*col(1,.95f,.90f),reflect);
 V a=mix(base,reflected,k*occ*(.40f+sun*.60f));
 float board=fract((u+1.5f)/89.5f);
 a*=.80f+.2f*ss(.002f,.021f,min(board,1.f-board));
 float l=(fract((z*2-c.Z-3.36f)/(2*stride)+.5f)-.5f)*2*stride;
 float r=sq(l*.93f)+sq(x*3.9f+scratch*2);
 a+=col(56,54,44)*((1+scratch*3.2f)*ss(.2f,1.1f,c.roomZ-(2*z-c.Z))/(1+13*r));
 a+=col(23,29,32)*(c.blue*occ*(.5f+.5f*ss(4,20,d)));
 return a;
}
inline V roomSurface(const Camera& c,float dx,float dy,float ex,float ey){
 float u=835+ex*(1000/3.f),v=394+ey*(1000/3.f);
 if(u<594.5f||u>1068.9f||v<127.5f||v>762.5f){
   return hall.at(u,v)*(.99f-.14f*ss(2.f,20.f,c.dis))*lightTint(.42f*c.blue);
 }
 float back=5.59f, far=c.dis+back-3;
 float D=far;
 if(dy>0)D=min(far,(HF-c.Y)/dy);
 if(dy<0)D=min(far,(-HC-c.Y)/dy);
 float inv=1000.f/(D-c.dis+3);
 float x=835+(c.X+dx*D)*inv,y=394+(c.Y+dy*D)*inv;
 V bgcolor=room.at(x,y);
 if(y>596){
   float q=ss(590,628,y)*ss(680,661,y);
   float feet=ss(650,669,y)*ss(674,680,y);
   V furniture=stillLife.at(x,y);
   float mask=max(ss(668,681,y),ss(648,659,y)*ss(53,63,fabsf(x-835)));
   bgcolor=mix(bgcolor,furniture,mask);
   float shadow=ss(612,647,y)*ss(694,655,y)*ss(255,178,fabsf(x-835));
   bgcolor*=1-.16f*shadow;
 }
 float light=ss(230,280,y)*ss(617,584,y)*ss(260,190,fabsf(x-834));
 float ripple=noise(x*.034f+c.t*.34f,y*.029f-c.t*.14f)-.5f;
 bgcolor*=1+.11f*light*ripple;
 return bgcolor;
}
inline V trace(const Camera& c,V dir){
 float dx=dir.x/dir.z,dy=dir.y/dir.z;
 if(c.macro){
  float u=835.5f+(c.X+dx*(1.46f-c.Z))*(1590/1.46f),v=470.f+(c.Y+dy*(1.46f-c.Z))*(1590/1.46f);
  float curtain=ss(324,303,v)*ss(100,232,u)*ss(1580,1450,u);
  curtain*=1-ss(1050,1100,u)*ss(1530,1420,u);
  curtain*=1-ss(378,402,u)*ss(522,503,u)*ss(208,230,v);
  float z=1.46f+1.41f*curtain;
  u=835.5f+(c.X+dx*(z-c.Z))*(1590/z);v=470.f+(c.Y+dy*(z-c.Z))*(1590/z);
  V a=closeBg.at(u,v);
  a*=1+.045f*curtain*(noise(u*.033f+c.t*.42f,v*.014f)-.5f);
  float glint=ss(.24f,0,fabsf(c.t-13.067f));
  a+=col(67,63,56)*(glint/(1+sq((u-493)*.41f)+sq((v-282)*.51f)));
  return a;
 }
 float ex=c.X+dx*c.dis,ey=c.Y+dy*c.dis;
 float hity=(dy>=0?HF-c.Y:-HC-c.Y)/dy;
 float hitx=(dx>=0?HW-c.X:-HW-c.X)/dx;
 if(min(hity,hitx)>=c.dis)return roomSurface(c,dx,dy,ex,ey);
 if(hitx<hity)return sideWall(c,c.Y+hitx*dy,c.Z+hitx,dx>0,hitx);
 if(dy>0)return floorboards(c,c.X+hity*dx,c.Z+hity,dx,dy,hity);
 return overhead(c,c.X+hity*dx,c.Z+hity,hity);
}
static V *frame,*bloom,*tmp;
static unsigned char *pixels;
static int BW,BH;
inline V get(const V*buf,int w,int h,float x,float y){
 x=max(0.f,min(w-1.002f,x));y=max(0.f,min(h-1.002f,y));
 int i=int(x),j=int(y);x-=i;y-=j;const V*a=buf+w*j+i;
 return mix(mix(a[0],a[1],x),mix(a[w],a[w+1],x),y);
}
void prepare(){
 BW=W/8;BH=H/8;
 frame=new V[W*H]; bloom=new V[BW*BH];tmp=new V[BW*BH];pixels=new unsigned char[3*W*H];
 hall.open("home.png");room.open("empty.png");wood.open("wood.png");chair.open("chair.png");closeBg.open("clean.png");stillLife.open("dining.png");
}
void capture(float t,int samples){
 vector<Camera> views;
 float shutter=t>12.44f&&t<12.94f?.026f:.0187f;
 for(int a=0;a<samples;a++){
    int b=(a*7)%samples;
    float theta=2.399963f*floorf(b*.5f)+(b%2)*pi;
    float radius=samples==1 ? 0 : sqrtf((floorf(b*.5f)+.5f)*2.f/samples);
    views.emplace_back(t+((a+.5f)/samples-.5f)*shutter,
      samples==1?0:(float(b)+.5f)/samples-.5f,
      samples==1?0:(float((a*3)%samples)+.5f)/samples-.5f,cosf(theta)*radius,sinf(theta)*radius);
  }
 auto cams=views.data();
 dispatch_apply(H,DISPATCH_APPLY_AUTO,^(size_t j){
  V buf[4096];V *out=frame+j*W;
  memset(out,0,W*sizeof(V));
  for(int s=0;s<samples;s++){
    const Camera&c=cams[s];
    for(int i=0;i<W;i++)buf[i]=trace(c,c.ray(i,j));
    const auto& list=c.scan[j];
    for(int k=0;k<list.n;k++){
     auto ln=list.s[k];
     for(int i=max(0,int(ceil(ln.start)));i<min(W,int(ceil(ln.finish)));i++){
       V q=ln.a+ln.b*(i-ln.start);
       if(!c.macro){
        V ray=c.ray(i,j);float dx=ray.x/ray.z,dy=ray.y/ray.z;
        float u=835+(c.X+dx*c.dis)*(1000/3.f),v=394+(c.Y+dy*c.dis)*(1000/3.f);
        if(u<594.5f||u>1068.9f||v<127.5f||v>762.5f)continue;
       }
       V a=(c.macro?chair:stillLife).at(q.x/q.z,q.y/q.z);
       if(c.macro){
          float xx=q.x/q.z,yy=q.y/q.z;
          float backLip=621.9f+.000317f*sq(xx-836);
          if(xx>=599 && xx<=1066 && yy>=backLip-.48f && yy<backLip+18){
             float local=yy-backLip;
             V lacquer=chair.at(xx,backLip+17+local*.32f);
             float shine=.95f+.21f*ss(3.8f,.1f,local)+.09f*ss(4.f,6,local);
             float join=min(fabsf(xx-830),min(fabsf(xx-712),fabsf(xx-959)));
             lacquer*=shine*(1-.39f*ss(35,19,join)*ss(13,2,local));
             a=mix(a,lacquer,ss(18,8,local)*ss(599,610,xx)*ss(1066,1054,xx));
          }
       }
       buf[i]=a;
     }
    }
    for(int i=0;i<W;i++)out[i]+=buf[i]*(c.exposure/samples);
  }
 });
 dispatch_apply(BH,DISPATCH_APPLY_AUTO,^(size_t j){
  for(int i=0;i<BW;i++){
   V sun={};
   for(int v=0;v<8;v++)for(int u=0;u<8;u++){
    V a=frame[(j*8+v)*W+i*8+u];
    sun+=a*ss(140,240,lum(a));
   }
   bloom[j*BW+i]=sun*(1.f/64);
  }
 });
 for(int pass=0;pass<2;pass++){
  int r=pass==0?3:6;
  dispatch_apply(BH,DISPATCH_APPLY_AUTO,^(size_t j){
    for(int i=0;i<BW;i++){
      V a={};for(int k=-r;k<=r;k++)a+=bloom[j*BW+max(0,min(BW-1,i+k))];tmp[j*BW+i]=a/(2*r+1.f);
    }
  });
  dispatch_apply(BH,DISPATCH_APPLY_AUTO,^(size_t j){
    for(int i=0;i<BW;i++){
      V a={};for(int k=-r;k<=r;k++)a+=tmp[max(0,min(BH-1,int(j)+k))*BW+i];bloom[j*BW+i]=a/(2*r+1.f);
    }
  });
 }
 float cold=cams[samples/2].blue;
 float crash=ss(12.68f,12.82f,t)*ss(13.10f,12.84f,t);
 unsigned seed=hash32(int(10000*t));
 dispatch_apply(H,DISPATCH_APPLY_AUTO,^(size_t j){
  for(int i=0;i<W;i++){
    float x=(i+.5f-W*.5f),y=(j+.5f-H*.5f);
    float r=(x*x+y*y)*(4.f/(W*W));
    float scale=1.f-.011f*r-.003f;
    float u=x*scale+W*.5f-.5f,v=y*scale+H*.5f-.5f;
    V a=get(frame,W,H,u,v);
    float offset=r*(.00053f+crash*.0023f);
    a.r=get(frame,W,H,u+offset*x,v+offset*y).r;
    a.b=get(frame,W,H,u-offset*x,v-offset*y).b;
    V glow=get(bloom,BW,BH,u*.125f-.44f,v*.125f-.44f);
    float vignette=1.f-(.128f+.063f*cold)*r*r;
    float l=lum(a);
    a=mix(white*l,a,.88f-.15f*cold);
    a=a*col(.984f,1.002f,1.028f);
    a+=(col(-3.f,3,9)+col(-1,2,3)*cold)*(1-ss(44,185,l));
    a+=glow*col(.09f,.069f,.051f)*(1-.76f*ss(100,225,l));
    a=(a-19.f)*1.055f+13.f;
    a*=vignette;
    unsigned n=hash32(seed+unsigned(j*W+i));
    float grain=((n&255)+int((n>>8)&255)+int((n>>16)&255)-382.5f)*(.0105f+.0023f*(1-sat(l*.004f)));
    a+=white*grain;
    for(int k=0;k<3;k++){
     float f=a[k];
     if(f>224)f=224+31.f*(1-1/(1+(f-224)/31.f));
     if(f<17)f=4+13/(1+(17-f)/13);
     pixels[(j*W+i)*3+k]=uint8_t(f+.5f);
    }
  }
 });
}
int main(int argc,char**argv){
 if(argc<4)return 2;
 W=atoi(argv[1]);H=W*9/16;prepare();
 int samples=atoi(argv[2]);
 if(!strcmp(argv[3],"movie")){
  int first=argc>4?atoi(argv[4]):0,last=argc>5?atoi(argv[5]):450;
  auto start=chrono::steady_clock::now();
  for(int f=first;f<last;f++){
   float t=(f+.5f)/30.f;
   int n=samples;
   if(t>8.2f&&t<11.03f)n=max(n,samples*2);
   if(t>12.445f&&t<12.90f)n=(t>12.58f&&t<12.803f)?samples*10:samples*3;
   capture(t,n);
   if(fwrite(pixels,1,W*H*3,stdout)!=W*H*3)return 1;
   if((f+1)%30==0)fprintf(stderr,"%d frames  %.2fsec\n",f+1,chrono::duration<double>(chrono::steady_clock::now()-start).count());
  }
 }else{
  for(int j=3;j<argc;j++){
   float time=atof(argv[j]);capture(time,samples);
   png_image im{};im.version=PNG_IMAGE_VERSION;im.width=W;im.height=H;im.format=PNG_FORMAT_RGB;
   char fn[256];snprintf(fn,sizeof(fn),"look%s.png",argv[j]);png_image_write_to_file(&im,fn,0,pixels,0,nullptr);
  }
 }
}
