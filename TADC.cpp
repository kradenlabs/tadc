#define NOMINMAX
#ifndef TADC_SERVER
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <winhttp.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <memory>
#else
constexpr int VK_RIGHT=39,VK_LEFT=37,VK_UP=38,VK_DOWN=40,VK_RETURN=13;
#endif
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <cstdint>
using namespace std;
constexpr int W=480,H=270;
constexpr float PI=3.14159265f,T=2*PI;
using C=unsigned;
const C ink=0x221736,cream=0xffefbd,gold=0xffbf28,pink=0xff4777,red=0xcf214a,blue=0x395cd8,mint=0x41efcb,violet=0x793fc4;
struct V{
 float x=0,y=0,z=0;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float k)const{return{x*k,y*k,z*k};}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 float len()const{return sqrtf(dot(*this));}
 V unit()const{return *this*(1/max(.0001f,len()));}
 V flat()const{return{x,0,z};}
};
V up{0,1,0};
V dir(float a){return{sinf(a),0,cosf(a)};}
V side(float a){return{cosf(a),0,-sinf(a)};}
V rot(V p,float a){return side(a)*p.x+up*p.y+dir(a)*p.z;}
C pixels[H*W]; float depth[H*W];
#ifndef TADC_SERVER
BITMAPINFO bmi{};
#endif
V cam,rightV,high,forwardV;
C shade(C c,float l){
 auto f=[&](int n){return min(255,int(((c>>n)&255)*l))<<n;};
 return f(16)|f(8)|f(0);
}
V view(V p){p=p-cam;return{p.dot(rightV),p.dot(high),p.dot(forwardV)};}
int portrait=-1;
float focal=253;
V project(V p){float k=1/p.z;return{roundf((portrait<0?W*.5f:float(portrait))+p.x*focal*k),roundf(H*.5f-p.y*focal*k),k};}
// Facial paint is evaluated in model space on the same closed mesh as the head.
struct Paint{
 int id=-1; V center,side,front; float w,h; bool blink;
 C inkAt(float x,float y,C base)const{
  constexpr C dark=0x251634,ivory=0xfff9e8;
  float u=abs(x);
  auto oval=[](float a,float b,float w,float h){return a*a/(w*w)+b*b/(h*h)<1;};
  auto eye=[&](float a,float b,C iris){
   float r=a*a+b*b;
   if(oval(a+.17f,b-.21f,.102f,.102f))return 0xffffffu;
   if(r<.092f)return dark;
   if(r<.29f)return iris;
   if(r<.354f)return dark;
   return base;
  };
  switch(id){
   case 0:{ // Pomni
    float a=u-.373f,b=y-.066f;
    if(oval(u-.56f,y+.343f,.137f,.081f))return 0xff918bu;
    if(u<.216f&&abs(y+.493f+1.23f*x*x)<.033f)return dark;
    if(u>.18f&&u<.62f&&abs(y-.592f+.28f*a)<.032f)return dark;
    if(blink)return abs(b)<.046f&&abs(a)<.32f?dark:base;
    if(u>.6f&&u<.811f&&abs(b-.28f-(u-.65f)*.79f)<.037f)return dark;
    if(oval(a,b,.377f,.443f)){
     if(!oval(a,b,.329f,.393f))return dark;
     float dx=a+.018f,dy=b+.027f;
     if(oval(dx+.036f,dy-.064f,.039f,.039f))return 0xffffffu;
     if(oval(dx,dy,.139f,.16f))return dx*dy>0?0xee2349:0x2148d6;
     return 0xfffdfau;
    }
    break;
   }
   case 1:{
    float a=u-.304f,b=y-.169f;
    if(abs(a)<.21f&&abs(b-.418f-.53f*a)<.04f)return dark;
    if(oval(a,b,.24f,blink?.045f:.347f)){
     if(blink||!oval(a,b,.204f,.3f)||oval(a+.046f,b,.065f,.197f))return dark;
     return 0xffda66;
    }
    float top=-.278f+.329f*x*x,bot=-.675f+.923f*x*x;
    if(y<top&&y>bot&&u<.804f){
     if(y>top-.053f||y<bot+.056f||abs(remainderf(x,.196f))<.016f)return dark;
     return 0xffdc67;
    }
    break;
   }
   case 2:{
    float a=x+.379f,b=y-.092f;
    if(oval(a,b,.32f,.344f)){
     if(abs(abs(a)-abs(b))<.04f&&abs(a)<.153f&&abs(b)<.166f)return ivory;
     return oval(a,b,.258f,.283f)?0x9053b5:0x432248;
    }
    if(oval(x-.372f,b,.16f,blink?.039f:.229f))
     return !blink&&oval(x-.343f,b-.083f,.046f,.06f)?ivory:dark;
    if(y<-.066f&&y>-.255f&&u<(y+.255f)*.78f)return 0xd52d47;
    if(u<.43f&&abs(y+.492f-.87f*x*x)<.035f)return dark;
    if(oval(u-.57f,y+.276f,.119f,.065f))return 0xfa8e84;
    break;
   }
   case 3:return eye(x,y,0x2d93e3);
   case 4:return eye(x,y,0x8c4bbf);
   case 5:{
    if(oval(u-.421f,y-.18f+(u-.421f)*.45f,.216f,.104f))return dark;
    if(u<.38f&&abs(y+.383f+x*x*1.03f)<.044f)return dark;
    break;
   }
   case 6:return eye(x,y,0x40c886);
   case 7:{
    if(oval(x+.36f,y-.61f-.45f*(x+.36f),.15f,.066f)||oval(x+.55f,y-.448f,.054f,.054f))return 0xffffff;
    if(oval(u-.684f,y-.177f,.121f,blink?.045f:.184f))return dark;
    if(u<.83f&&y<.036f&&y>-.61f+.7f*x*x){
     float tooth=abs(remainderf(x,.231f))/.1155f;
     return y<-.022f&&y>-.554f+.686f*x*x+tooth*(.62f-.65f*x*x)?ivory:dark;
    }
    break;
   }
  }
  return base;
 }
} skin;
void raster(V a,V b,V c,C col){
 a=project(a);b=project(b);c=project(c);
 int x0=max(0,int(min({a.x,b.x,c.x}))),x1=min(W-1,int(max({a.x,b.x,c.x})));
 int y0=max(0,int(min({a.y,b.y,c.y}))),y1=min(H-1,int(max({a.y,b.y,c.y})));
 if(x0>x1||y0>y1)return;
 V d=b-a,e=c-a;
 float area=d.x*e.y-d.y*e.x;if(!area)return;
 float ux=e.y/area,vx=-d.y/area;
 for(int y=y0;y<=y1;y++){
  float u=(x0-a.x)*ux-(y-a.y)*e.x/area,v=(x0-a.x)*vx+(y-a.y)*d.x/area;
  for(int x=x0;x<=x1;x++,u+=ux,v+=vx)if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f){
   float z=a.z+u*d.z+v*e.z;int i=y*W+x;
   if(z>depth[i]){C pixel=col;
    if(skin.id>=0){
     V pos=cam-skin.center+(forwardV+rightV*((x-(portrait<0?W/2:portrait))/focal)+high*((H/2-y)/focal))*(1/z);
     if(pos.dot(skin.front)>0)pixel=skin.inkAt(pos.dot(skin.side)/skin.w,pos.y/skin.h,col);
    }
    pixels[i]=pixel;depth[i]=z;}
  }
 }
}
void tri(V a,V b,V c,C col){
 V p[]={view(a),view(b),view(c)},q[5];int n=0;
 for(int i=0;i<3;i++){
  V u=p[i],v=p[(i+1)%3];bool l=u.z>.15f,r=v.z>.15f;
  if(l)q[n++]=u;
  if(l!=r)q[n++]=u+(v-u)*((.15f-u.z)/(v.z-u.z));
 }
 for(int i=2;i<n;i++)raster(q[0],q[i-1],q[i],col);
}
void quad(V a,V b,V c,V d,C col){tri(a,b,c,col);tri(a,c,d,col);}
void tube(V a,V b,float r,float s,C col,int n=8){
 V axis=(b-a).unit();if(axis.len()<.5f)return;
 V x=axis.flat().len()<.001f?V{1,0,0}:V{axis.z,0,-axis.x}.unit();
 V z={-x.z*axis.y,x.z*axis.x-x.x*axis.z,x.x*axis.y};
 V u=x;
 for(int i=1;i<=n;i++){
  V v=x*cosf(T*i/n)+z*sinf(T*i/n);
  quad(a+u*r,b+u*s,b+v*s,a+v*r,shade(col,.78f+(u+v).dot({-.10f,.14f,-.08f})));
  if(s)tri(b,b+u*s,b+v*s,col);
  if(r)tri(a,a+u*r,a+v*r,shade(col,.65f));
  u=v;
 }
}
void ball(V p,float r,C c,float h=1){
 V y=up*(r*h);
 tube(p-y,p-y*.43f,.24f*r,.91f*r,shade(c,.7f));
 tube(p-y*.43f,p+y*.43f,.91f*r,.91f*r,c);
 tube(p+y*.43f,p+y,.91f*r,.24f*r,shade(c,1.17f));
}
void box(V p,float x,float y,float z,C c,float a=0){
 V u=side(a)*(x/2),v=up*(y/2),w=dir(a)*(z/2);
 for(float k:{-1.f,1.f}){
  V m=p+u*k;quad(m-v-w,m+v-w,m+v+w,m-v+w,shade(c,k>0?.65f:.9f));
  m=p+w*k;quad(m-v-u,m+v-u,m+v+u,m-v+u,shade(c,k>0?.82f:.96f));
  m=p+v*k;quad(m-u-w,m+u-w,m+u+w,m-u+w,shade(c,k>0?1.2f:.5f));
 }
}
void star(V p,float r,float yaw,C c){
 auto point=[&](int i){return p+(side(yaw)*sinf(i*PI/5)+up*cosf(i*PI/5))*(i%2?.49f*r:r);};
 for(int i=0;i<10;i++)for(float j:{-1.f,1.f})tri(p+dir(yaw)*(.25f*r*j),point(i),point(i+1),i%2?c:shade(c,.81f));
}
void disc(V p,float r,C c,int n=12){
 for(int i=0;i<n;i++)tri(p,p+dir(T*i/n)*r,p+dir(T*(i+1)/n)*r,c);
}
const C white=0xfffafa,black=0x191324,sun=0xffcf08,ruby=0xf12038,royal=0x154ae6,plum=0x853f9e,wood=0xbc7649;
float t,yaw,pitch=.22f,face,vy,flash;
V player{0,0,-9},velocity;
bool airReady=true;float pulse=0;V pulseAt;
bool ground=true,started,paused,keys[256],hit[256],mute,flying;
const char* note="";
void say(const char*s){note=s;flash=2.3f;}
const char* names[]={"JAX","RAGATHA","KINGER","ZOOBLE","GANGLE","CAINE","BUBBLE","BLOCK","PLANK","SPRING","BALL","PYRAMID","POLE"};
const char* lines[]={"YOU BUILT THAT? LET ME TEST IT.","NEED A HAND WITH THOSE BLOCKS?","MY FORT COULD USE ANOTHER WALL.","I LIKE THE VIEW FROM THE PIPES.","COULD WE MAKE A LITTLE STAGE?","THE ENTIRE TENT IS YOURS TO REARRANGE!","I CALL THE ROUND ONES!"};
struct Motion{
 float wave=0,phase=0,speed=0,air=0,fall=0,land=0;
 void update(float distance,float dt,bool grounded,float vertical,int id){
  float actual=min(10.f,distance/dt);
  speed+=(actual-speed)*(1-expf(-dt*20));
  if(speed<.03f)speed=0;
  if(grounded&&air>.35f)land=air;
  land*=expf(-dt*13);
  air+=((grounded?0.f:1.f)-air)*(1-expf(-dt*17));
  fall+=(clamp(-vertical*.13f,-1.f,1.f)-fall)*(1-expf(-dt*12));
  // Each phase represents a full left/right cycle. Stop advancing against walls.
  float cycle=(id==0?3.9f:id==-1?2.69f:3.16f)+.31f*max(0.f,speed-5.8f);
  if(grounded)phase=fmodf(phase+distance/cycle,1.f);
 }
};
Motion motion;
float turn(float from,float to,float dt){
 return from+remainderf(to-from,T)*(1-expf(-dt*19));
}
int zone=0;
// Each performer owns a clock and a route, even while the player is elsewhere.
enum class Task { Park, Roam, ToHall, ToRoom, Home, ToCorridor, Return };
struct Routine{
 int trip=-1,slot=0,stage=-1;bool aboard=false;
 Task task=Task::Roam;
 V goal{},via{};
 float homeIn=0,wait=0,pause=0,chat=0,cooldown=0,repath=0,stuck=0;
 int partner=-1,topic=0,visits=0,rounds=0,last=-1;
 unsigned seed=0;
 bool ready=false;
 int pick(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
 void aim(V q){goal=q.flat();repath=stuck=wait=0;}
};
struct Actor{V p;float a=PI;bool follow=false;Motion walk;int zone=0;Routine mind;};
Actor cast[7];
void troupe(){
 V homes[]={{-3,0,-5},{3,0,-5},{-6,0,2},{6,0,3},{-4,0,7},{1.9f,0,1},{4,0,-1}};
 for(int i=0;i<7;i++)cast[i]={homes[i],atan2f(-homes[i].x,-9-homes[i].z)};
}
void puppet(V p,float a,int id,Motion m={}){
 float run=clamp((m.speed-5.8f)/4.2f,0.f,1.f);
 float gait=min(1.f,m.speed/3.2f)*(1-m.air);
 // Align the opposite hand with the forward foot, including toe-off.
 float stride=gait*cosf((m.phase+.145f-.025f*run)*T);
 float bounce=.009f*sinf(t*2.65f+id)-gait*(.016f+.017f*run)*cosf(2*T*m.phase-1.14f)-m.land*.069f;
 p.y+=bounce;
 // The stance foot travels back at ground speed. The other foot clears the ground.
 auto foot=[&](float k,float x,float y,float reach){
  float u=fmodf(m.phase+(k<0?.5f:0.f),1.f);
  float length=(id==0?3.9f:id==-1?2.69f:3.16f)+.31f*max(0.f,m.speed-5.8f);
  float r=reach*(1+.29f*run),contact=2*r/length;
  float swing=max(0.f,(u-contact)/(1-contact));
  // Ease through toe-off and heel strike. Keep lift low outside mid-swing.
  float arc=sinf(PI*swing);
  float z=u<contact?r-length*u:-r*cosf(PI*swing);
  float height=arc*arc*(.122f*arc*arc+.123f*run);
  float tuck=(k>0?.20f:.095f)*(1-.39f*m.fall);
  return V{k*x,y+height*gait+tuck*m.air-bounce*(1-m.air),z*gait+k*m.air*reach*(.88f-.27f*m.fall)};
 };
 // Scale from each neck joint so hair, features and accessories stay attached.
 float scale=1,neck=0;
 auto head=[&](float pivot,float factor){neck=pivot;scale=factor;};
 auto P=[&](float x,float y,float z){return p+rot({x*scale,neck+(y-neck)*scale,z*scale},a);};
 auto B=[&](float x,float y,float z,float r,C c,float h=1){ball(P(x,y,z),r*scale,c,h);};
 auto L=[&](V u,V v,float r,C c,float s=-1){tube(P(u.x,u.y,u.z),P(v.x,v.y,v.z),r*scale,(s<0?r:s)*scale,c);};
 auto X=[&](float x,float y,float z,float w,float h,float d,C c){box(P(x,y,z),w*scale,h*scale,d*scale,c,a);};
 // Sculpted rings keep facial features shallow and let the silhouette taper independently.
 auto oval=[&](float x,float y,float z,float rx,float ry,float rz,C col){
  auto point=[&](float u,float v){return P(x+rx*sinf(u)*cosf(v),y+ry*sinf(v),z+rz*cosf(u)*cosf(v));};
  for(int j=0;j<7;j++){
   float v=PI*(j/7.f-.5f),w=v+PI/7;
   for(int i=0;i<14;i++){
    float u=i*T/14,h=u+T/14;
    float light=.88f+.12f*sinf(v+.22f)+.1f*cosf(u+.48f)*cosf(v);
    quad(point(u,v),point(h,v),point(h,w),point(u,w),shade(col,light));
   }
  }
 };
 auto glove=[&](V hand,float k,C c){
  float x=hand.x,y=hand.y,z=hand.z;
  oval(x,y,z,.096f,.117f,.077f,c);
  B(x-.067f*k,y+.026f,z+.044f,.052f,c,1.22f);
  for(int j=-1;j<=1;j++)B(x+j*.054f,y-.065f+abs(j)*.016f,z+.018f,.039f,c,1.59f);
 };
 // Solve the knee in the forward plane, keeping the shoe at its planted position.
 auto leg=[&](V hip,V shoe,float radius,C cloth,float rest){
  V d=shoe-hip;
  float bend=.5f*sqrtf(max(0.f,rest*rest-d.dot(d)));
  V knee=(hip+shoe)*.5f+V{0,d.z,-d.y}.unit()*bend;
  L(hip,knee,radius,cloth,radius*.89f);
  B(knee.x,knee.y,knee.z,radius*.91f,cloth);
  L(knee,shoe,radius*.89f,cloth,radius*.78f);
 };
 auto arm=[&](float k,V shoulder,float len,float spread,float radius,C c){
  float angle=-stride*k*(.51f+.24f*run)+.049f*sinf(t*2+id)*(1-gait);
  if(k>0)angle+=m.wave*1.26f;
  float open=spread+m.wave*.27f+m.air*(.91f+.19f*m.fall);
  auto lower=[&](float theta){return V{k*sinf(open),-cosf(open)*cosf(theta),cosf(open)*sinf(theta)};};
  V elbow=shoulder+lower(angle-.18f*run)*(len*.52f);
  V hand=elbow+lower(angle+.1f+.61f*run+.3f*m.air)*(len*.48f);
  L(shoulder,elbow,radius,c);
  B(elbow.x,elbow.y,elbow.z,radius,c);
  L(elbow,hand,radius,c,radius*.82f);
  return hand;
 };
 float lift=m.air*.41f;
 float blink=fmodf(t+.51f*(id+1),4.72f)<4.59f?1.f:.16f;
 auto painted=[&](int which,float x,float y,float z,float w,float h,float d,C base){
  skin={which,P(x,y,z),side(a),dir(a),w*scale,h*scale,blink<.5f};
  oval(x,y,z,w,h,d,base);
  skin.id=-1;
 };

 if(id==-1){
  for(float k:{-1.f,1.f}){
   C c=k<0?royal:ruby,d=k<0?ruby:royal;
   V shoe=foot(k,.138f,.107f,.262f);
   leg({k*.105f,.687f,0},shoe,.052f,white,.59f);
   oval(shoe.x,shoe.y,shoe.z+.057f,.101f,.107f,.16f,c);
   B(shoe.x,shoe.y+.103f,shoe.z,.079f,sun,.5f);
   oval(k*.112f,.659f,0,.121f,.188f,.153f,d);
   V hand=arm(k,{k*.199f,1.095f,0},.439f,.304f,.048f,white);
   oval(k*.205f,1.068f,0,.108f,.127f,.118f,c);
   glove(hand,k,d);B(hand.x,hand.y+.077f,hand.z,.087f,sun,.49f);
  }
  for(int j=0;j<16;j++){
   V u=dir(a+T*j/16),v=dir(a+T*(j+1)/16);
   quad(p+up*.64f+u*.196f,p+up*.64f+v*.196f,p+up*1.19f+v*.164f,p+up*1.19f+u*.164f,shade((j/8)?royal:ruby,.83f+.15f*cosf(j*T/16)));
  }
  for(int j=0;j<12;j++)B(.195f*sinf(j*T/12),1.18f,.195f*cosf(j*T/12),.079f,sun,.67f);
  for(float y:{.79f,1.012f})B(0,y,.177f,.05f,sun);
  head(1.23f,.78f);
  C hair=0x43212a;
  oval(0,1.635f,-.069f,.45f,.422f,.37f,hair);
  painted(0,0,1.613f,.114f,.418f,.38f,.354f,0xfff7ea);
  for(int i=-3;i<=3;i++){
   float q=i*.397f;
   L({.38f*sinf(q),1.68f,-.329f*cosf(q)-.04f},{.4f*sinf(q),1.329f+.023f*abs(i),-.316f*cosf(q)-.05f},.087f,i%2?0x502731:hair,.065f);
  }
  for(float k:{-1.f,1.f}){
   oval(k*.36f,1.56f,.141f,.074f,.245f,.127f,hair);
   C c=k<0?ruby:royal,d=k<0?royal:ruby;
   // Curved cap with alternating panels and hanging bells.
   auto brim=[&](float u,float r){
    float angle=u*2.08f-.8f;
    float radius=.255f*(1-u*u)+.016f;
    return P(k*(.085f+.664f*u+radius*cosf(r)*sinf(angle)),1.99f+.144f*sinf(u*PI)-.27f*u*u*u+radius*cosf(r)*cosf(angle),radius*1.31f*sinf(r));
   };
   for(int j=0;j<12;j++)for(int i=0;i<10;i++){
    float u=j/12.f,v=(j+1)/12.f,r=i*T/10,s=r+T/10;
    quad(brim(u,r),brim(v,r),brim(v,s),brim(u,s),shade(j<4||j>=9?c:d,.83f+.16f*cosf(r)));
   }
   B(k*.749f,1.677f,0,.094f,sun);B(k*.73f,1.71f,.075f,.018f,cream);
  }
  oval(0,1.95f,0,.424f,.202f,.356f,royal);
  L({0,1.834f,0},{0,1.919f,0},.457f,sun,.439f);
 }else if(id==0){ // Jax
  C suit=0xf17fbc;
  for(float k:{-1.f,1.f}){
   V shoe=foot(k,.158f,.102f,.44f);
   leg({k*.104f,1.408f,0},shoe,.092f,suit,1.326f);
   oval(shoe.x,shoe.y,shoe.z+.074f,.118f,.104f,.196f,plum);
   L(shoe+V{0,.047f,0},shoe+V{0,.157f,0},.108f,suit,.094f);
   glove(arm(k,{k*.133f,2,0},.703f,.244f,.052f,plum),k,sun);
   head(2.06f,.79f);
   L({k*.14f,2.55f,0},{k*.28f,3.45f,.01f},.089f,plum,.074f);B(k*.28f,3.45f,0,.078f,plum);scale=1;
  }
  L({0,1.26f,0},{0,2.065f,0},.163f,plum,.127f);
  L({0,1.21f,0},{0,1.8f,0},.191f,suit,.163f);
  for(float k:{-1.f,1.f}){X(k*.091f,1.92f,0,.056f,.31f,.233f,suit);B(k*.091f,1.764f,.144f,.034f,sun);}
  head(2.06f,.79f);
  painted(1,0,2.38f,0,.411f,.329f,.344f,plum);
  for(float k:{-1.f,1.f})L({k*.149f,2.63f,.082f},{k*.28f,3.409f,.086f},.032f,0x532567);
 }else if(id==1){ // Ragatha
  C dress=0x966cb5;
  for(float k:{-1.f,1.f}){
   V shoe=foot(k,.148f,.112f,.32f);
   leg({k*.137f,.88f,0},shoe,.071f,cream,.784f);
   oval(shoe.x,shoe.y,shoe.z+.05f,.112f,.112f,.177f,0x422539);
   V hand=arm(k,{k*.219f,1.718f,0},.658f,.386f,.061f,cream);
   B(k*.246f,1.668f,0,.132f,dress);glove(hand,k,cream);
   B(.119f*k,1.774f,.169f,.096f,white,.52f);
  }
  L({0,.48f,0},{0,1.32f,0},.471f,dress,.172f);L({0,1.29f,0},{0,1.84f,0},.183f,dress,.225f);
  L({0,.455f,0},{0,.52f,0},.475f,0xc3a2d9,.46f);
  X(.153f,.777f,.346f,.127f,.177f,.072f,0x543a76);
  X(-.199f,.657f,-.356f,.177f,.184f,.068f,0x543a76);
  for(int i=0;i<3;i++)B(0,1.65f-i*.124f,.214f,.028f,0x4b3566);
  head(1.81f,.81f);
  painted(2,0,2.133f,0,.383f,.354f,.34f,0xffdfb2);
  for(int i=-8;i<=8;i++){
   float q=i*.248f;C yarn=i%2?0xb51937:0xd9233c;
   L({.28f*sinf(q),2.38f,-.236f*cosf(q)},{.489f*sinf(q),1.93f,-.326f*cosf(q)},.106f,yarn,.084f);
   B(.489f*sinf(q),1.93f,-.326f*cosf(q),.084f,yarn);
  }
  oval(0,2.388f,-.021f,.366f,.133f,.318f,0xca1935);
  for(float k:{-1.f,1.f}){
   L({0,2.469f,.179f},{k*.203f,2.56f,.191f},.059f,0x6c418e,.12f);
   L({k*.023f,2.45f,.246f},{k*.289f,2.295f,.184f},.078f,0xce1c38,.055f);
  }
  B(0,2.502f,.226f,.081f,violet);
 }else if(id==2){ // Kinger
  L({0,.035f,0},{0,2.15f,0},.397f,0x552670,.227f);
  for(float k:{-1.f,1.f}){
   L({k*.24f,.08f,.315f},{k*.106f,2.11f,.209f},.051f,white);
   glove({k*.496f,1.43f+k*stride*.105f+lift,.19f-k*stride*.12f},k,white);
  }
  L({0,1.93f,0},{0,2.27f,0},.22f,white,.428f);
  L({0,.035f,0},{0,.138f,0},.416f,white,.395f);
  for(int j=0;j<12;j++)B(.346f*sinf(j*T/12),2.209f,.346f*cosf(j*T/12),.105f,white);
  head(2.19f,.83f);
  L({0,2.16f,0},{0,2.68f,0},.21f,wood,.255f);
  L({0,2.42f,0},{0,2.49f,0},.283f,0x945332);
  L({0,2.83f,0},{0,2.89f,0},.31f,0xe39b5e);
  B(0,2.71f,0,.312f,wood);L({0,2.91f,0},{0,3,0},.245f,wood);
  X(0,3.15f,0,.109f,.4f,.124f,wood);X(0,3.19f,0,.325f,.113f,.125f,wood);
  for(float k:{-1.f,1.f})painted(3,k*.232f,2.69f+k*.085f,.199f,.162f,.166f,.155f,white);
 }else if(id==3){ // Zooble
  V boot=foot(1,.286f,.108f,.369f),claw=foot(-1,.267f,.235f,.349f);
  leg({.114f,1.135f,0},boot,.061f,0x733999,1.046f);
  oval(boot.x,boot.y,boot.z+.065f,.136f,.1f,.217f,0x59298b);
  L({-.116f,1.14f,0},claw+up*.122f,.051f,0xf7a819);
  B(claw.x,claw.y+.146f,claw.z,.116f,0xff4926);
  for(float k:{-1.f,1.f}){
   V joint=claw+V{k*.145f,0,.022f};
   L(claw+up*.135f,joint,.082f,ruby,.092f);
   L(joint,claw+V{k*.083f,-.223f,.106f},.091f,0xc91839,.025f);
  }
  oval(0,1.324f,0,.257f,.458f,.205f,0xff9320);
  L({0,1.69f,0},{.023f,2.032f,0},.062f,0x72374b);
  for(int j=0;j<4;j++)B(.124f,1.064f+j*.105f,.153f,.043f,j%2?ruby:mint);
  for(float k:{-1.f,1.f}){
   oval(.016f,1.493f,k*.178f,.157f,.143f,.051f,0x257979);
   oval(.016f,1.493f,k*.215f,.125f,.105f,.035f,0x43edc2);
  }
  // Flexible segmented arm and the opposite ball-and-socket wrist.
  auto curl=[&](float u){return V{.206f+.57f*u,1.495f+.21f*sinf(u*PI)-.189f*u+lift*u+.19f*m.wave*u,-stride*u*.29f};};
  for(int j=0;j<12;j++)L(curl(j/12.f),curl((j+1)/12.f),.061f,j%2?0xff9487:0xffdbbe);
  V tip=curl(1);
  B(tip.x,tip.y,tip.z,.099f,0x95499a);
  for(float k:{-1.f,1.f})L(tip,tip+V{k*.092f,-.135f,.046f},.052f,0xffbd32,.027f);
  V wrist=arm(-1,{-.187f,1.443f,0},.576f,.53f,.054f,0x75c933);
  B(wrist.x,wrist.y,wrist.z,.114f,0x942485);
  for(int j=-1;j<=1;j++)L(wrist,wrist+V{j*.083f,-.174f,.053f},.047f,0xad4fc5,.023f);
  head(1.91f,.81f);
  V corners[]={{.46f,2.617f,0},{.42f,1.896f,0},{-.597f,2.268f,0}};
  auto panelPoint=[&](int i,float z){return P(corners[i].x,corners[i].y,z);};
  for(int j=0;j<3;j++){
   int k=(j+1)%3;
   quad(panelPoint(j,.128f),panelPoint(k,.128f),panelPoint(k,-.128f),panelPoint(j,-.128f),j==2?0xff73b6:0xb61776);
   for(float sign:{-1.f,1.f})tri(panelPoint(j,.128f*sign),panelPoint(k,.128f*sign),P(.054f,2.265f,.18f*sign),j==2?0xff4ba4:0xe82491);
  }
  for(float z:{-.147f,.147f}){
   L({-.494f,2.26f,0},{-.494f,2.26f,z},.176f,sun);
   auto spiral=[&](float u){return V{-.494f+.132f*u*sinf(13*u),2.26f+.132f*u*cosf(13*u),z*1.1f};};
   for(int j=0;j<21;j++)L(spiral(j/21.f),spiral((j+1)/21.f),.016f,0xcc5b28);
  }
  B(.459f,2.269f,0,.127f,royal);
  auto antenna=[&](float u){return V{.232f+.148f*u,2.476f+.438f*u,.046f*u*stride};};
  for(int j=0;j<6;j++)L(antenna(j/6.f),antenna((j+1)/6.f),.049f,j%2?black:white);
  for(int j=-2;j<=2;j++)X(.378f+j*.082f,2.918f-j*.023f,0,.087f,.081f,.092f,j%2?white:black);
  V bolt[]={{-.205f,2.38f,0},{-.32f,2.634f,0},{-.103f,2.567f,0},{-.26f,2.849f,0}};
  for(int j=0;j<3;j++)L(bolt[j],bolt[j+1],.043f,mint);
  painted(4,.252f,2.24f,.155f,.124f,.144f,.093f,white);
  painted(6,-.089f,2.303f,.165f,.1f,.109f,.084f,white);
  L({.123f,2.313f,.247f},{.379f,2.368f,.218f},.019f,black);
  L({-.19f,2.355f,.24f},{.018f,2.402f,.238f},.017f,black);
 }else if(id==4){ // Gangle
  for(float k:{-1.f,1.f}){
   leg({k*.114f,.994f,0},foot(k,.205f,.038f,.353f),.036f,red,.99f);
   arm(k,{k*.164f,1.655f,0},.764f,.351f,.034f,red);
  }
  auto coil=[](float i){return V{.163f*cosf(i),.88f+i*.046f,.145f*sinf(i)};};
  for(int i=0;i<32;i++)L(coil(i*.61f),coil((i+1)*.61f),.046f,red);
  head(1.766f,.82f);
  auto mask=[&](float u,float v){
   return P(.386f*u*(1-.47f*v*v),2.423f-.67f*v+.091f*u*u*v,.209f-.162f*u*u-.063f*v*v);
  };
  V thick=dir(a)*(.089f*scale);
  for(int i=-6;i<6;i++)for(int j=0;j<5;j++){
   float x=i/6.f,y=j/5.f;
   V A=mask(x,y),B=mask(x+1/6.f,y),D=mask(x,y+.2f),E=mask(x+1/6.f,y+.2f);
   skin={5,P(0,2.095f,0),side(a),dir(a),.386f*scale,.34f*scale,false};
   quad(A,B,E,D,shade(white,1-.16f*x*x-.065f*y));
   skin.id=-1;
   quad(A-thick,B-thick,E-thick,D-thick,0xe2d7eb);
   auto rim=[&](V u,V v){quad(u,v,v-thick,u-thick,0xb6a5bd);};
   if(i==-6)rim(A,D);
   if(i==5)rim(B,E);
   if(j==0)rim(A,B);
   if(j==4)rim(D,E);
  }
 }else if(id==5){ // Caine
  p.y+=.206f+.055f*sinf(t*2);
  for(float k:{-1.f,1.f}){
   V toe={k*.12f,.109f+.044f*stride*k,.16f*stride*k-.22f*m.air};
   leg({k*.104f,1.01f,0},toe,.071f,black,.934f);
   B(toe.x,toe.y,toe.z,.105f,black,.65f);
   V hand={k*.493f,1.25f+k*.22f+lift*.49f,.069f-k*stride*.113f};
   L({k*.168f,1.552f,0},hand,.092f,red,.061f);
   glove(hand,k,white);
   if(k>0){L(hand-up*1.14f,hand+up*.424f,.029f,black);ball(p+rot(hand+up*.45f,a),.075f,sun);}
  }
  L({0,.89f,0},{0,1.654f,0},.166f,red,.234f);
  tri(P(-.137f,1.654f,.218f),P(.137f,1.654f,.218f),P(0,1.14f,.209f),white);
  for(float k:{-1.f,1.f})B(k*.074f,1.6f,.243f,.078f,black,.64f);
  head(1.66f,.79f);
  B(0,2.067f,-.071f,.368f,black,1.144f);
  for(float k:{-1.f,1.f}){
   oval(0,2.082f+k*.332f,0,.49f,.106f,.438f,0xc01d38);
   for(int i=-4;i<=4;i++)box(P(.41f*sinf(.36f*i),2.082f+k*.252f,.407f*cosf(.36f*i)),.141f*scale,.169f*scale,.097f*scale,white,a+.36f*i);
   painted(k<0?6:3,k*.148f,2.08f,.313f,.154f,.159f,.149f,white);
  }
  L({0,2.491f,0},{0,2.56f,0},.537f,black);L({0,2.55f,0},{0,3.067f,0},.263f,black,.346f);
  L({0,2.55f,0},{0,2.68f,0},.305f,red);
 }else{ // Bubble
  p.y+=.075f*sinf(t*2)+.028f*stride;
  head(2.12f,.89f);
  painted(7,0,2.12f,0,.548f,.548f,.548f,0xd3eff8);
 }
}
const C palette[]={0xfc3033,0xffbd0c,0x1bb547,0x1869ff,0xb337e9,0xff6597,0x18ddd9,0xfff9e0};
struct Prop{int type,color;V p;int zone=0;};
vector<Prop> props;
struct Toss{V p,v;C c;int zone=0;};
vector<Toss> balls;
const char* saveFile="TADC.save";
int choice=7,colorIndex=0,nearest=-1;
bool build=false;
float heightOf(int type){return type==8?.34f:type==9?.23f:type==12?4.f:1.5f;}
float radiusOf(int type){return type==8?1.55f:type==12?.24f:.75f;}
void prop(Prop o){
 V p=o.p;C c=palette[o.color];
 switch(o.type){
 case 7:box(p+up*.75f,1.5f,1.5f,1.5f,c);break;
 case 8:box(p+up*.17f,3.1f,.34f,3.1f,c);break;
 case 9:tube(p,p+up*.21f,.8f,.8f,c);disc(p+up*.22f,.614f,black);disc(p+up*.23f,.41f,mint);break;
 case 10:ball(p+up*.75f,.75f,c);break;
 case 11:tube(p,p+up*1.5f,.91f,0,c,4);break;
 case 12:tube(p,p+up*4,.24f,.24f,c);break;
 }
}
// Zone 0 is the tent and lawn, 1 the corridor, and 2..9 the private rooms.
constexpr float tentRadius=32.f, extra=tentRadius-20.f, lawnRadius=115.f;
constexpr float balcony=tentRadius-4.f;
const V podiums[]={{17,2.85f,-9},{21,5.56f,-7},{25,8,-5},{-17,2.85f,-9},{-21,5.56f,-7},{-25,8,-5}};
const float podiumRadius=1.83f;
const float hallW=4.8f,hallL=17.f,roomW=6.4f,roomL=6.5f;
float limitX(){return zone==1?hallW:roomW;}
float limitZ(){return zone==1?hallL:roomL;}
V doorPos(int n){return {(n%2?1.f:-1.f)*(hallW-.2f),0,-10.5f+7*(n/2)};}
bool effects[8]{};
int portal(){
 if(player.y>2.7f)return -1;
 if(!zone&&player.flat().len()>=tentRadius)return -1;
 if(zone==0)return (player.flat()-V{0,0,extra+18.7f}).len()<2.8f?1:-1;
 if(zone>=2)return (player.flat()-V{0,0,-roomL}).len()<2.8f?1:-1;
 if(abs(player.x)<2.1f&&abs(player.z)>hallL-2.4f)return 0;
 for(int i=0;i<8;i++)if((player.flat()-doorPos(i)).len()<2.55f)return i+2;
 return -1;
}
struct Furniture{float x,z,w,d,h;};
const Furniture fittings[]={{-3.83f,2.64f,2.86f,4.32f,.91f},{4.38f,3.3f,2.5f,1.55f,1.19f},{5.84f,-1.51f,.94f,3.f,3.68f}};
bool over(V p,Furniture f){return abs(p.x-f.x)<f.w*.5f&&abs(p.z-f.z)<f.d*.5f;}
void keepInside(V& p,float margin){
 p.x=clamp(p.x,-limitX()+margin,limitX()-margin);
 p.z=clamp(p.z,-limitZ()+margin,limitZ()-margin);
}
void bump(V &p,Furniture f){
 float u=p.x-f.x,v=p.z-f.z;
 float dx=f.w*.5f+.15f-abs(u),dz=f.d*.5f+.15f-abs(v);
 if(dx<=0||dz<=0)return;
 if(dx<dz)p.x+=copysignf(dx,u);else p.z+=copysignf(dz,v);
}
const C accents[]={0xf3394f,0xa659c6,0xd85080,0x8951c8,0xf98827,0xcf2046,0xbc1528,0x55dff5};
void wallDoor(V p,float a,int id){
 V out=dir(a),across=side(a);
 auto at=[&](float x,float y,float z){return p+across*x+up*y+out*z;};
 auto slab=[&](float x,float y,float z,float w,float h,float d,C c){box(at(x,y,z),w,h,d,c,a);};
 auto coin=[&](float x,float y,float z,float r,C c){tube(at(x,y,z),at(x,y,z+.048f),r,r,c,16);};
 slab(0,2,0,2.84f,4.02f,.21f,0x38192a);
 slab(0,1.91f,.112f,2.54f,3.82f,.12f,0x74312a);
 slab(0,2.52f,.19f,2.21f,2.21f,.06f,0x532225);
 for(int j=-2;j<=2;j++)slab(j*.42f,.71f,.19f,.386f,1.02f,.056f,0x592121);
 ball(at(.927f,1.49f,.335f),.134f,gold);
 coin(0,2.53f,.218f,1.02f,0xb6763c);
 coin(0,2.53f,.273f,.94f,0x38192a);
 coin(0,2.53f,.327f,.87f,0xffdeb0);
 if(id<0){star(at(0,2.53f,.445f),.74f,a,ruby);return;}
 // Miniature relief portraits on the door plaques.
 auto dot=[&](float x,float y,float r,C c){coin(x,2.53f+y,.506f,r,c);};
 C base[]={white,plum,cream,wood,0xf45aaf,white,black,0x98e7ff};
 if(id==4)tri(at(-.59f,2,.42f),at(-.51f,3.12f,.42f),at(.74f,2.58f,.42f),base[id]);
 else coin(0,2.49f,.406f,id==1?.413f:.58f,base[id]);
 for(float k:{-1.f,1.f}){
  if(id==0){
   slab(.238f*k,2.97f,.535f,.5f,.34f,.09f,k>0?ruby:royal);
   tube(at(.32f*k,3.07f,.55f),at(.685f*k,2.69f,.55f),.164f,.026f,k>0?royal:ruby);
   ball(at(.681f*k,2.682f,.546f),.093f,sun);
  }
  if(id==1)slab(.17f*k,3.01f,.451f,.126f,.62f,.096f,plum);
  if(id==2){dot(.49f*k,.17f,.18f,red);dot(.22f*k,.439f,.196f,red);}
  if(id==3)slab(0,3.1f,.46f,k>0?.135f:.368f,k>0?.411f:.102f,.07f,wood);
  if(id==6)slab(0,2.53f+.26f*k,.516f,.98f,.184f,.095f,white);
  float x=.205f*k,y=id==3?.128f*k:0;
  dot(x,y,id==7?.098f:.16f,id==7||id==5?black:id==1?sun:white);
  if(id!=7&&id!=5)coin(x,2.53f+y,.564f,.086f,(id==2&&k>0)?plum:id==0?royal:black);
 }
 if(id==0)slab(0,2.82f,.594f,1.01f,.07f,.05f,sun);
 if(id==6){slab(0,2.924f,.55f,1.05f,.08f,.06f,black);slab(0,3.11f,.515f,.59f,.379f,.066f,black);}
 if(id!=6&&id!=4)slab(0,2.26f,.538f,id==1?.56f:.27f,id==1?.12f:.05f,.036f,id==1?sun:black);
}
void painting(V p,float a,int seed){
 V n=dir(a),u=side(a);
 auto xy=[&](float x,float y,float z){return p+u*x+up*y+n*z;};
 box(p,2.43f,3.59f,.19f,0xc38957,a);
 box(p+n*.106f,2.21f,3.37f,.08f,cream,a);
 box(p+n*.173f,2.04f,3.18f,.073f,seed%2?0x0b547d:0x371e6c,a);
 for(int j=0;j<4;j++){
  float h=.67f*sinf(seed+j*3.8f);
  tri(xy(-1,-1.55f,.23f+j*.012f),xy(1,-1.55f,.23f+j*.012f),xy(.78f*cosf(seed+j*2.3f),h,.23f+j*.012f),palette[(seed+j)%7]);
 }
 for(int j=0;j<3;j++)star(xy(.61f*cosf(seed+j*4),.96f+.31f*sinf(j*3.9f+seed),.324f),.21f+j*.04f,a,palette[(seed+j+1)%8]);
}
void hallway(){
 box({0,-.126f,0},9.64f,.25f,34.2f,0xb63342);
 box({0,9,0},9.64f,.24f,34.2f,0xc87536);
 for(float k:{-1.f,1.f}){
  box({0,4.44f,k*17.1f},9.8f,8.98f,.21f,0xc8516b);
  wallDoor({0,0,k*16.82f},k>0?PI:0,-1);
  box({k*4.9f,4.45f,0},.21f,8.96f,34,0xe07191);
  box({k*4.35f,.002f,0},.91f,.023f,34,0xe39957);
  box({k*4.64f,8.43f,0},.36f,.82f,34,0xb53248);
  for(int j=-8;j<=8;j++){
   box({k*4.739f,4.43f,j*2.06f},.163f,8.87f,.261f,0xb52843);
   box({k*4.647f,4.43f,j*2.06f+.156f},.058f,8.87f,.055f,0xffac63);
  }
  for(int j=0;j<5;j++){
   float z=-14.f+j*7;
   painting({k*4.51f,3.2f+1.06f*sinf(2*j+k),z},-k*PI/2,2*j+(k>0));
   if(j<4)painting({k*4.51f,6.1f,z+3.5f},-k*PI/2,2*j+3+(k<0));
  }
 }
 for(int i=0;i<8;i++)wallDoor(doorPos(i),i%2?-PI/2:PI/2,i);
 for(int i=-5;i<=5;i++){
  V p{0,7.77f,3.f*i};
  tube(p,p+up*1.17f,.052f,.052f,0x562639);tube(p-up*.145f,p,.72f,.83f,0x8b2819,12);
  tube(p-up*.485f,p-up*.155f,.57f,.731f,0xfffcee,12);
  ball(p-up*.454f,.616f,0xfffef4,.3f);
  disc(p.flat()+up*.021f,1.49f,0xbf3b48,20);
 }
}
const char* activities[]={"STAR MOBILE","ARCADE LIGHTS","WIND THE MUSIC BOX","PILLOW FORT","SPIN THE SCULPTURE","CHANGE THE MASK","RAISE THE CURTAIN","BUBBLE MACHINE"};
void bedroom(int i){
 bool on=effects[i];
 const C walls[]={0x38508e,0x804d91,0xe38c86,0x453770,0x3f938b,0xb05362,0x762035,0x2d8ac0};
 const C secondary[]={royal,0xf38dbb,0xa771c7,0xcc9847,0x763ab2,0xf5bf9b,0xffc34a,0xbffcff};
 C c=accents[i],b=secondary[i],wall=walls[i];
 C timber=i==7?0x88d6d9:i==2?0xb05743:0x5e2e3a;
 for(int j=0;j<16;j++)
  box({-6+j*.8f,-.082f,0},.8f,.16f,13,shade(i==7?0x4dbdcd:0xac6552,j%2?.97f:.88f));
 box({0,7.11f,0},13,.22f,13,shade(wall,.75f));
 for(float k:{-1.f,1.f}){
  box({0,3.5f,k*6.61f},13,7,.22f,wall);
  box({k*6.51f,3.5f,0},.22f,7,13,wall);
  for(float h:{.22f,1.29f,6.65f}){
   box({0,h,6.42f*k},12.85f,.17f,.13f,h==1.29f?gold:timber);
   box({6.32f*k,h,0},.13f,.17f,13,h==1.29f?gold:timber);
  }
  for(int j=-5;j<=5;j++){
   box({j*1.16f,3.91f,k*6.474f},.092f,5.1f,.07f,shade(wall,1.22f));
   box({k*6.37f,3.91f,j*1.16f},.07f,5.1f,.092f,shade(wall,1.22f));
  }
 }
 wallDoor({0,0,-6.21f},0,-1);
 painting({-6.21f,3.54f,-2.3f},PI/2,i);
 // Window bays, shades and keepsakes are colored to match the occupant.
 for(float k:{-1.f,1.f}){
  float x=k*4.17f;
  box({x,3.9f,6.275f},2.63f,2.92f,.19f,timber);
  box({x,3.9f,6.148f},2.37f,2.68f,.112f,i==7?0x0967a8:0x312567);
  for(int j=0;j<7;j++){
   V q{x+.915f*sinf(j*2.3f),3.88f+1.09f*cosf(j*1.44f),6.037f};
   if(i==7)ball(q,.094f,mint);else star(q,.109f,0,j%2?cream:gold);
  }
  box({x,3.9f,6.013f},.085f,2.77f,.094f,timber);
  box({x,3.9f,6.013f},2.4f,.082f,.094f,timber);
  box({x,2.408f,6.013f},2.87f,.133f,.46f,timber);
  for(int j=0;j<7;j++)ball({x+(j-3)*.4f,5.328f,6.027f},.287f,j%2?c:b,1.27f);
 }
 // The bed, writing desk and bookcase have matching collision volumes.
 box({-3.83f,.344f,2.64f},2.86f,.61f,4.32f,timber);
 box({-3.83f,.758f,2.64f},2.8f,.3f,4.23f,cream);
 box({-3.83f,.827f,1.92f},2.84f,.218f,2.94f,b);
 box({-3.83f,1.083f,4.02f},1.93f,.317f,.89f,white);
 box({-3.83f,1.13f,4.69f},2.91f,2.18f,.21f,timber);
 for(int j=0;j<5;j++)box({-4.95f+j*.56f,.954f,1.93f},.54f,.059f,2.88f,j%2?c:b);
 for(float k:{-1.f,1.f}){
  V p{-3.83f+k*1.41f,0,4.7f};
  tube(p,p+up*2.56f,.14f,.14f,timber);ball(p+up*2.56f,.175f,gold);
  for(float l:{-1.f,1.f})box({4.38f+k*1.03f,.55f,3.3f+l*.55f},.17f,1.1f,.17f,timber);
 }
 box({4.38f,1.08f,3.3f},2.5f,.22f,1.55f,timber);
 box({5.84f,1.84f,-1.51f},.94f,3.68f,3,timber);
 for(int j=0;j<4;j++){
  box({5.34f,.54f+.83f*j,-1.51f},.08f,.715f,2.78f,ink);
  for(int m=0;m<8;m++){
   float h=.35f+.25f*abs(sinf(m*7+j));
   box({5.31f,.193f+j*.83f+h/2,-2.68f+m*.31f},.27f,h,.235f,palette[(i+m+j)%7]);
  }
 }
 disc({0,.019f,-.32f},2.69f,c,24);disc({0,.032f,-.32f},2.5f,cream,24);disc({0,.043f,-.32f},2.36f,b,24);
 for(int j=0;j<16;j++)disc(dir(j*T/16)*2.1f+V{0,.055f,-.32f},.106f,gold);
 V desk{4.37f,1.2f,3.32f};
 auto frame=[&](V p,float r,C col){tube(p,p-V{0,0,.086f},r,r,col,24);};
 auto drape=[&](float opening){
  for(float k:{-1.f,1.f})for(int j=0;j<6;j++)
   box({k*(opening+j*.32f),3.49f,6.01f-.08f*(j%2)},.37f,5.53f,.23f,j%2?0xbb1232:0x8c1135);
 };
 V back{0,3.45f,6.14f};
 if(i==0){
  for(int j=0;j<16;j++){
   float a=T*j/16;
   tri(back,back+V{3*sinf(a),3*cosf(a),0},back+V{3*sinf(a+T/16),3*cosf(a+T/16),0},j%2?c:b);
  }
  frame(back-V{0,0,.15f},1.23f,gold);star(back-V{0,0,.41f},1.08f,0,cream);
  for(int j=0;j<8;j++){
   V p=dir(j*T/8+(on?t:0))*2.3f+up*(4.47f+.54f*sinf(j*2.4f));
   tube(p,up*6.88f,.02f,.02f,gold);star(p,.38f,on?t*2:0,j%2?gold:cream);
  }
  box(desk+up*.36f,.75f,.72f,.75f,ruby);star(desk+V{0,.37f,-.45f},.31f,0,sun);
 }else if(i==1){
  for(int j=0;j<5;j++){
   V p{-3.8f+j*.34f,.97f,1.33f+.45f*(j%2)};
   tube(p,p+up*.25f,.24f,.24f,0x483368);
   tube(p+up*.25f,p+up*.39f,.25f,.25f,0xf8d842);
  }
  for(int j=-1;j<=1;j++){
   V p{j*1.9f,0,5.79f};C color=palette[(j+4+(on?int(t*5):0))%7];
   box(p+up*1.68f,1.74f,3.36f,1.12f,color);
   box(p+V{0,2.23f,-.59f},1.5f,1.42f,.11f,ink);
   for(int n=0;n<6;n++)box(p+V{-.54f+.21f*n,2.23f+.33f*sinf(n+(on?t*5:0)),-.67f},.18f,.19f,.05f,n%2?pink:mint);
   box(p+V{0,1.34f,-.76f},1.7f,.2f,.59f,black);
   ball(p+V{-.44f,1.55f,-.83f},.13f,ruby);
   ball(p+V{.44f,1.44f,-.83f},.125f,sun,.46f);
  }
  for(int j=0;j<4;j++)box(desk+V{.12f*j,.078f+.16f*j,0},1.09f,.145f,.72f,palette[j],j*.19f);
 }else if(i==2){
  for(int j=-2;j<=2;j++)for(int k=0;k<4;k++){
   V p{j*1.05f,1.45f+1.09f*k,6.23f};box(p,1.03f,1.06f,.11f,palette[(j+k+4)%7]);
   frame(p-V{0,0,.09f},.235f,cream);
   for(float s:{-.084f,.084f})ball(p+V{s,0,-.19f},.041f,ink);
  }
  for(int j=0;j<3;j++)ball(desk+V{-.67f,.25f+j*.31f,0},.254f,palette[j+3]);
  box(desk+V{.39f,.224f,0},.82f,.45f,.82f,pink);
  star(desk+V{.39f,.851f,0},.389f,on?t*3:0,gold);
  if(on)for(int j=0;j<6;j++)star(desk+V{.7f*sinf(j+t),1+fmodf(j+t,2.7f),0},.145f,t,pink);
 }else if(i==3){
  for(int j=-3;j<=3;j++)for(int k=0;k<7;k++)box({j*.69f,.064f,k*.69f-2.35f},.69f,.023f,.69f,(j+k)%2?ink:cream);
  for(float k:{-1.f,1.f}){
   V p{k*1.86f,0,5.12f};
   tube(p,p+up*2.5f,.72f,.556f,k>0?cream:ink);
   for(int j=0;j<8;j++)box(p+up*2.71f+dir(T*j/8)*.52f,.26f,.46f,.26f,k>0?cream:ink);
  }
  for(int j=0;j<(on?7:2);j++)box({0,.28f+j*.51f,5.31f},2.69f,.53f,1.29f,j%2?cream:b,.063f*j);
  star(back-V{0,0,.41f},.816f,0,sun);
  tube(desk,desk+up*.69f,.33f,.134f,cream);ball(desk+up*.81f,.234f,cream);
 }else if(i==4){
  for(int j=0;j<11;j++){
   float a=j*2.4f+(on?t*1.67f:0);V p{1.81f*sinf(a),.72f+j*.419f,4.84f+.65f*cosf(a)};
   tube({0,p.y,4.84f},p,.063f,.063f,sun);
   if(j%2)box(p,.761f,.76f,.76f,palette[j%7],a);else ball(p,.462f,palette[j%7]);
  }
  tube({0,0,4.84f},{0,5.08f,4.84f},.098f,.098f,ink);
  for(int j=0;j<4;j++)tube(desk+V{j*.42f-.62f,0,0},desk+V{j*.42f-.62f,.73f,0},.234f,0,palette[j],4);
 }else if(i==5){
  box(back,5.15f,4.84f,.18f,ink);drape(2.04f);
  frame(back-V{0,0,.25f},1.54f,white);
  for(float k:{-1.f,1.f})ball(back+V{k*.59f,.344f,-.408f},.202f,black,1.51f);
  for(int j=-5;j<=5;j++)ball(back+V{j*.15f,-.65f+(on?1.f:-1.f)*(j*j*.015f),-.406f},.091f,black);
  for(int j=0;j<5;j++){
   V page{3.04f+j*.421f,1.21f,2.01f};
   box({page.x,.049f,page.z-.54f*j},.74f,.052f,.962f,white,.25f*j);
   disc({page.x,.088f,page.z-.54f*j},.195f,j%2?red:black);
  }
  for(int j=0;j<28;j++)ball(desk+V{.369f*cosf(j),.094f+j*.036f,.369f*sinf(j)},.137f,red);
 }else if(i==6){
  box(back,5.38f,5.16f,.22f,ink);
  for(int j=0;j<16;j++)ball(back+V{2.11f*sinf(j*T/16),2.11f*cosf(j*T/16),-.184f},.134f,cream);
  star(back-V{0,0,.437f},1.49f,t*.62f,gold);drape(on?2.3f:.16f);
  tube(desk,desk+up*.13f,.79f,.79f,ink);tube(desk,desk+up*1.06f,.41f,.504f,ink);tube(desk+up*.13f,desk+up*.353f,.45f,.45f,ruby);
 }else{
  frame(back,2.45f,gold);frame(back-V{0,0,.107f},2.25f,royal);
  for(int j=0;j<(on?36:9);j++){
   V p{4.94f*sinf(3.7f*j),.6f+fmodf(j*1.37f+(on?t:0),5.63f),3.23f+1.56f*cosf(j)};
   ball(p,.321f,mint);ball(p+V{.101f,.128f,-.24f},.06f,white);
  }
  tube(desk,desk+up*.912f,.56f,.29f,royal);
 }
}
void mainArch(){
 // The rear concourse and striped canopy mark the way to the hall.
 for(float k:{-1.f,1.f}){
  box({k*2.36f,2.19f,extra+17.93f},.76f,4.38f,1.06f,royal);
  box({k*2.36f,.32f,extra+17.93f},.99f,.64f,1.21f,red);
  box({k*2.36f,4.44f,extra+17.93f},1.13f,.38f,1.22f,gold);
  for(int j=0;j<6;j++)ball({k*2.36f,.87f+j*.56f,extra+17.363f},.115f,cream);
 }
 for(int i=-6;i<6;i++){
  float x=i*.48f;
  tri({x,4.63f,extra+17.23f},{x+.48f,4.63f,extra+17.23f},{0,6.31f,extra+18.1f},i%2?ruby:cream);
  box({x+.24f,4.53f,extra+17.28f},.48f,.31f,.24f,i%2?ruby:cream);
 }
 box({0,.04f,extra+15.6f},4.1f,.053f,5.07f,0xbd283f);
 wallDoor({0,.054f,extra+18.3f},PI,-1);
 for(float k:{-1.f,1.f}){
  // Colorful toy block archways with little peaked roofs.
  float x=k*16.7f;
  for(int j=0;j<3;j++){
   V p{x+(j-1)*2.52f,0,13.44f};
   if(j!=1){
    box(p+up*1.66f,2.52f,3.32f,2.22f,j==0?0x10ae43:0xffc702);
    tube(p+up*3.28f,p+up*5.77f,1.78f,.015f,j==0?royal:ruby,4);
   }else{
    box(p+up*3.69f,2.58f,1.02f,2.22f,pink);
    ball(p+up*4.92f,.811f,0x52ce1c);
   }
  }
 }
 // Black mast, gold footing and a string of lit rungs.
 tube({0,0,0},{0,40,0},.259f,.259f,0x160e1c,12);
 tube({0,0,0},{0,.69f,0},.522f,.522f,0xe6a13b,12);
 for(int i=0;i<23;i++){
  box({.299f,.95f+i*.61f,0},.414f,.085f,.152f,0xbb5520);
  ball({.47f,.96f+i*.61f,-.09f},.066f,sun);
 }
}

// The same parametric paths drive the track, the vehicles and the rider.
constexpr V lake{-45,0,-56},wheel{32,0,-70},roundabout{51,0,-43},rail{65,0,-72};
constexpr float lakeRadius=18;
const V stations[]={{-26,0,-56},{32,0,-65},{51,0,-35},{65,0,-55}};
const char* rideNames[]={"SWAN BOAT","SKY WHEEL","STAR CAROUSEL","COMET COASTER"};
const float tripTimes[]={23,22,15,17};
// Two visitor seats plus two player positions on each attraction.
bool dedicated=false;
int lan=0,peerRide=-1;
bool linked=false;
float cycles[4]{},outingDelay=6;
int nextRide=0,nextPair=1;
void resetPark(){
 fill_n(cycles,4,0.f);outingDelay=6;nextRide=0;nextPair=1;
}
int ride=-1;
float progress=0,orbit=0,tilt=0;
bool outdoors(){return zone==0&&player.flat().len()>tentRadius;}
bool wet(V p){return (p.flat()-lake).len()<lakeRadius&&!(p.x>-32&&abs(p.z+56)<1.81f);}
int station(){
 if(!outdoors()||player.y>1.25f||build||flying)return -1;
 for(int i=0;i<4;i++)if((player.flat()-stations[i]).len()<2.84f)return i;
 return -1;
}
float phaseOf(int i){
 float u=cycles[i];
 if(i==3)return T*(u-.78f*sinf(T*u)/T);
 return T*(i==2?2:1)*(u-sinf(T*u)/T);
}
V track(float a){
 float h=1.18f+5.4f*(1-cosf(a))+3.35f*(1-cosf(3*a))+.84f*(1-cosf(5*a));
 return rail+V{16*sinf(a),h,13*cosf(a)};
}
V seat(int i,float a){
 if(i==0)return lake+V{13.5f*cosf(a),.59f+.061f*sinf(t*3),11.8f*sinf(a)};
 if(i==1)return wheel+V{10.5f*sinf(a),11.46f-10.5f*cosf(a),1.62f};
 if(i==2)return roundabout+dir(a)*4.58f+up*(.81f+.329f*(1-cosf(3*a)));
 return track(a)+up*.46f;
}
float facing(int i,float a){
 if(i==1)return 0;
 V d=seat(i,a+.018f)-seat(i,a-.018f);
 return atan2f(d.x,d.z);
}
V passenger(int r,float a,int slot,float &angle){
 if(r==2)a+=slot*T/8;
 if(r==3)a-=.173f*(slot/2);
 angle=facing(r,a);
 V p=seat(r,a);
 if(r==2)return p;
 if(r==3)return p+side(angle)*((slot%2?.44f:-.44f));
 return p+side(angle)*(slot%2?.51f:-.51f)+dir(angle)*(slot<2?.45f:-.54f);
}
void boardParty(int r,V origin){
 if(dedicated||lan==2)return;
 for(int i=lan?1:0;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  if(n.zone||!n.follow||(n.p-origin).len()>10)continue;
  for(int slot=2;slot<=3;slot++){
   bool used=false;
   for(auto &v:cast)if(v.mind.trip==r&&v.mind.slot==slot)used=true;
   if(!used){s.trip=r;s.slot=slot;s.stage=4;break;}
  }
 }
}
void launch(int i){
 boardParty(i,player);
 if(!cycles[i])cycles[i]=.00001f;
 ride=i;progress=cycles[i];orbit=tilt=0;velocity={};vy=0;motion={};flash=pulse=0;
 ground=true;flying=build=false;player=passenger(i,phaseOf(i),lan==2,face);yaw=face;pitch=.22f;
}
void unload(){
 if(ride<0||ride>=4)return;
 player=stations[ride];yaw=face=ride==0?PI/2:0;pitch=.17f;
 ground=airReady=true;ride=-1;progress=0;motion={};velocity={};vy=0;
}
void rideCamera(){
 float a=phaseOf(ride);
 V aim=seat(ride,a)+up*1.34f;
 float ang=facing(ride,a);
 if(ride==1)ang=PI;
 if(ride==0)ang+=2.24f;
 if(ride==3){
  V look=track(a+.21f)-track(a);
  ang=atan2f(look.x,look.z);
  pitch=clamp(.23f-.41f*atan2f(look.y,look.flat().len())+tilt,-.24f,.88f);
 }else pitch=clamp((ride==1?.22f:.28f)+tilt+(ride==0?.16f:0.f),-.08f,.88f);
 yaw=ang+orbit;
 rightV=side(yaw);forwardV=dir(yaw)*cosf(pitch)-up*sinf(pitch);high=dir(yaw)*sinf(pitch)+up*cosf(pitch);
 cam=aim-forwardV*(ride==1?6.85f:ride==2?4.94f:5.54f);
 if(ride==3)cam=cam+up*1.16f;
 cam.y=max(cam.y,1.22f);focal=204;
}
void pathStrip(V a,V b,float width){
 V edge=side(atan2f(b.x-a.x,b.z-a.z))*width;
 quad(a-edge,a+edge,b+edge,b-edge,0xffcb78);
 for(float k:{-1.f,1.f})quad(a+edge*k,b+edge*k,b+edge*(k*1.09f),a+edge*(k*1.09f),0xd87650);
}
void landscaping(){
 // Layered toy hills and trees keep the horizon readable from the wheel.
 for(int j=0;j<32;j++){
  V p=dir(T*j/32)*123;
  ball(p-up*2,13+(j%4)*2,j%2?0x68df69:0x32b767,.58f+.09f*(j%5));
 }
 auto tree=[](V p,int j){
  float size=1.6f+.29f*(j%4);
  tube(p,p+up*(size*1.75f),.34f,.22f,0x904324,6);
  if(j%3){
   ball(p+up*(size*2.03f),size,j%2?0x469f3c:0x1cba86,1.42f);
   ball(p+up*(size*2.33f)+V{size*.59f,0,0},size*.64f,0x8adb31);
  }else{
   for(int k=0;k<3;k++)tube(p+up*(size*(.91f+k*.73f)),p+up*(size*(2.37f+k*.73f)),size*(1-k*.19f),0,k%2?0x15ab59:0x28cc5e,7);
  }
 };
 for(int j=0;j<27;j++){
  float a=j*T/27;
  if(sinf(a)<.72f)tree(lake+dir(a)*(23.8f+j%4),j);
 }
 for(int j=0;j<20;j++)tree({-4.f+j*4.6f,0,-93.f-4*sinf(j*3.f)},j);
 for(int j=0;j<16;j++)tree({86.f+2*cosf(j),0,-34.f-3*j},j);
 for(int j=0;j<22;j++){
  float a=T*j/22;
  if(cosf(a)>-.65f)tree(dir(a)*(45+3*(j%4)),j);
 }
 for(int k=0;k<3;k++){
  V a=k==0?V{0,0,-42}:k==1?V{24,0,-48}:V{0,0,-42};
  V b=k==0?V{19,0,-47}:k==1?V{62,0,-55}:V{-21,0,-53};
  V across=side(atan2f(b.x-a.x,b.z-a.z));
  for(float sign:{-1.f,1.f})for(int j=0;j<=4;j++){
   V p=a+(b-a)*(j*.25f)+across*(sign*2.64f);
   tube(p,p+up*1.14f,.104f,.104f,0x442555,6);
   tube(p+up*1.11f,p+up*1.28f,.213f,.213f,gold);
   ball(p+up*1.46f,.233f,cream);
   for(int i=0;i<3;i++){
    V stem=p+across*(sign*(.56f+.27f*i))+dir(i*2.f)*.51f;
    tube(stem,stem+up*.4f,.035f,.035f,0x1b862b,4);
    star(stem+up*.51f,.19f,j*.8f,palette[(i+j+k)%7]);
   }
  }
 }
 for(int i=0;i<3;i++){
  V from=i==0?V{24,0,-56}:i==1?V{44,0,-54}:V{57,0,-33};
  V to=i==0?V{43,0,-57}:i==1?V{58,0,-53}:V{65,0,-49};
  for(V p:{from,to}){
   tube(p,p+up*6.5f,.086f,.086f,gold);
   ball(p+up*6.58f,.22f,pink);
  }
  auto cable=[&](float u){return from+(to-from)*u+up*(6.45f-1.25f*sinf(u*PI));};
  for(int j=0;j<17;j++){
   V a=cable(j/17.f),b=cable((j+1)/17.f);
   tube(a,b,.034f,.034f,ink,4);
   tri(a,b,(a+b)*.5f-up*.81f,palette[(i+j)%7]);
  }
 }
}
void grounds(){
 landscaping();
 // Lake, sandy shore, dock, reeds, swan boat and rippling highlights.
 disc(lake+up*.008f,19.44f,0xffda87,48);
 disc(lake+up*.017f,lakeRadius,0x35e4e5,48);
 disc(lake+up*.024f,16.6f,0x1dacf6,48);
 disc(lake+up*.034f,13.71f,0x2174de,48);
 for(int i=0;i<64;i++){
  V p=lake+dir(i*2.39f)*(1.2f+fmodf(i*.713f,15.f))+up*.056f;
  box(p,.66f+.47f*sinf(t*2+i),.019f,.096f,i%3?0x71eaff:cream,.14f*sinf(i));
 }
 for(int j=0;j<15;j++)box({-31.87f+j*.47f,.104f,-56},.45f,.132f,3.61f,j%2?0xb97141:0xd59055);
 for(float k:{-1.f,1.f})for(int i=0;i<3;i++){
  V p={-31.68f+2.76f*i,0,-56+1.63f*k};
  tube(p,p+up*.87f,.122f,.122f,wood);ball(p+up*.88f,.166f,cream);
 }
 for(int i=0;i<25;i++){
  V p=lake+dir(T*i/25)*17.7f;if(p.x>-30)continue;
  tube(p,p+up*1.22f,.042f,.034f,0x26934b);
  ball(p+up*1.3f,.1f,wood,2.7f);
  disc(p+up*.06f,.55f,0x67bc3c);ball(p+up*.13f,.17f,pink);
 }
 float a=phaseOf(0),y=facing(0,a);V p=seat(0,a),d=dir(y);
 box(p-up*.293f,2.45f,.55f,3.89f,white,y);
 for(float k:{-1.f,1.f}){
  V wing=p+side(y)*k*1.13f;
  box(wing,.26f,.69f,3.49f,cream,y);
  ball(wing-d*1.25f+up*.24f,.34f,white,1.54f);
 }
 V neck=p+d*1.68f;tube(neck,neck+up*1.62f,.309f,.162f,white);
 ball(neck+up*1.77f,.432f,white);
 tube(neck+up*1.7f+d*.3f,neck+up*1.65f+d*.87f,.214f,.06f,0xff8621);
 for(float k:{-1.f,1.f})ball(neck+up*1.83f+d*.235f+side(y)*.309f*k,.067f,ink);
 for(int j=0;j<6;j++){
  V fountain=lake+dir(j*T/6)*1.3f;
  for(int k=0;k<6;k++){
   float u=fmodf(t*.65f+k/6.f,1.f);
   ball(fountain+dir(j*T/6)*(3.4f*u)+up*(15*u*(1-u)),.146f,0xaeffff);
  }
 }
 // Paths, ticket booths, illuminated park entrance and wayfinding.
 V cross{0,.002f,-42},gate{22,.002f,-48};
 pathStrip({0,.002f,-32},cross,2.08f);pathStrip(cross,stations[0],1.74f);pathStrip(cross,gate,2.1f);
 for(int j=1;j<4;j++)pathStrip(gate,stations[j],1.66f);
 pathStrip(stations[2],stations[3],1.36f);pathStrip(stations[1],stations[3],1.4f);
 for(float k:{-1.f,1.f}){
  V post=gate+V{0,0,k*4.1f};
  for(int j=0;j<6;j++)tube(post+up*j,post+up*(j+1),.45f,.45f,j%2?ruby:cream);
  star(post+up*6.65f,1.14f,PI/2,sun);
  V booth=gate+V{1.7f,0,k*8};
  box(booth+up*.844f,3,1.69f,3,k>0?pink:royal);
  for(float x:{-1.28f,1.28f})for(float z:{-1.28f,1.28f})
   tube(booth+V{x,1.5f,z},booth+V{x,3.38f,z},.083f,.083f,cream);
  tube(booth+up*3.33f,booth+up*5,2.41f,0,k>0?royal:ruby,8);
  ball(booth+up*5,.25f,gold);
 }
 for(int i=0;i<14;i++){
  float u=PI*i/14,v=PI*(i+1)/14;
  auto arch=[&](float q){return gate+V{0,5.94f+3.24f*sinf(q),4.1f*cosf(q)};};
  tube(arch(u),arch(v),.41f,.41f,palette[i%7]);ball(arch(u)-V{.42f,0,0},.147f,cream);
 }
 for(int i=0;i<4;i++){
  V q=stations[i]+up*.18f;
  if(i!=0){disc(q-up*.145f,2.39f,gold,20);disc(q-up*.129f,2.15f,0x403177,20);}
  for(int j=0;j<12;j++)ball(q+dir(j*T/12)*1.91f,.107f,j%2?gold:white);
 }
}
void attractions(){
 V hub=wheel+up*11.46f;
 for(float k:{-1.f,1.f}){
  tube(wheel+V{5*k,0,-.6f},hub,.44f,.32f,royal);
  tube(wheel+V{3*k,0,-4},hub,.41f,.31f,ruby);
 }
 for(int j=0;j<12;j++){
  float a=phaseOf(1)+T*j/12;
  auto rim=[&](float u){return hub+V{10.5f*sinf(u),-10.5f*cosf(u),0};};
  V p=rim(a),q=rim(a+T/12),car=seat(1,a);
  C c=palette[j%7];
  tube(p,q,.242f,.242f,j%2?pink:cream);
  tube(p,hub,.087f,.087f,gold);
  ball(p,.346f,sun);
  tube(p,car,.137f,.137f,ink);
  box(car-up*.21f,2.89f,.43f,2.34f,c);
  for(float k:{-1.f,1.f}){
   box(car+V{1.31f*k,.35f,0},.19f,.85f,2.35f,c);
   box(car+V{0,.297f,1.07f*k},2.72f,.63f,.14f,c);
   tube(car+V{-1.35f,.91f,k},car+V{1.35f,.91f,k},.05f,.05f,cream);
  }
 }
 ball(hub,1.69f,ruby);star(hub+V{0,0,1.67f},1.32f,0,gold);
 // Revolving platform with eight independently bobbing mounts.
 V base=roundabout;
 tube(base,base+up*.48f,6.34f,6.34f,red,32);
 tube(base+up*.48f,base+up*.54f,6.33f,6.33f,gold,32);
 tube(base,base+up*6,.91f,.91f,royal,12);
 for(int i=0;i<24;i++){
  float a=phaseOf(2)+T*i/24;
  V p=base+dir(a)*6.53f+up*5.93f,q=base+dir(a+T/24)*6.53f+up*5.93f;
  tri(p,q,base+up*9,i%2?cream:ruby);
  quad(p,q,q-up*.57f,p-up*.57f,i%2?royal:gold);
  ball(p-up*.62f,.112f,cream);
  if(i%3)continue;
  V seatBase=seat(2,a),front=side(a);
  V railFoot=base+dir(a)*5.61f;
  tube(railFoot,railFoot+up*5.98f,.089f,.089f,gold);
  box(seatBase-up*.127f,1.6f,.26f,2.54f,palette[i%7],a+PI/2);
  V pony=seatBase+front*.934f;
  tube(pony,pony+up*.96f,.325f,.214f,cream);
  ball(pony+up*1.14f,.377f,cream);
  ball(pony+up*1.05f+front*.32f,.238f,white);
  for(float k:{-1.f,1.f}){
   V head=pony+up*1.21f+dir(a)*k*.178f;
   tube(head,head+up*.447f,.105f,0,pink);
   ball(head+dir(a)*k*.122f+front*.122f,.065f,black);
  }
 }
 star(base+up*9.47f,.783f,phaseOf(2),gold);
 // Bank of sleepers and parallel rails on a continuous undulating loop.
 auto axle=[](float a){V d=track(a+.01f)-track(a-.01f);return side(atan2f(d.x,d.z));};
 for(int i=0;i<104;i++){
  float a=T*i/104,b=T*(i+1)/104;
  V p=track(a),q=track(b),x=axle(a),y=axle(b);
  for(float k:{-.78f,.78f})tube(p+x*k,q+y*k,.123f,.123f,ruby,6);
  tube(p-x,p+x,.102f,.102f,sun,5);
  if(i%4==0){
   tube(p.flat(),p,.202f,.202f,royal);
   tube(p,track(a+T/26).flat(),.094f,.094f,0x3db6e6);
   ball(p+x,.146f,cream);
  }
 }
 for(int j=0;j<3;j++){
  float a=phaseOf(3)-j*.173f;
  V c=seat(3,a),x=axle(a),d=(track(a+.01f)-track(a-.01f)).unit();
  V normal=up*d.flat().len()-d.flat().unit()*d.y;
  auto at=[&](float across,float h,float z){return c+x*across+normal*h+d*z;};
  C col=j==0?0xff324f:j==1?gold:royal;
  quad(at(-1,0,-1),at(-1,0,1),at(1,0,1),at(1,0,-1),ink);
  quad(at(-.84f,0,-.84f),at(.84f,0,-.84f),at(.84f,1.22f,-.91f),at(-.84f,1.22f,-.91f),col);
  tube(at(-.94f,.88f,.49f),at(.94f,.88f,.49f),.073f,.073f,gold);
  for(float k:{-1.f,1.f}){
   tube(at(k*.94f,.45f,.49f),at(k*.94f,.88f,.49f),.06f,.06f,gold);
   quad(at(k,-.29f,-1),at(k,-.29f,1),at(k,.54f,1),at(k,.54f,-1),col);
   quad(at(-1,-.29f,k),at(1,-.29f,k),at(1,.54f,k),at(-1,.54f,k),col);
   tube(at(k,.54f,-1),at(k,.54f,1),.075f,.075f,gold);
   for(float l:{-.56f,.56f})ball(at(k*.86f,-.256f,l),.219f,ink);
  }
 }
}
void canvasOutside(){
 // Flared striped canvas with scallops between the high points.
 V apex=up*42;
 for(int j=0;j<48;j++){
  float a=T*j/48,b=T*(j+1)/48;
  V u=dir(a),v=dir(b);bool gate=j==23||j==24;
  float h=gate?5.59f:0;
  V l=u*(tentRadius+.05f)+up*h,r=v*(tentRadius+.05f)+up*h;
  auto lip=[](float q){return dir(q)*(35.3f+1.16f*cosf(8*q))+up*(22.73f+2.79f*cosf(8*q));};
  V p=lip(a),q=lip(b);
  C c=shade(j%2?0xffb423:0xf0242e,.94f+.09f*cosf(a-PI));
  quad(l,r,q,p,c);tri(p,q,apex,j%2?0xffc738:0xff3c39);
  tube(p,q,.083f,.083f,gold,5);
  if(j%6==0){
   tube(p,p+up*2.06f,.085f,.067f,gold);
   tri(p+up*2.01f,p+up*.823f,p+up*1.34f+side(a)*2.01f,ruby);
  }
 }
 for(int i=0;i<16;i++){
  float a=PI*i/16,b=PI*(i+1)/16;
  auto rim=[](float v){return V{4.16f*cosf(v),3.04f+2.6f*sinf(v),-33.02f};};
  V p=rim(a),q=rim(b);
  quad(p,q,{q.x,6.4f,q.z},{p.x,6.4f,p.z},0xb70c26);
  tube(p,q,.218f,.218f,0x840d27);
  ball(p-V{0,0,.184f},.103f,cream);
 }
 for(float k:{1.f,-1.f})box({4.17f*k,1.51f,-32.6f},.42f,3.13f,1.18f,0x960d24);
}
void tent(){
 bool out=player.flat().len()>tentRadius;
 V top=up*41;
 for(int j=0;j<48;j++){
  float a=T*j/48,b=T*(j+1)/48;
  V u=dir(a),v=dir(b);C c=j%2?0xe82422:0xffa724;
  auto band=[&](float r,float y,float s,float h,C tint){
   quad(u*r+up*y,v*r+up*y,v*s+up*h,u*s+up*h,tint);
  };
  bool entry=j==23||j==24;
  bool hide=!out&&cam.dot(u)>tentRadius-1.1f;
  if(!hide){
   band(tentRadius,entry?5.6f:0,tentRadius,19,c);
   band(tentRadius-.09f,12.3f,tentRadius-.09f,12.9f,sun);
   band(tentRadius-.1f,4.7f,tentRadius-.1f,5.05f,0xff9a00);
   auto wave=[](int n){return up*(5.88f+.51f*cosf(n*PI/2));};
   quad(u*(tentRadius-.18f)+wave(j),v*(tentRadius-.18f)+wave(j+1),v*(tentRadius-.18f)+wave(j+1)+up*.56f,u*(tentRadius-.18f)+wave(j)+up*.56f,0xffbc20);
   band(tentRadius-2.62f,13.72f,tentRadius-.04f,13.72f,0xf9773c);
   for(int n=0;n<5;n++)band(tentRadius-2.62f,13.19f+n*.106f,tentRadius-2.62f,13.19f+(n+1)*.106f,palette[4-n]);
   if(j%2==0)box(u*(tentRadius-.28f)+up*14.97f,1.33f,2.51f,.183f,0xa52b2c,a);
   auto rim=[](int i){return 19.6f+4.8f*powf(abs(cosf(i*PI/6)),4.f);};
   V left=u*tentRadius+up*rim(j),right=v*tentRadius+up*rim(j+1);
   quad(u*tentRadius+up*19,v*tentRadius+up*19,right,left,c);
   tri(left,right,top,j%2?ruby:cream);
   if(j%6==0)ball(left,.33f,gold);
   if(j%2==0){
    V p=u*(tentRadius-.36f)+up*8;
    box(p+up*1.21f,1.54f,2.42f,.14f,0x96203c,a);
    ball(p+up*2.37f-u*.49f,.775f,0x972135);
    ball(p+up*1.19f-u*.17f+side(a)*.48f,.093f,sun);
   }
  }
  band(balcony,8,tentRadius,8,0xfe706a);
  for(int k=0;k<5;k++)band(balcony,7.33f+k*.132f,balcony,7.33f+(k+1)*.132f,palette[4-k]);
  band(balcony,7.33f,tentRadius,7.33f,sun);
  if(j%3==0&&j!=24&&j!=0){
   V p=u*(tentRadius-2);
   for(int m=0;m<2+j%3+(j/3)%3;m++)
    box(p+up*(.86f+1.69f*m),2.45f,1.7f,2.48f,palette[(m+j)%6],a);
   ball(p+up*(3.75f+1.69f*((j/3)%3)),1.07f,palette[(j+1)%6]);
  }
 }
 // The entrance is open on both sides.
 for(float x:{-4.19f,4.19f})tube({x,0,.19f-tentRadius},{x,5.67f,.19f-tentRadius},.22f,.22f,0x941033);
 tube({-4.19f,5.6f,.19f-tentRadius},{4.19f,5.6f,.19f-tentRadius},.22f,.22f,0x941033);
 for(int x=-16;x<16;x++)for(int z=-16;z<16;z++){
  V p{2.f*x,0,2.f*z};if((p+V{1,0,1}).len()>tentRadius+1.43f)continue;
  auto edge=[](V v){return v.len()>tentRadius?v.unit()*tentRadius:v;};
  quad(edge(p),edge(p+V{2,0,0}),edge(p+V{2,0,2}),edge(p+V{0,0,2}),(x+z)&1?0xfff3ea:0x2a2138);
 }
 disc({0,-.045f,0},lawnRadius+4,0x58ca44,48);
 for(int i=0;i<38;i++){
  V p=dir(T*i/38)*(lawnRadius+18)+up*(8+i%4*6);
  ball(p,11.6f,white,.42f);ball(p+up*3.4f,6.1f,white);
 }
 if(out||player.z<-21){
  canvasOutside();
  if(player.z<8){grounds();attractions();}
 }
 if(out&&player.flat().len()>tentRadius+7)return;
 // Elevated pipe crossings and the miniature striped pavilion.
 for(float k:{-5.f,5.f})for(int i=-10;i<10;i++){
  float x=i*2.8f;
  for(int j=0;j<2;j++){
   auto pipe=[&](float d){return j?V{k,7.32f,d}:V{d,7.32f,k};};
   C c=palette[(i+10+j*2+(k>0))%4];
   tube(pipe(x),pipe(x+2.8f),.69f,.69f,c,10);
   tube(pipe(x),pipe(x+.147f),.73f,.73f,shade(c,1.17f),10);
  }
 }
 mainArch();
 for(V q:podiums){
  C paint=q.y<3?ruby:q.y<6?royal:violet;
  tube(q.flat(),q,podiumRadius,podiumRadius,paint,16);
  for(int i=0;i<16;i++){
   V u=dir(i*T/16)*podiumRadius,v=dir((i+1)*T/16)*podiumRadius;
   V center=q-up*.75f+(u+v)*.512f;
   tri(q+u-up*.19f,q+v-up*.19f,center,i%2?cream:gold);
  }
  tube(q-up*.18f,q,podiumRadius+.045f,podiumRadius+.045f,gold,16);
  disc(q+up*.015f,podiumRadius-.14f,paint,16);
  disc(q+up*.023f,1.14f,cream);disc(q+up*.028f,.94f,paint);
  disc(q+up*.035f,.32f,sun);
 }
 V hub{0,8,0};
 
 tube(hub-up*.42f,hub,2.61f,2.61f,0x35152c,20);
 for(int i=0;i<16;i++){
  V p=hub+dir(T*i/16)*2.6f,q=hub+dir(T*(i+1)/16)*2.6f;
  C c=i%2?0xff3929:cream;
  tri(p+up*3,q+up*3,hub+up*6.45f,c);
  quad(p+up*2.4f,q+up*2.4f,q+up*3,p+up*3,c);
  if(i%4==2)tube(p,p+up*2.5f,.094f,.094f,ruby);
  if(i%4!=0)quad(p,q,q+up*2.42f,p+up*2.42f,c);
 }
 for(float k:{-1.f,1.f})for(int i=0;i<3;i++){
  float z=-3+i*3.f;V p{k*(i==1?12.f:10.f),0,z};float h=1.4f*(i+1);
  box(p+up*(h*.5f),3,h,3,palette[(i+(k>0?1:3))%5]);
  if(i==2)tube(p+up*h,p+up*(h+2),2.04f,0,ruby,4);
 }
 for(int j=0;j<16;j++){
  V p=dir(T*j/16)*21+up*(5.4f+.52f*(j%3));
  tube(p+up,p+up*10,.025f,.025f,black);ball(p,1.13f,0x0e88ed);
  for(int i=0;i<9;i++){
   float y=.48f*sinf(i*8+j);
   V at=p+dir(i*T/9)*(.99f-abs(y)*.24f)+up*y;
   ball(at,.227f,0x9acefc,.56f);ball(at+side(i*T/9)*.182f+up*.06f,.154f,0xe2f6ff,.63f);
  }
 }
}
#ifdef TADC_SERVER
void tone(float,float=1.5f,float=.18f){}
#else
short audioData[22050];WAVEHDR wh{};HWAVEOUT device{};
void tone(float hz,float bend=1.5f,float sec=.18f){
 if(!device||mute)return;
 waveOutReset(device);waveOutUnprepareHeader(device,&wh,sizeof wh);
 int n=int(22050*sec);float phase=0;
 for(int i=0;i<n;i++){
  float k=float(i)/n;phase+=T*hz*(1+k*(bend-1))/22050;
  audioData[i]=short((sinf(phase)+.22f*sinf(3*phase))*4900*(1-k));
 }
 wh={};wh.lpData=(char*)audioData;wh.dwBufferLength=n*2;
 waveOutPrepareHeader(device,&wh,sizeof wh);waveOutWrite(device,&wh,sizeof wh);
}
#endif
bool footprint(V p,V q,float r){return abs(p.x-q.x)<r&&abs(p.z-q.z)<r;}
float surface(V p,float ceiling){
 float h=0,r=p.flat().len();
 if(zone>=2)for(auto f:fittings)if(over(p,f)&&ceiling>=f.h)h=max(h,f.h);
 if(!zone)for(V q:podiums)if(ceiling>=q.y&&(p-q).flat().len()<=podiumRadius)h=max(h,q.y);
 if(!zone&&ceiling>=8&&r<tentRadius&&(r>=balcony-.06f||r<2.6f||abs(abs(p.x)-5)<.73f||abs(abs(p.z)-5)<.73f))h=8;
 if(!zone)for(float k:{-1.f,1.f})for(int i=0;i<3;i++){
  V d{k*(i==1?12.f:10.f),0,-3+i*3.f};
  float y=1.4f*(i+1)+(i==2?2:0);
  if(ceiling>=y&&footprint(p,d,1.5f))h=max(h,y);
 }
 for(auto o:props)if(o.zone==zone){
  float y=o.p.y+heightOf(o.type);
  if(y<=ceiling&&footprint(p,o.p,radiusOf(o.type)))h=max(h,y);
 }
 return h;
}
void pushOut(V &p,V center,float r){
 V d=p-center;
 if(abs(d.x)<r&&abs(d.z)<r){
  if(abs(d.x)>abs(d.z))p.x=center.x+copysignf(r,d.x);
  else p.z=center.z+copysignf(r,d.z);
 }
}
void constrain(V& p,V prev){
 if(!zone){
 float r=p.flat().len();
 if(!flying&&p.y<.25f&&wet(p)){
  V delta=(p-lake).flat();
  p=lake+delta.unit()*(lakeRadius+.05f)+up*p.y;
  r=p.flat().len();
 }
 if(!flying&&p.y<2.f){
  for(V center:{roundabout,wheel}){
   float radius=center.x==roundabout.x?6.44f:2.58f;
   if((p-center).flat().len()<radius)p=center+(prev-center).flat().unit()*radius+up*p.y;
  }
 }
 if((r>=tentRadius)!=(prev.flat().len()>=tentRadius)&&!(abs(p.x)<3.8f&&p.z<0&&p.y<3.14f))
  p=p.flat().unit()*(r>=tentRadius?tentRadius-.13f:tentRadius+.13f)+up*p.y;
 if(r>lawnRadius)p=p.flat().unit()*lawnRadius+up*p.y;
 if(!flying){
  for(float k:{-1.f,1.f}){
   for(float j:{-1.f,1.f})pushOut(p,{k*16.7f+j*2.52f,0,13.44f},1.38f);
   for(int i=0;i<3;i++)if(p.y<1.4f*(i+1)+(i==2?2:0)-.1f)
    pushOut(p,{k*(i==1?12.f:10.f),0,-3+i*3.f},1.62f);
  }
  for(V q:podiums){
   V v=(p-q).flat();
   if(p.y<q.y-.105f&&v.len()<podiumRadius+.12f)p=p+(v.len()>.001f?v.unit():dir(0))*(podiumRadius+.12f-v.len());
  }
  if(p.y<7.9f)pushOut(p,{},.52f);
 }
 }else{
  keepInside(p,.53f);
  if(zone>=2&&!flying&&p.z>4.94f&&abs(p.x)<2.8f)p.z=4.94f;
  if(zone>=2&&!flying)for(auto f:fittings)if(p.y<f.h-.105f)bump(p,f);
 }
 if(!flying){
  for(auto o:props)if(o.zone==zone&&o.type!=9&&p.y<o.p.y+heightOf(o.type)-.1f&&p.y+2>o.p.y)
   pushOut(p,o.p,radiusOf(o.type)+.1f);
 }
}
V aim(){
 V q=player+dir(yaw)*3.1f;
 q.x=roundf(q.x*2)/2;q.z=roundf(q.z*2)/2;
 if(zone)keepInside(q,.84f);
 q.y=surface(q,player.y+5);
 return q;
}
int hero=-1;
void saveScene(){
 FILE*f=fopen(saveFile,"w");if(!f){say("CANNOT WRITE SAVE");return;}
 fprintf(f,"TADC1 %d\n",int(props.size()));
 for(auto n:cast)fprintf(f,"%f %f %f %f %d\n",n.p.x,n.p.y,n.p.z,n.a,n.follow);
 for(auto o:props)fprintf(f,"%d %d %f %f %f\n",o.type,o.color,o.p.x,o.p.y,o.p.z);
 fprintf(f,"HERO %d\nZONES\n",hero);
 for(auto n:cast)fprintf(f,"%d ",n.zone);
 for(auto o:props)fprintf(f,"%d ",o.zone);
 fprintf(f,"\nRADIUS %.1f\n",tentRadius);
 bool ok=!ferror(f);int status=fclose(f);say(ok&&!status?"SANDBOX SAVED":"SAVE FAILED");
}
void loadScene(){
 FILE*f=fopen(saveFile,"r");if(!f){say("NO SAVE FOUND");return;}
 int count=0;bool ok=fscanf(f,"TADC1 %d",&count)==1&&count>=0&&count<=200;
 auto valid=[](V p){return p.flat().len()<lawnRadius+3&&p.y>=0&&p.y<=24;};
 Actor list[7]{};vector<Prop> items;
 for(auto &n:list){
  int follow=0;
  ok=ok&&fscanf(f,"%f %f %f %f %d",&n.p.x,&n.p.y,&n.p.z,&n.a,&follow)==5&&valid(n.p)&&isfinite(n.a);
  n.follow=follow!=0;
 }
 for(int i=0;ok&&i<count;i++){
  Prop o{};ok=fscanf(f,"%d %d %f %f %f",&o.type,&o.color,&o.p.x,&o.p.y,&o.p.z)==5&&valid(o.p)&&o.type>=7&&o.type<=12&&o.color>=0&&o.color<8;
  items.push_back(o);
 }
 int chosen=-1;if(ok&&fscanf(f," HERO %d",&chosen)==1)ok=chosen>=-1&&chosen<=6;
 char header[12]={};
 if(ok&&fscanf(f," %11s",header)==1){
  auto readZone=[&](int &v){return fscanf(f,"%d",&v)==1&&v>=0&&v<=9;};
  ok=!strcmp(header,"ZONES");
  for(auto &n:list)ok=ok&&readZone(n.zone);
  for(auto &o:items)ok=ok&&readZone(o.zone);
 }
 float oldRadius=20;
 if(ok&&fscanf(f," RADIUS %f",&oldRadius)==1)ok=oldRadius==20||oldRadius==tentRadius;
 fclose(f);if(!ok){say("SAVE DATA INVALID");return;}
 if(oldRadius<tentRadius){
  auto moveLawn=[&](auto& item){
   if(!item.zone&&item.p.flat().len()>=oldRadius)item.p=item.p+item.p.flat().unit()*(tentRadius-oldRadius);
  };
  for(auto &item:items)moveLawn(item);
  for(auto &n:list)moveLawn(n);
 }
 hero=chosen;props=items;balls.clear();copy_n(list,7,cast);say("SANDBOX LOADED");
}

// Slots stay fixed in the saved sandbox. The player trades costumes with one slot.
int cursor=0,mode=0,beat=0,melody=0;
bool story=false,picker=false,dialog=false,encore=false;
int costume(int i){return i==hero?-1:i;}
const char* who(int i){return i<0?"POMNI":names[i];}
const char* role(int i){return i<7?who(costume(i)):names[i];}
struct Scene{
 V p;
 const char *goal,*voice,*one,*two;
 int npc=-2;
};
const Scene act[]={
 {{1.9f,0,1},"MEET THE RINGMASTER","CAINE","OUR OPENING CHORD HAS GONE MISSING! THREE NOTES.","FIND THEM BEFORE THE AUDIENCE STARTS THROWING CHAIRS.",5},
 {{3,0,-5},"TALK TO RAGATHA","RAGATHA","I HEARD A NOTE UNDER THE LOW BLOCK ON OUR RIGHT.","FUNNY. THE SEATS ARE EMPTY. WHO WAS CLAPPING?",1},
 {{10,1.4f,-3},"JUMP ON THE LOW RIGHT BLOCK","THE FIRST NOTE","THE BLOCK RINGS. A PAPER TICKET SLIPS OUT.","ROW ZERO. SEAT NINE. A RED RIBBON IS TIED TO IT."},
 {{-4,0,7},"SHOW GANGLE THE TICKET","GANGLE","THAT IS MY RIBBON. I TIED IT TO SOMETHING LAST NIGHT.","I REMEMBER THE KNOT. I CANNOT REMEMBER THE PERSON.",4},
 {{0,0,-27-extra},"STEP THROUGH THE FRONT DOOR TO THE LAWN","THE SECOND NOTE","A MUSIC BOX SITS OPEN IN THE GRASS. THE LID READS","IF YOU HEAR THE THIRD NOTE / DO NOT PLAY IT BACK."},
 {{-12,2.8f,0},"JUMP FROM THE LOW LEFT BLOCK TO THE NEXT","THE THIRD NOTE","THE LAST NOTE IS WARM. SOMEONE WAS HOLDING IT.","A VOICE IN THE BLOCK WHISPERS / ASK THE KING."},
 {{-6,0,2},"ASK KINGER ABOUT ROW ZERO","KINGER","GOLD. BLUE. PINK. THAT WAS THE OLD CURTAIN CALL.","WAIT. WHO TOLD YOU TO PLAY IT?",2},
 {{0,0,-4},"RING THE THREE BELLS","THE REHEARSAL","YOU PLAY THE CHORD. THE AUDIENCE APPLAUDS.","THEN THE SAME THREE SECONDS OF APPLAUSE PLAY AGAIN."},

 {{-3,0,-5},"FIND JAX IN THE RING","JAX","I WAS GOING TO STEAL A SEAT. SOMEONE BEAT ME TO IT.","LOOK AT THE TICKET. THERE IS A MAP ON THE BACK.",0},
 {{4,0,-1},"ASK BUBBLE ABOUT THE MAP","BUBBLE","I ATE THE CORNER THAT SAID DANGER.","THE REST SAYS TO TAKE THE LIFT. TASTES LIKE STATIC.",6},
 {{5,0,-10},"TAKE THE BRASS LIFT","THE FLY LOFT","THE FLOOR DROPS AWAY. THE PIPES START TO SING.","ONE OF THE VOICES IS YOURS. IT KNOWS YOUR NEXT LINE."},
 {{5,8,-5},"WALK THE PIPE TO THE GOLD SWITCH","SWITCH ONE","A GOLD BULB LIGHTS UP. THE VOICE GOES QUIET.","SOMEWHERE ABOVE YOU A PROJECTOR STARTS TO TURN."},
 {{-5,8,-5},"CROSS TO THE PINK SWITCH","SWITCH TWO","A FRAME OF FILM FLUTTERS PAST. IT SHOWS YOU HERE","ON THIS VERY PIPE. THE DATE ON IT IS TOMORROW."},
 {{-5,8,5},"REACH THE BLUE SWITCH","SWITCH THREE","THREE LIGHTS. THREE COLORS. A CARD ON THE PROJECTOR","SAYS / WIND THE TAPE BACKWARDS TO SEE THE FIRST TAKE."},
 {{5,8,5},"REVERSE THE SWITCH ORDER AT THE PROJECTOR","TAKE 001","ON SCREEN A LITTLE STAR BOWS TO EIGHT EMPTY SEATS.","IT CLAPS FOR ITSELF. THE FILM STARTS OVER."},
 {{6,0,3},"DROP DOWN AND REPORT TO ZOOBLE","ZOOBLE","THAT IS OUR APPLAUSE TRACK. IT GREW A VOICE.","EVERY TIME WE END THE SHOW IT FORGETS THE WHOLE DAY.",3},
 {{-4,0,7},"DECIDE WHO SHOULD CARRY THE FILM","GANGLE","JAX WANTS TO STEAL THE MASTER REEL. I CAN SEW A COPY.","WE ONLY HAVE TIME FOR ONE. WHO GETS THE FILM?",4},

 {{-3,0,-5},"MEET JAX BY THE AISLE","JAX","IF ANYONE ASKS WE ARE DOING A MAGIC TRICK.","YOU DISTRACT THE LOCK. I WILL MAKE THE REEL DISAPPEAR.",0},
 {{-10,1.4f,-3},"OPEN THE LOCK ON THE LEFT BLOCK","THE LOCK","THE LOCK CLICKS. YOU HEAR A SECOND CLICK BEHIND YOU.","JAX HAS LOCKED THE REWIND LEVER IN THE OFF POSITION."},
 {{-11,0,-25-extra},"FIND THE STOLEN REEL ON THE LAWN","THE MASTER REEL","JAX LEFT A NOTE. NO MORE REWINDS. PROMISE.","THE FILM IS WARM. A SMALL GOLD STAR CRAWLS OUT."},

 {{0,0,-31-extra},"FOLLOW THE STAR ON THE LAWN","ECHO","I KNOW HOW EVERY SHOW ENDS. I HAVE SEEN IT 4096 TIMES.","CAN YOU TELL ME WHAT HAPPENS AFTER THE CLAPPING?"},
 {{13,0,-27-extra},"CATCH THE FIRST FLASH OF MEMORY","A PAPER MOON","A MEMORY OF GANGLE MAKING A PAPER MOON.","SHE MADE TWO SO THE ONE IN THE SKY WOULD HAVE COMPANY."},
 {{0,0,-38-extra},"CATCH THE NEXT FLASH BY THE EDGE","THE EMPTY SEAT","A MEMORY OF JAX SNEAKING INTO THE EMPTY AUDIENCE.","HE SAT IN SEAT NINE AND CLAPPED UNTIL HIS HANDS HURT."},
 {{-13,0,-27-extra},"CATCH THE LAST FLASH","THE FIRST NIGHT","CAINE TAUGHT A STAR TO APPLAUD SO NOBODY WOULD HAVE","TO TAKE A BOW IN SILENCE. HE NEVER TAUGHT IT TO STOP."},
 {{0,0,-22-extra},"BRING THE MEMORIES TO ECHO","ECHO","I CAN HEAR THEM NOW. I WANT TO KEEP THESE.","BUT IF I LEAVE THE REEL WHO WILL CLAP FOR YOU?"},
 {{1.9f,0,1},"TELL CAINE WHAT THE REEL REMEMBERS","CAINE","YOU MEAN THE APPLAUSE WAS LISTENING TO US?","OH. I NEVER THOUGHT TO ASK IF IT LIKED THE SHOW.",5},
 {{-6,0,2},"ASK KINGER FOR ANOTHER WAY","KINGER","END THE SONG WHERE YOU BEGAN. GOLD BLUE PINK GOLD.","THIS TIME LEAVE A REST. GIVE OUR FRIEND TIME TO ANSWER.",2},
 {{0,0,-4},"PLAY THE NEW CURTAIN CALL","ONE BEAT OF SILENCE","THE CHORD HANGS IN THE AIR. NO APPLAUSE.","FROM THE LAWN COMES ONE SMALL DELIBERATE CLAP."},
 {{0,0,-12},"MEET ECHO AT THE AISLE","ECHO","I CLAPPED ONCE. SOMETHING ACROSS THE LAKE CLAPPED TWICE.","A LITTLE PAPER BOAT CAME BACK WITH MY NAME ON IT."},
 {{0,0,-43},"FOLLOW THE PAPER TRAIL TO THE FORK","A DAMP PROGRAM","ON THE BACK IS A DRAWING OF THE PARK AT NIGHT.","ALL THE RIDES ARE EMPTY. THE WHEEL HAS TWO SHADOWS."},
 {{-17,0,-51},"CATCH THE FLICKER ON THE BANK","A VOICE FROM THE WATER","I SAVED YOU A SEAT. I HAVE BEEN HERE SINCE TAKE TWO.","THE INK RUNS OFF THE PAGE AND POINTS TO THE PIER."},
 {stations[0],"TAKE A FULL TRIP ON THE SWAN BOAT","THE REFLECTION","A SECOND STAR SWIMS UNDER THE HULL. IT HAS NO VOICE.","IT TAPS THE WOOD. BLUE. PINK. BLUE. GOLD."},
 {{-23,0,-46},"PLAY THE REFLECTION AT THE SHORE BELLS","THE ANSWER","THE WATER REPEATS YOUR SONG EXCEPT FOR THE LAST NOTE.","IN ITS PLACE YOU HEAR A TICKET MACHINE PRINTING."},
 {{-9,0,-44},"MEET ECHO ON THE PATH","ECHO","EVERY TIME MY FILM WOUND BACK A TAKE FELL IN THE LAKE.","I THOUGHT THEY WERE MISTAKES. THEY HAVE BEEN WAITING."},
 {{22,0,-48},"PASS UNDER THE PARK ARCH","THE NIGHT SHIFT","A TICKET UNROLLS. THREE STAMPS FOR A SECOND CHANCE.","FIRST FIND THE HORSE THAT NEVER TOUCHES THE GROUND."},
 {stations[2],"RIDE THE STAR CAROUSEL","THE FIRST STAMP","YOUR TICKET SHOWS A BLUE STAR. AN OLD TUNE STARTS UP.","YOU RECOGNIZE THE VOICE SINGING IT. IT IS ZOOBLE."},
 {{30,0,-54},"STOP THE TICKET MACHINE ON GOLD","A MESSAGE FROM ZOOBLE","I USED TO FIX THE WHEEL. LOOK DOWN FROM THE TOP.","THE PATHS ARE A MUSIC BOX. DO NOT LOSE THAT TICKET."},
 {stations[1],"TAKE THE SKY WHEEL TO THE TOP AND BACK","THE SECOND STAMP","A GOLD SUN APPEARS BESIDE THE STAR. BELOW THE WHEEL","A LONG RED TRACK SPELLS OUT THE WORD AGAIN."},
 {{46,0,-60},"FIND THE TORN PIECE OF TRACK","THE BRAKE LEVER","SOMEONE HAS PUT THE BRAKE ON THE WRONG SIDE OF TIME.","PULL IT THREE TIMES WHEN THE LIGHTS LINE UP."},
 {{57,0,-54},"RESET THE THREE BRAKE LIGHTS","ALL CLEAR","THE COASTER ROLLS OUT OF THE SHED WITHOUT A DRIVER.","A TINY STAR IN THE FRONT CAR WAVES YOU OVER."},
 {stations[3],"FINISH A LAP ON THE COMET COASTER","THE THIRD STAMP","A PINK MOON. NOW ALL THREE STAMPS ARE GLOWING.","THE TURNSTILE WANTS TO HEAR THEM IN THE ORDER YOU RODE."},
 {{23,0,-44},"PLAY THE STAMPS AT THE TURNSTILE","THE PARK GOES QUIET","BLUE STAR. GOLD SUN. PINK MOON. THE TICKET OPENS UP.","INSIDE IS A WHOLE AUDIENCE OF STARS SMALLER THAN DUST."},
 {{5,0,-47},"CATCH THE LAST SPECK OF LIGHT","TAKE TWO","WE WERE NEVER TRYING TO REPLACE ECHO.","WE JUST WANTED TO SEE HOW THE STORY ENDS."},
 {{6,0,3},"ASK ZOOBLE TO REPAIR THE PROJECTOR","ZOOBLE","I CAN FIT EVERY TAKE ON THE REEL. THERE IS ONE CATCH.","AFTER TONIGHT THE FILM RUNS FORWARD. NO MORE RESETS.",3},
 {{-4,0,7},"BRING THE TICKET TO GANGLE","GANGLE","I WILL GIVE EACH ONE A RIBBON. IF THEY GET LOST AGAIN","THEY CAN FOLLOW THE THREAD ALL THE WAY BACK HERE.",4},
 {{0,0,-4},"PLAY THE FIRST CHORD AND ITS MIRROR","THE FINAL REHEARSAL","GOLD BLUE PINK. PINK BLUE GOLD. THE PROJECTOR TURNS.","THIS TIME THERE IS A LITTLE STAR IN EVERY SEAT."},
 {{0,0,-12},"LET ECHO CHOOSE A NEW ROLE","ECHO","I COULD LEAVE THROUGH THAT DOOR. OR I COULD STAY","AND WRITE A NEW SHOW. WHICH WOULD YOU LIKE TO SEE?"},
 {{0,0,-12},"CURTAIN CALL","THE LOST CHORD","",""}
};
const Scene stitched[]={
 {{3,0,-5},"BORROW A NEEDLE FROM RAGATHA","RAGATHA","USE THE ROUND END. THE POINT GOES THROUGH TIME.","I LEARNED THAT THE HARD WAY. TWICE.",1},
 {{10,1.4f,-3},"STITCH THE FILM ON THE RIGHT BLOCK","THE LAST STITCH","YOU PULL THE RIBBON TIGHT. TWO SHADOWS FALL ACROSS","THE BLOCK. ONE OF THEM GIVES YOU A TINY WAVE."},
 {{11,0,-25-extra},"UNROLL THE COPY ON THE LAWN","THE RIBBON REEL","ON THE ORIGINAL FILM THE STAR IS STILL CLAPPING.","ON THE COPY IT STEPS OUT OF THE FRAME AND TAKES A BOW."}
};
constexpr int lastBeat=int(sizeof(act)/sizeof(act[0]))-1;
int route=0,ending=0,streak=0;
float clockHand=0;
const char* storyFile="TADC.story";
const char* chapter(){return beat<8?"I  THE LOST CHORD":beat<17?"II  ROW ZERO":beat<25?"III  AFTER THE SHOW":beat<28?"IV  ONE MORE BOW":beat<34?"V  MIRROR LAKE":beat<42?"VI  NIGHT SHIFT":"VII  EVERY SEAT";}
const Scene& scene(){return route==2&&beat>=17&&beat<=19?stitched[beat-17]:act[beat];}
int speaker(int i){return i==beat?scene().npc:act[i].npc;}
const char* sequence(){return beat==7?"132":beat==14?"321":beat==27?"1321":beat==32?"3231":beat==41?"312":beat==45?"132231":"";}
bool catching(){return (beat>=21&&beat<=23)||beat==30||beat==36||beat==39||beat==42;}
bool choosing(){return encore&&(beat==16||beat==lastBeat-1);}
bool onLoft(){return beat>=11&&beat<=14;}
V liftPos(){return {5,0,-10};}
V destination(){
 if(onLoft()&&player.y<5)return liftPos();
 V q=scene().p;
 if((q.flat().len()>tentRadius)!=(player.flat().len()>tentRadius)&&
    (abs(player.x)>2||player.z>5-tentRadius))return {0,0,-19-extra};
 return q;
}
bool inRange(){
 V d=scene().p-player;
 return d.flat().len()<2.15f&&abs(d.y)<.48f&&ground;
}
struct SandboxState{
 float running[4];int upcoming,pairIndex;float delay;
 Actor people[7];vector<Prop> objects;vector<Toss> thrown;
 V pos;float direction,look,angle;int id;bool fly;int area;
} memory;
bool stored=false;
namespace localGame{void stop();}
void menu(){
 if(ride>=0)unload();
 if(!story&&!lan){
  copy_n(cycles,4,memory.running);memory.upcoming=nextRide;memory.pairIndex=nextPair;memory.delay=outingDelay;
  copy_n(cast,7,memory.people);memory.objects=props;memory.thrown=balls;
  memory.pos=player;memory.direction=yaw;memory.look=pitch;memory.angle=face;
  memory.id=hero;memory.fly=flying;memory.area=zone;stored=true;
 }
 mode=lan?2:int(story);localGame::stop();resetPark();
 zone=0;flash=0;started=paused=picker=dialog=story=build=flying=encore=false;
 player={0,0,-9};hero=-1;beat=melody=0;props.clear();balls.clear();troupe();
}
void beginGame(){
 resetPark();ride=-1;progress=0;
 zone=0;story=mode==1;started=true;paused=build=flying=picker=false;
 motion={};beat=melody=route=ending=streak=0;clockHand=0;encore=false;hero=-1;flash=0;vy=face=yaw=0;ground=true;airReady=true;pulse=0;velocity={};
 player={0,0,-9};pitch=.19f;nearest=-1;props.clear();balls.clear();troupe();
 if(!story&&!lan&&stored){
  copy_n(memory.running,4,cycles);nextRide=memory.upcoming;nextPair=memory.pairIndex;outingDelay=memory.delay;
  copy_n(memory.people,7,cast);props=memory.objects;balls=memory.thrown;
  player=memory.pos;yaw=memory.direction;pitch=memory.look;face=memory.angle;
  hero=memory.id;flying=memory.fly;zone=memory.area;
 }
 dialog=story;
 tone(360,2);
}
void ascend(){
 player={5,8,-10};velocity={};vy=yaw=face=0;motion={};pitch=.49f;ground=true;airReady=true;pulse=0;
 tone(360,2.5f,.45f);
}
void checkpoint(){
 FILE* f=fopen(storyFile,"w");
 if(!f){say("CANNOT WRITE STORY CHECKPOINT");return;}
 int written=fprintf(f,"CHORD1 %d %d %d\n",beat,route,hero);
 if(fclose(f)||written<0)say("CHECKPOINT FAILED");
}
void resumeStory(){
 FILE*f=fopen(storyFile,"r");
 if(!f){say("NO STORY CHECKPOINT YET");return;}
 int i=0,path=0,id=-1;
 bool ok=fscanf(f,"CHORD1 %d %d %d",&i,&path,&id)==3&&i>=1&&i<lastBeat&&id>=-1&&id<=6&&
  (i<=16?path==0:(path==1||path==2));
 fclose(f);if(!ok){say("INVALID STORY CHECKPOINT");return;}
 mode=1;beginGame();beat=i;route=path;hero=id;encore=true;dialog=false;
 if(i>=29&&i<=42){player=i>=34&&i<=41?V{24,0,-47}:V{0,0,-42};yaw=face=i>=34&&i<=41?PI/2:-PI/2;}
 else if(onLoft())ascend();
 else if(i>=20&&i<=24){player={0,0,-24-extra};yaw=face=PI;}
 else if(i==4||i==19||i==28||i==lastBeat-1)yaw=face=PI;
 say("STORY RESUMED");
}
void nextScene(){
 beat++;melody=streak=0;clockHand=0;flash=0;velocity={};
 if(beat==lastBeat){tone(523,2,.7f);dialog=true;return;}
 if(beat==11)ascend();
 checkpoint();dialog=false;
}
int requiredRide(){
 switch(beat){case 31:return 0;case 35:return 2;case 37:return 1;case 40:return 3;default:return -1;}
}
bool firstPerson=false;
void rideTick(float dt){
 if(hit['E']||hit['R']){if(story)cycles[ride]=0;unload();say("BACK AT THE STATION");return;}
 if(hit['C'])firstPerson=!firstPerson;
 orbit+=(keys[VK_RIGHT]-keys[VK_LEFT])*dt*2;
 tilt=clamp(tilt+(keys[VK_DOWN]-keys[VK_UP])*dt,-.4f,.53f);
 progress=cycles[ride]?cycles[ride]:1;
 float a=phaseOf(ride);
 player=passenger(ride,a,lan==2,face);
 if(progress>=1){
  bool success=story&&ride==requiredRide();
  unload();tone(465,1.55f,.28f);
  if(success)dialog=true;
  else say("RIDE COMPLETE!");
 }
}
void storyInput(){
 if(dialog){
  if(choosing()){
   if(hit['1']||hit['2']){
    int option=hit['1']?1:2;
    if(beat==16)route=option;else ending=option;
    nextScene();
   }
  }else if(hit[VK_RETURN]||hit['E']){
   if(beat==lastBeat){menu();return;}
   if(!encore){encore=true;dialog=false;}
   else nextScene();
  }
  return;
 }
 if(onLoft()&&player.y<1&&(player-liftPos()).len()<2&&hit['E']){ascend();return;}
 if(!inRange())return;
 if(requiredRide()>=0){
  if(hit['E']){firstPerson=false;launch(requiredRide());tone(440);}
  return;
 }
 const char* tune=sequence();
 if(*tune){
  for(int k=1;k<=3;k++)if(hit['0'+k]){
   if('0'+k==tune[melody]){
    tone(k==1?392:k==3?494:587,1,.36f);
    if(!tune[++melody]){dialog=true;return;}
   }else{melody=0;tone(190,.6f);say("THE NOTES FADE. START THE PHRASE AGAIN.");}
  }
 }else if(catching()||beat==18){
  if(hit['E']){
   if(abs(sinf(clockHand))<.42f){
    tone(440+streak*135,1.25f);clockHand=-PI*.5f;
    if(++streak>=((beat==18||beat==39)?3:1))dialog=true;
   }else{tone(198,.67f);say("PRESS E AS THE WHITE LINE CROSSES THE GOLD");}
  }
 }else if(hit['E']){dialog=true;tone(330+beat*21,1.32f,.36f);}
}
void travel(int dest){
 int prior=zone;
 zone=dest;build=flying=false;nearest=-1;
 velocity={};motion={};vy=0;ground=true;airReady=true;pulse=0;pitch=dest==1?-.016f:.115f;
 if(dest==0){player={0,0,extra+15.37f};yaw=PI;}
 else if(dest>=2){player={0,0,-2.34f};yaw=0;}
 else if(prior>=2){
  player=doorPos(prior-2);player.x=copysignf(1.48f,player.x);
  yaw=player.x>0?-PI/2:PI/2;
 }else{player={0,0,-12.f};yaw=0;}
 face=yaw;
 for(int i=0;i<7;i++)if(cast[i].follow){
  auto &n=cast[i];n.mind={};n.zone=zone;n.p=player+dir(i*T/7)*1.82f;n.walk={};n.a=yaw;
 }
 flash=0;tone(382,1.67f,.16f);
}
// Walking clearance is evaluated in the actor's own area, not the camera area.
bool walkable(V p,int area){
 if(area==0){
  float r=p.len();
  if(r<.9f||r>lawnRadius-1||wet(p))return false;
  for(V q:podiums)if((p-q).flat().len()<podiumRadius+.4f)return false;
  if(r>balcony-.05f&&r<tentRadius+.6f&&!(abs(p.x)<1.65f&&abs(p.z)>balcony-1))return false;
  for(float k:{-1.f,1.f}){
   for(int i=0;i<3;i++)if(footprint(p,{k*(i==1?12.f:10.f),0,-3+i*3.f},1.93f))return false;
   for(float j:{-1.f,1.f})if(footprint(p,{k*16.7f+j*2.52f,0,13.44f},1.72f))return false;
  }
 }else if(area==1){
  if(abs(p.x)>3.76f||abs(p.z)>15.7f)return false;
 }else{
  if(abs(p.x)>5.69f||abs(p.z)>5.53f||(p.z>4.35f&&abs(p.x)<3))return false;
  for(auto f:fittings)if(abs(p.x-f.x)<f.w*.5f+.4f&&abs(p.z-f.z)<f.d*.5f+.4f)return false;
 }
 for(auto &o:props)if(o.zone==area&&o.p.y<2.42f&&footprint(p,o.p,radiusOf(o.type)+.37f))return false;
 return true;
}
bool passage(V a,V b,int area){
 V v=b-a;int steps=max(1,int(ceilf(v.len()*16)));
 for(int j=1;j<=steps;j++)if(!walkable(a+v*(float(j)/steps),area))return false;
 return true;
}
V waypoint(V a,V b,int area){
 if(passage(a,b,area))return b;
 // Half-unit grid, used only for detours. Keep the closest reachable tile
 // when a player has built over an intended destination.
 constexpr int N=137,mid=N/2;
 auto cell=[](float x){return clamp(int(roundf(x*2))+mid,0,N-1);};
 auto pos=[](int i){return V{(i%N-mid)*.5f,0,(i/N-mid)*.5f};};
 int start=cell(a.z)*N+cell(a.x);
 int prev[N*N],queue[N*N];fill_n(prev,N*N,-1);
 prev[start]=start;queue[0]=start;
 int first=0,count=1,best=start;float dist=(a-b).len();
 while(first<count){
  int k=queue[first++];
  float d=(pos(k)-b).len();
  if(d<dist){dist=d;best=k;if(d<.36f)break;}
  for(int step:{1,-1,N,-N}){
   int j=k+step;
   if(j<0||j>=N*N||abs(k%N-j%N)>1||prev[j]!=-1)continue;
   prev[j]=-2;
   if(walkable(pos(j),area)){prev[j]=k;queue[count++]=j;}
  }
 }
 while(best!=start){
  if(passage(a,pos(best),area)||prev[best]==start)return pos(best);
  best=prev[best];
 }
 return a;
}
const V stops[]={{-1.24f,0,-4.73f},{1.24f,0,-4.73f},{-4,0,-1},{4,0,1},{-4,0,7},{3,0,10},
 {-6,0,-7},{-2,0,-11},{6,0,-9},{8,0,5},{-6,0,12},{0,0,14},{-9,0,6},{6,0,-1},{21,0,4},{-21,0,4},{7,0,21},{-7,0,21},{-10,0,-19},{10,0,-19}};
const V homeSpots[]={{-1.26f,0,1.48f},{2.55f,0,2.26f},{0,0,3.54f},{3.87f,0,-1.3f},{-.62f,0,-.84f}};
V entry(int i){V q=doorPos(costume(i)+1);q.x=copysignf(3.49f,q.x);return q;}
void leaveChat(int i){
 auto &m=cast[i].mind;
 if(m.partner>=0){
  auto &other=cast[m.partner].mind;
  if(other.partner==i){other.partner=-1;other.chat=0;other.cooldown=6;}
 }
 m.partner=-1;m.chat=0;m.cooldown=6;
}

void initialize(int i){
 auto &n=cast[i];auto &s=n.mind;
 s.seed=(i+1)*94813u+unsigned(t*50);s.ready=true;
 const float departures[]={24,46,10,33,3,55,17};
 s.homeIn=departures[i];s.cooldown=i<2?0:2+i*.54f;
 s.aim(stops[i]);
 if(i==2)s.aim(stops[10]);
 if(i==4)s.aim(stops[11]);
 if(i==5)s.aim(stops[3]);
 if(i==6)s.aim(stops[8]);
 if(n.zone==1){s.task=Task::ToRoom;s.aim(entry(i));}
 if(n.zone>=2){
  s.task=n.zone==costume(i)+3?Task::Home:Task::ToCorridor;
  s.aim(s.task==Task::Home?homeSpots[0]:V{0,0,-5});
 }
}
void traverse(int i,int area,V pos,Task next,V goal){
 auto &n=cast[i];auto &s=n.mind;
 n.zone=area;n.p=pos;n.walk={};s.task=next;s.aim(goal);s.wait=.28f;
 n.a=atan2f(goal.x-pos.x,goal.z-pos.z);

}
// Reuse normal steering and the tent doorway for both legs of a park outing.
void nextStop(int i){
 auto &s=cast[i].mind;
 float lane=s.slot==2?-.73f:.73f;
 V gate{lane,0,-36},door{lane,0,-26};
 V fork=s.trip==0?V{-12,0,-46}:V{24,0,-46};
 if(s.trip==3)fork={31,0,-56};
 fork.x+=lane;
 switch(++s.stage){
  case 0:case 7:s.aim(door);break;
  case 1:case 6:s.aim(gate);break;
  case 2:case 5:s.aim(fork);break;
  case 3:s.aim(stations[s.trip]+V{lane,0,0});break;
  case 4:s.wait=60;break;
  default:s.trip=-1;s.task=Task::Roam;s.aim(stops[i]);break;
 }
}
void outings(float dt){
 if(story||lan==2)return;
 bool busy=false;
 int group[4]{},waiting[4]{};
 for(auto &n:cast){
  auto &s=n.mind;
  if(s.trip<0)continue;
  if(s.task==Task::Park){
   busy=true;
   if(s.stage<=4)group[s.trip]++;
   if(s.stage==4)waiting[s.trip]++;
  }
 }
 for(int r=0;r<4;r++){
  if(waiting[r]&&waiting[r]==group[r]&&!cycles[r])cycles[r]=.00001f;
 }
 if(busy||(outingDelay-=dt)>0)return;
 int pair[2],count=0;
 for(int j=0;j<7&&count<2;j++){
  int i=(nextPair+j)%7;auto &n=cast[i];auto &s=n.mind;
  if((lan&&i==0)||n.zone||n.follow||s.task!=Task::Roam||s.pause>0||s.homeIn<2||s.partner>=0||n.p.len()>tentRadius)continue;
  pair[count++]=i;
 }
 if(count<2){outingDelay=1;return;}
 int r=nextRide;
 for(int j=0;j<2;j++){
  auto &s=cast[pair[j]].mind;s.task=Task::Park;s.trip=r;s.slot=j+2;s.stage=-1;nextStop(pair[j]);
 }
 nextPair=(pair[1]+1)%7;nextRide=(r+1)%4;outingDelay=7;
}
void stepRides(float dt){
 for(int r=0;r<4;r++){
  if(!cycles[r])continue;
  cycles[r]+=dt/tripTimes[r];
  if(cycles[r]>=1)cycles[r]=0;
 }
 if(dedicated||lan==2)return;
 for(int i=lan?1:0;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  if(s.trip<0||s.stage!=4)continue;
  int r=s.trip;
  if(cycles[r]){
   n.p=passenger(r,phaseOf(r),s.slot,n.a);n.walk={};s.aboard=true;
  }else if(s.aboard){
   n.p=stations[r]+V{s.slot==2?-.8f:.8f,0,0};s.aboard=false;
   if(n.follow)s=Routine{};else nextStop(i);
  }
 }
}
void arrival(int i){
 auto &n=cast[i];auto &s=n.mind;
 switch(s.task){
  case Task::Park:nextStop(i);break;
  case Task::Roam:{
   constexpr int count=sizeof(stops)/sizeof(stops[0]);int j=s.pick(count);if(j==s.last)j=(j+3)%count;s.last=j;
   s.aim(stops[j]);s.wait=.85f+s.pick(25)*.1f;
   break;
  }
  case Task::ToHall:traverse(i,1,{0,0,-14.93f},Task::ToRoom,entry(i));break;
  case Task::ToRoom:
   traverse(i,costume(i)+3,{0,0,-4.84f},Task::Home,homeSpots[(i+s.visits)%4]);s.visits++;s.rounds=0;break;
  case Task::Home:
   if(++s.rounds>=3){s.task=Task::ToCorridor;s.aim({0,0,-5.1f});}
   else s.aim(homeSpots[(i+s.visits+s.rounds)%5]);
   s.wait=2.5f+s.pick(16)*.1f;
   break;
  case Task::ToCorridor:traverse(i,1,entry(i)*.99f,Task::Return,{0,0,-15.33f});break;
  case Task::Return:
   traverse(i,0,{0,0,extra+16.45f},Task::Roam,stops[s.pick(10)]);
   s.homeIn=37+s.pick(33);break;
 }
}
const char* banter[][2]={
 {"DOES THIS DOOR GO HOME?","ONLY IF YOU LIVE HERE."},
 {"WHO WANTS A FREE PRANK?","I WILL PASS."},
 {"NEED A BUTTON SEWN ON?","MAYBE A SPARE ONE."},
 {"HAVE YOU SEEN MY FORT?","CHECK UNDER THE PILLOWS."},
 {"IS THIS YOUR ELBOW?","I THINK THAT ONE IS YOURS."},
 {"CAN I DRAW YOU?","GET MY GOOD SIDE."},
 {"READY FOR A NEW ACT?","AFTER A SNACK."},
 {"I ATE THE CONFETTI.","THAT EXPLAINS A LOT."},
 {"CATCH!","RIGHT BACK AT YOU!"},
 {"YOUR TURN!","HEADS UP!"},
 {"THE FLOOR JUST SQUEAKED.","THAT WAS ME."},
 {"RACE YOU TO THE RING?","YOU HAD A HEAD START!"}
};
bool busyInStory(int i){
 if(!story)return false;
 for(int j=beat;j<=min(beat+3,lastBeat);j++){
  if(act[j].npc==i||(j==17&&i==1))return true;
 }
 return false;
}
void meet(int i,int j){
 auto &a=cast[i].mind;auto &b=cast[j].mind;
 int topic=a.pick(4)==0?costume(i)+1:8+a.pick(4);
 if(i==0&&j==1&&!a.visits&&!a.rounds){topic=8;a.rounds++;}
 a.topic=b.topic=topic;a.partner=j;b.partner=i;
 a.chat=b.chat=5.6f;
}
float reachSpeed(int id){
 const float speeds[]={2.65f,3.08f,2.42f,2.09f,2.7f,2.53f,2.91f,3.16f};
 return speeds[id+1];
}
bool reserved(int i){
 auto &s=cast[i].mind;
 return (lan&&i==0)||(s.trip>=0&&s.stage==4);
}
void simulateCast(float dt){
 if(dedicated||lan==2)return;
 outings(dt);
 for(int i=0;i<7;i++){
  if(reserved(i))continue;
  auto &n=cast[i];auto &s=n.mind;if(!s.ready)initialize(i);
  s.cooldown-=dt;s.pause-=dt;s.chat-=dt;s.wait-=dt;s.repath-=dt;
  if(s.partner>=0&&(s.chat<=0||n.follow||cast[s.partner].zone!=n.zone||busyInStory(i)))leaveChat(i);
  if(!n.follow&&s.task==Task::Roam&&!busyInStory(i))s.homeIn-=dt;
 }
 for(int i=0;i<7;i++){
  if(reserved(i))continue;
  auto &n=cast[i];auto &s=n.mind;V old=n.p;
  V d=(player-n.p).flat();
  bool focus=n.zone==zone&&d.len()<1.82f&&abs(n.p.y-player.y)<2.6f;
  auto look=[&](V v){if(v.flat().len()>.04f)n.a=turn(n.a,atan2f(v.x,v.z),dt);};
  if(n.follow&&n.zone==zone){
   V move=(player+dir(i*T/7)*2-n.p).flat();
   if(move.len()>.16f){n.p=n.p+move.unit()*min(move.len(),dt*7);look(move);}
   else look(d);
   if(zone)keepInside(n.p,.61f);
  }else if(s.partner>=0){
   look(cast[s.partner].p-n.p);
  }else if(s.pause>0){
   if(n.zone==zone)look(d);
  }else{
   bool called=story&&scene().npc==i;
   if(called&&n.zone==0){
    if((s.goal-scene().p).len()>.02f){s.task=Task::Roam;s.aim(scene().p);}
   }else if(busyInStory(i)&&n.zone>=2&&s.task!=Task::ToCorridor){
    s.task=Task::ToCorridor;s.aim({0,0,-5.1f});
   }else if(busyInStory(i)&&n.zone==1&&s.task!=Task::Return){
    s.task=Task::Return;s.aim({0,0,-15.33f});
   }else if(s.task==Task::Roam&&s.homeIn<=0&&!busyInStory(i)){
    s.task=Task::ToHall;s.aim({0,0,extra+17.16f});
   }
   float range=(s.goal-n.p.flat()).len();
   if(focus&&s.task==Task::Roam&&!called&&s.homeIn>0&&s.wait>0)look(d);
   else if(range<.28f){
    if(called&&n.zone==0)look(d);
    else arrival(i);
   }else if(s.wait>0){
    if(focus)look(d);
    else if(s.task==Task::Home)look(V{0,0,5.4f}-n.p);
   }else{
    V here=n.p.flat();
    if(s.repath<=0||(s.via-here).len()<.08f){
     s.via=waypoint(here,s.goal,n.zone);s.repath=.62f;
    }
    V step=s.via-here;
    if(step.len()>.01f){
     float speed=s.task==Task::Park?4.65f:called?4.5f:reachSpeed(costume(i));
     V delta=step.unit()*min(step.len(),speed*dt);
     V steer{};
     for(int j=0;j<7;j++)if(i!=j&&cast[j].zone==n.zone){
      V diff=here-cast[j].p.flat();
      if(diff.len()<1.14f&&diff.dot(delta)<0)
       steer=steer+side(atan2f(step.x,step.z))*(1.14f-diff.len());
     }
     V next=here+delta+steer*(dt*1.92f);
     if(!walkable(next,n.zone))next=here+delta;
     if(!walkable(next,n.zone)){
      // Slide along the open face when a diagonal grazes a corner between samples.
      V across=here+V{delta.x,0,0},along=here+V{0,0,delta.z};
      if(abs(delta.x)>.0002f&&walkable(across,n.zone))next=across;
      else if(abs(delta.z)>.0002f&&walkable(along,n.zone))next=along;
      s.repath=0;
     }
     if(walkable(next,n.zone)||!walkable(here,n.zone)){
      n.p=next+up*n.p.y;look(delta);
     }
    }
    if((n.p-old).flat().len()<dt*.22f)s.stuck+=dt;else s.stuck=0;
    if(s.stuck>1.3f){
     if(s.task==Task::Roam||s.task==Task::Home)arrival(i);
     else if(range<1.9f)arrival(i);
     else{s.repath=0;s.wait=.7f;s.stuck=0;}
    }
   }
  }
  if(n.zone==zone&&n.follow){
   float y=surface(n.p,n.p.y+2);n.p.y=max(y,n.p.y-7*dt);
  }else if(s.pause<=0)n.p.y=max(0.f,n.p.y-7*dt);
  n.walk.update(min(.08f,(old-n.p).flat().len()),dt,n.p.y<.04f,-7,costume(i));
 }
 auto freeToChat=[](int i){
  auto &n=cast[i];auto &s=n.mind;
  return !reserved(i)&&!n.follow&&s.partner<0&&s.pause<=0&&s.cooldown<=0&&!busyInStory(i)&&
   (s.task==Task::Roam||s.task==Task::ToRoom||s.task==Task::Return);
 };
 for(int i=0;i<7;i++)if(freeToChat(i)){
  for(int j=i+1;j<7;j++)if(freeToChat(j)&&cast[i].zone==cast[j].zone){
   V x=cast[i].p.flat(),y=cast[j].p.flat();float dist=(x-y).len();
   if(dist>1.78f&&dist<3.36f&&passage(x,y,cast[i].zone)){
    meet(i,j);break;
   }
  }
 }
}
void moveBalls(float dt){
 for(auto &o:balls)if(o.zone==zone){
  V old=o.p;
  o.v.y-=18*dt;o.p=o.p+o.v*dt;
  float h=surface(o.p,old.y-.37f)+.4f;
  if(o.p.y<=h){
   o.p.y=h;o.v.y=abs(o.v.y)>.69f?abs(o.v.y)*.75f:0;o.v=o.v*(1-2.7f*dt);
  }
  if(zone){
   if(abs(o.p.x)>limitX()-.42f)o.v.x*=-.85f;
   if(abs(o.p.z)>limitZ()-.42f)o.v.z*=-.85f;
   keepInside(o.p,.42f);
  }else if(o.p.flat().len()>lawnRadius-.5f||((old.flat().len()<tentRadius)!=(o.p.flat().len()<tentRadius)&&!(o.p.z<0&&abs(o.p.x)<3.74f&&o.p.y<5.1f))){
   V n=o.p.flat().unit();o.p=old;o.v=o.v-n*(1.85f*o.v.dot(n));
  }
  for(auto n:cast)if(n.zone==zone){
   V d=o.p-n.p-up*1.28f;
   if(d.len()<.96f&&d.dot(o.v)<0){o.v=o.v-d.unit()*(1.75f*o.v.dot(d.unit()));o.v.y=5;}
  }
  V d=o.p-player-up*.53f;
  if(d.len()<.87f&&o.v.len()<5)o.v=d.flat().unit()*9+up*5;
 }
}
#ifdef TADC_SERVER
#include "ServerSim.h"
#else
namespace online {void stop();}
#include "LocalGame.h"
#include "Online.h"
void tick(float dt){
 t+=dt;flash-=dt;
 if(hit['M'])mute=!mute;
 stepRides(dt);
 if(ride>=0){rideTick(dt);if(!story)simulateCast(dt);return;}
 if(story&&!dialog&&!zone&&station()>=0&&requiredRide()<0&&!inRange()&&hit['E']){
  firstPerson=false;launch(station());tone(440);return;
 }
 if(!story&&!picker&&!build&&!zone){
  if(hit['G']){player={0,0,-41};
   for(int i=0;i<7;i++)if(cast[i].follow){cast[i].p=player+dir(i*T/7)*2;cast[i].mind={};}
   ground=airReady=true;flying=false;motion={};pulse=vy=0;velocity={};yaw=face=PI;pitch=.1f;say("PARK TO THE LEFT   LAKE TO THE RIGHT");return;}
  if(station()>=0&&hit['E']){firstPerson=false;launch(station());tone(440);return;}
 }
 if(!lan&&hit[VK_TAB]){picker=!picker;cursor=hero+1;return;}
 if(picker){
  int old=cursor;
  cursor=(cursor+8+hit[VK_RIGHT]-hit[VK_LEFT]+hit[VK_DOWN]-hit[VK_UP])%8;
  for(int i=0;i<8;i++)if(hit['1'+i])cursor=i;
  if(cursor!=old)tone(659,1.18f,.064f);
  if(hit[VK_RETURN]){if(hero!=cursor-1){
    for(int i:{hero,cursor-1})if(i>=0){leaveChat(i);cast[i].mind={};}
   }
   hero=cursor-1;picker=false;tone(520);flash=0;}
  return;
 }
 if(!dialog&&!build){
  if(hit['H']){travel(zone==1?0:1);return;}
  if(hit['E']&&portal()>=0){travel(portal());return;}
  if(zone>=2&&hit['Q']){effects[zone-2]=!effects[zone-2];tone(310+(zone-2)*45);return;}
 }
 if(story&&!zone){
  if(!dialog)clockHand+=dt*(2.55f+streak*.35f);
  bool lock=dialog;storyInput();if(ride>=0)return;
  if(lock||dialog)return;
 }
 if(!story&&(dedicated||lan!=2)&&hit['B']){build=!build;if(dedicated&&choice<7)choice=7;}
 if(!story&&hit['V']){flying=!flying;vy=0;say(flying?"FLY   SPACE UP   CTRL DOWN":"WALK MODE");}
 if(hit['R']){if(zone)travel(0);ground=true;airReady=true;pulse=0;motion={};player={0,0,-9};flying=false;velocity={};face=yaw=vy=0;pitch=.22f;}
 if(!story&&!lan&&hit[VK_F5])saveScene();
 if(!story&&!lan&&hit[VK_F9])loadScene();
 yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*dt*2.65f;
 pitch=clamp(pitch+(keys[VK_DOWN]-keys[VK_UP])*dt,-.43f,1.18f);
 V wish=dir(yaw)*(keys['W']-keys['S'])+side(yaw)*(keys['D']-keys['A']);
 if(wish.len()>.1f)face=turn(face,atan2f(wish.x,wish.z),dt);
 velocity=velocity+(wish.unit()*(keys[VK_SHIFT]?10.f:5.8f)-velocity)*min(dt*14,1.f);

 pulse=max(0.f,pulse-dt);
 if(hit[VK_SPACE]&&!flying){
  if(ground){ground=false;vy=9.3f;tone(255);}
  else if(airReady){
   airReady=false;vy=9.3f;motion.fall=-1;
   pulseAt=player+up*.09f;pulse=.32f;tone(472,1.82f,.17f);
  }
 }
 V prev=player;
 if(flying)vy=7.f*(keys[VK_SPACE]-keys[VK_CONTROL]);else vy-=20*dt;
 player=player+velocity*dt+up*(vy*dt);
 player.y=clamp(player.y,0.f,zone?(zone==1?5.25f:3.37f):player.flat().len()<tentRadius?18.f:26.f);
 constrain(player,prev);
 float floor=surface(player,prev.y+.1f);
 ground=!flying&&player.y<=floor&&vy<=0;
 if(ground){
  player.y=floor;vy=0;airReady=true;
  for(auto o:props)if(o.zone==zone&&o.type==9&&footprint(player,o.p,.76f)&&abs(player.y-o.p.y-.23f)<.05f){ground=false;vy=16;tone(175,3,.35f);}
 }
 motion.update((player-prev).flat().len(),dt,ground,vy,hero);
 if(build){
  choice=dedicated?7+(choice-7+6+hit['E']-hit['Q'])%6:(choice+13+hit['E']-hit['Q'])%13;
  if(hit['C'])colorIndex=(colorIndex+1)%8;
  V q=aim();
  if(hit['X']||hit[VK_LBUTTON]){
   if(zone&&(q.y+heightOf(choice)>6.f||abs(q.x)>limitX()-radiusOf(choice)||abs(q.z)>limitZ()-radiusOf(choice)))say("LEAVE SPACE BY THE WALL");
   else if(q.flat().len()>lawnRadius||q.y>18)say("OUT OF BOUNDS");
   else if(lan&&choice==0)say("JAX IS PLAYER TWO");
   else if(choice<7){leaveChat(choice);cast[choice]={q,yaw+PI};cast[choice].zone=zone;cast[choice].mind.pause=8;tone(440);}
   else if(props.size()>=200)say("200 PROPS   REMOVE ONE FIRST");
   else if(dedicated)online::command(1,choice,q);
   else{props.push_back({choice,colorIndex,q,zone});tone(350);}
  }
  if(dedicated&&hit['Z'])online::command(3);
  if(!dedicated&&hit['Z'])for(int i=int(props.size())-1;i>=0;i--)if(props[i].zone==zone){props.erase(props.begin()+i);break;}
  if(dedicated&&hit[VK_DELETE])online::command(2,0,q);
  if(!dedicated&&hit[VK_DELETE]){
   int index=-1;float top=-1;
   for(int i=0;i<int(props.size());i++)if(props[i].zone==zone&&footprint(q,props[i].p,radiusOf(props[i].type))&&props[i].p.y>=top){top=props[i].p.y;index=i;}
   if(index>=0)props.erase(props.begin()+index);
  }
 }
 if(dedicated&&!build&&(hit['X']||hit[VK_LBUTTON])){face=yaw;online::command(4);tone(265,.4f);}
 if(!dedicated&&lan!=2&&!story&&!build&&(hit['X']||hit[VK_LBUTTON])){
  if(balls.size()>=18)balls.erase(balls.begin());
  face=yaw;balls.push_back({player+up*1.25f+dir(yaw)*.79f,dir(yaw)*15+up*(6-8*sinf(pitch)),palette[balls.size()%7],zone});
  tone(265,.4f);
 }
 if(!dedicated)moveBalls(dt);
 simulateCast(dt);
 nearest=-1;float best=3;
 for(int i=0;i<7;i++)if(!reserved(i)&&cast[i].zone==zone){
  float dist=(cast[i].p-player).len();
  if(dist<best){best=dist;nearest=i;}
 }
 if(!story&&!build&&nearest>=0){
  if(hit['E']){leaveChat(nearest);cast[nearest].mind.pause=3;say(costume(nearest)<0?"I THINK I KNOW THIS PLACE.":lines[nearest]);}
  if(dedicated&&lan==1&&hit['F']){online::command(5,nearest);say("FOLLOW REQUEST SENT");}
  if(!dedicated&&lan!=2&&hit['F']){auto &n=cast[nearest];leaveChat(nearest);n.follow=!n.follow;n.mind={};n.mind.pause=n.follow?0:5;say(n.follow?"FOLLOWING YOU":"BACK TO EXPLORING");}
 }
}



void rect(int x,int y,int w,int h,C c){
 for(int j=max(y,0);j<min(H,y+h);j++)for(int i=max(x,0);i<min(x+w,W);i++)pixels[j*W+i]=c;
}
const char *glyph[]={
 "0E11111F111111","1E11111E11111E","0F10101010100F","1E11111111111E","1F10101E10101F","1F10101E101010","0F10101711110F","1111111F111111","1F04040404041F","0702020212120C","11121418141211","1010101010101F","111B1515111111","11191513111111","0E11111111110E","1E11111E101010","0E11111115120D","1E11111E141211","0F10100E01011E","1F040404040404","1111111111110E","11111111110A04","11111115151B11","11110A040A1111","11110A04040404","1F01020408101F",
 "0E11131519110E","040C040404040E","0E11010204081F","1E01010601011E","02060A121F0202","1F10101E01011E","0E10101E11110E","1F010204080808","0E11110E11110E","0E11110F01010E","04040404040004","00000000000606","01010204081010","0000001F000000","0000041F040000"
};
int hexDigit(char c){return c<='9'?c-'0':c-'A'+10;}
void label(int x,int y,const char* s,C c,int scale=1,bool center=false){
 if(center)x-=int(strlen(s)*3*scale);
 for(;*s;s++,x+=6*scale){
  if(*s==':'){rect(x+scale,y+scale,scale,scale,c);rect(x+scale,y+5*scale,scale,scale,c);continue;}
  const char* f=strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!./-+",*s);
  if(!f)continue;
  int i=41-int(strlen(f));
  for(int j=0;j<7;j++){
   int bits=hexDigit(glyph[i][2*j])*16+hexDigit(glyph[i][2*j+1]);
   for(int k=0;k<5;k++)if(bits&(16>>k))rect(x+k*scale,y+j*scale,scale,scale,c);
  }
 }
}
void sign(int x,int y,const char*s,C c,int size){
 for(int i=-2;i<=2;i+=2)for(int j=-2;j<=4;j+=2)label(x+i,y+j,s,ink,size);
 label(x,y+2,s,red,size);label(x,y,s,c,size);
}
bool lineup=false;
int poseTest=-2;
C blend(C a,C b,int k){
 int n=256-k;
 return ((((a&0xff00ff)*n+(b&0xff00ff)*k)>>8)&0xff00ff)|((((a&0xff00)*n+(b&0xff00)*k)>>8)&0xff00);
}
void bulbs(){
 for(int i=0;i<64;i++){
  float a=i*T/64,b=(i+1)*T/64;
  V p=dir(a)*23+up*(5.85f+.62f*cosf(8*a)),q=dir(b)*23+up*(5.85f+.62f*cosf(8*b));
  tube(p,q,.035f,.035f,0x63233b,4);
  tri(p,q,(p+q)*.5f-up*.86f,palette[(i*3)%7]);
  ball(p,.114f,cream);
 }
 for(int j=0;j<2;j++)for(int i=0;i<24;i++){
  V p=dir(T*i/24)*float(26-j*10)+up*(4.4f+j*9.f);
  star(p,.33f, T*i/24+.25f*sinf(t),gold);
 }
}
void finishWorld(){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int i=y*W+x;float z=depth[i];
  int vignette=((x-240)*(x-240)+(y-135)*(y-135)*2)/1600;
  C c=pixels[i];
  if(z>0){
   int fog=clamp(int(6.f/z)-37,0,134);
   if(!zone&&player.x*player.x+player.z*player.z>tentRadius*tentRadius){c=blend(c,0x97dff9,clamp(int(1.33f/z)-27,0,152));fog=0;}
   if(zone==1&&c>0xebe4c0)fog=0;
   c=blend(c,zone==1?0xc95158:0x68417f,zone==1?fog/2:fog);
   if(!zone&&story&&beat<28)c=blend(c,0x19164b,clamp(int(10.f/z)-27,0,beat>=17&&beat<=24?125:96-beat*3));
  }else c=blend(0x4671ef,0x96edff,y*220/H);
  pixels[i]=blend(c,0x1d0c37,vignette);
 }
}
void stage(){
 V q=destination();
 if(beat>=10&&beat<=14){
  V lift=liftPos();
  disc(lift+up*.07f,1.35f,gold,20);
  disc(lift+up*.08f,1.16f,0x573255,20);
  for(float k:{-1.f,1.f}){
   V p=lift+V{1.12f*k,0,0};
   tube(p,p+up*8,.078f,.078f,gold);
   for(int i=0;i<8;i++)ball(p+up*(i+.5f),.11f,cream);
  }
  for(int i=11;i<=13;i++){
   V p=act[i].p;
   C c=i==11?gold:i==12?pink:royal;
   tube(p,p+up*.16f,.59f,.59f,c);
   ball(p+up*.2f,.395f,beat>i?mint:c,.65f);
  }
  V p=act[14].p+V{.78f,.32f,0};
  box(p,.76f,.48f,.41f,ink);
  for(float k:{-1.f,1.f}){
   V reel=p+V{k*.218f,.39f,0};
   tube(reel,reel+dir(0)*.094f,.216f,.216f,0x9892bb);
   ball(reel+dir(0)*.12f,.062f,gold);
  }
 }
 if(beat>=19){
  V echo=beat==lastBeat&&ending==1?V{0,0,-18-extra}:beat>=29&&beat<=42?scene().p+V{2,0,0}:beat>=25?V{0,0,-10}:scene().p;
  echo.y+=1.74f+.14f*sinf(t*2.2f);
  star(echo,.826f,yaw,gold);
  for(float k:{-1.f,1.f})ball(echo+side(yaw)*(.109f*k)-dir(yaw)*.226f+up*.041f,.046f,ink,2);
  for(int j=0;j<9;j++)ball(echo+dir(t+j*T/9)*.91f+up*(.28f*sinf(t*2+j)),.049f,cream);
 }
 if(beat==lastBeat){
  for(int i=0;i<105;i++){
   float h=fmodf(i*1.73f+t*2,7);
   box(player+dir(i*2.4f)*float(i%6+1)+up*(7-h),.083f,.154f,.035f,palette[i%7],t*3+i);
  }
  return;
 }
 if(*sequence()&&beat!=14){
  for(int i=0;i<3;i++){
   V p=scene().p+V{float(i-1)*1.3f,0,2};C c=i==0?gold:i==1?pink:royal;
   tube(p,p+up*.92f,.084f,.084f,wood);
   tube(p+up*.83f,p+up*1.47f,.51f,.23f,c);
   ball(p+up*1.49f,.11f,sun);
  }
 }
 for(int i=0;i<16;i++){
  V a=q+dir(i*T/16+t)*1.12f+up*.184f;
  V b=q+dir((i+1)*T/16+t)*1.12f+up*.184f;
  tube(a,b,.044f,.044f,i%2?gold:white,4);
 }
 if(beat>=19&&beat<=24&&(q-scene().p).len()<1)return;
 float y=scene().npc>=0?3.72f:1.25f;
 star(q+up*(y+.13f*sinf(4*t)),.52f,yaw+.43f*sinf(t*3),sun);
}
void panel(int x,int y,int w,int h,bool focus=false){
 rect(x+2,y+2,w,h,0x0b0924);
 rect(x,y,w,h,focus?0xffdf71:0xb4bad8);
 rect(x,y,w,1,white);rect(x,y,1,h,white);
 rect(x+w-1,y+1,1,h-1,0x737395);rect(x+1,y+h-1,w-1,1,0x737395);
 for(int j=2;j<h-2;j++)
  rect(x+2,y+j,w-4,1,blend(focus?0x365ee6:0x222d88,focus?0x1b1a80:0x090e44,256*j/h));
}
bool speaking(int i){
 auto &s=cast[i].mind;
 return s.partner>=0&&((s.chat>2.8f)==(i<s.partner));
}
void playCatch(){
 for(int i=0;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  if(n.zone!=zone||s.partner<=i||(s.topic!=8&&s.topic!=9))continue;
  auto hand=[](int k){
   auto &a=cast[k];int id=costume(k);
   float h=id<0?1.04f:id==6?2.03f:id==0||id==5?1.61f:1.34f;
   return a.p+up*h+dir(a.a)*.47f;
  };
  float f=clamp((5.6f-s.chat-.5f)/2.3f,0.f,2.f);
  f=1-abs(f-1);
  V q=hand(i)*(1-f)+hand(s.partner)*f+up*(4.67f*f*(1-f));
  ball(q,.211f,ruby);tube(q-up*.038f,q+up*.038f,.2f,.2f,cream);
 }
}
void chatter(){
 if(dialog||paused||build||flash>0)return;
 float best=13.f;int id=-1;V at;
 for(int i=0;i<7;i++)if(cast[i].zone==zone&&speaking(i)){
  auto &n=cast[i];float dist=(player-n.p).len();
  if(dist>best)continue;
  float heights[]={2.48f,3.45f,2.8f,3.42f,2.98f,2.58f,3.45f,2.94f};
  V top=view(n.p+up*heights[costume(i)+1]);
  if(top.z<1)continue;
  V q=project(top);
  if(q.x<10||q.x>=W-10||q.y>H-53||q.y<-45)continue;
  int index=clamp(int(q.y),0,H-1)*W+int(q.x);
  if(depth[index]>q.z*1.3f)continue;
  best=dist;id=i;at=q;
 }
 if(id<0)return;
 const char* line=banter[cast[id].mind.topic][id>cast[id].mind.partner];
 int w=16+int(strlen(line))*6;
 int x=clamp(int(at.x)-w/2,6,W-w-6),y=clamp(int(at.y)-35,story?45:32,178);
 panel(x,y,w,31);label(x+8,y+6,role(id),gold);label(x+8,y+17,line,white);
 for(int k=0;k<6;k++)rect(clamp(int(at.x),x+8,x+w-8)-5+k,y+30+k,11-2*k,1,cream);
}
void gallery(){
 fill_n(depth,W*H,0.f);
 rightV={1,0,0};forwardV={0,0,1};high=up;
 for(int j=0;j<H;j++)rect(0,j,W,1,blend(0x090e32,0x273890,j*215/270));
 for(int x=-24;x<=24;x++)for(int y=160;y<238;y++)rect(338+x*(y-151)/4,y,1,1,0x455cbd);
 for(int y:{160,163,168,176,189,209,236})rect(0,y,W,1,0x5264be);
 panel(3,238,W-6,30);
 rect(20,38,440,1,0x636f9d);rect(20,38,72,1,mint);
 label(21,18,"CHOOSE YOUR CHARACTER",cream,2);
 for(int i=0;i<8;i++){
  int y=49+i*22;bool sel=cursor==i;
  panel(21,y,167,20,sel);
  if(sel)for(int j=0;j<7;j++)rect(10+j,y+4+j,1,13-j*2,gold);
  label(32,y+7,to_string(i+1).c_str(),sel?gold:0xd3a1ed);
  label(55,y+7,who(i-1),sel?white:0xd9c8f2);
  if(i==hero+1)label(136,y+7,"PLAYING",mint);
  else{
   auto &n=cast[i==0?hero:i-1];
   const char* spot=n.follow?"FOLLOWING":n.zone==0?(n.p.flat().len()>tentRadius?"LAWN":"BIG TOP"):n.zone==1?"HALLWAY":n.zone==i+2?"AT HOME":"VISITING";
   label(124,y+7,spot,sel?cream:mint);
  }
 }
 for(int j=-90;j<=90;j++){
  int r=int(sqrtf(float(8100-j*j)));
  rect(338-r,134+j,2*r,1,blend(0x566fe3,0x131452,j+90));
 }
 for(int i=0;i<24;i++){
  float u=T*i/24+t*.16f;
  rect(337+int(96*cosf(u)),133+int(96*sinf(u)),3,3,i%3?0x8495ea:mint);
 }
 float size[]={2.32f,3.39f,2.66f,3.34f,2.81f,2.47f,3.27f,2.86f};
 float h=size[cursor];
 cam={0,h*.51f,h*-1.49f};
 // Shift the projection center instead of viewing faces at an oblique angle.
 portrait=338;
 puppet({},PI+.31f*sinf(t*1.66f),cursor-1);
 portrait=-1;
 label(240,250,"1-8 OR ARROWS   /   ENTER PLAY   /   TAB BACK",mint,1,true);
}
void serverText(char c){
 using namespace online;
 if(c>='A'&&c<='Z')c+=32;
 if(page==1&&host.size()<60&&(isalnum((unsigned char)c)||c=='.'||c=='-'||c==':'))host+=c;
 if(page==2&&code.size()<16&&isxdigit((unsigned char)c))code+=c;
}
void serverKey(int k){
 using namespace online;
 if(k==VK_ESCAPE){
  if(page==3){int back=quick?4:code.empty()?1:2;stop();page=back;}
  else if(page==4)page=0;
  else{--page;code.clear();}
  return;
 }
 if(page==4){
  if(k==VK_UP||k=='W')selected=(selected+servers.size()-1)%servers.size();
  if(k==VK_DOWN||k=='S')selected=(selected+1)%servers.size();
  if(k==VK_RETURN)quickJoin(false);
  if(k=='Q')quickJoin(true);
  if(k=='R')refresh();
  return;
 }
 if(page==3)return;
 string &value=page==1?host:code;
 if(k==VK_BACK&&!value.empty())value.pop_back();
 if(k=='V'&&keys[VK_CONTROL]&&OpenClipboard(nullptr)){
  HANDLE h=GetClipboardData(CF_TEXT);
  if(h){
   auto p=(const char*)GlobalLock(h);
   if(p){
    string raw(p);GlobalUnlock(h);value.clear();
    if(raw.rfind("https://",0)==0)raw.erase(0,8);
    for(char c:raw){if(c=='/')break;serverText(c);}
   }
  }
  CloseClipboard();
 }
 if(k==VK_RETURN){
  if(page==1)code.clear();
  if(page==2&&code.size()!=16){localGame::message="ENTER ALL 16 HEX DIGITS";return;}
  if(!connectServer())localGame::message="CHECK THE SERVER ADDRESS";
 }
}
void serverPanel(){
 using namespace online;
 if(page==4){
  label(240,55,directory?"REFRESHING SERVER LIST":"PUBLIC SERVERS",mint,1,true);
  size_t start=(selected/4)*4;
  for(size_t i=start;i<min(start+4,servers.size());i++){
   int y=71+30*int(i-start);
   panel(73,y,334,25,i==selected);
   string line=to_string(i+1)+"  "+servers[i];
   for(char &c:line)c=char(toupper((unsigned char)c));
   label(84,y+9,line.substr(0,51).c_str(),i==selected?white:cream);
  }
  label(240,198,localGame::message.empty()?"UP / DOWN   ENTER JOIN   Q QUICK JOIN":localGame::message.c_str(),gold,1,true);
  label(240,225,"R REFRESH   ESC BACK",mint,1,true);
  return;
 }
 label(240,54,"DEDICATED SERVER",mint,1,true);
 string address=host;
 for(char &c:address)c=toupper((unsigned char)c);
 for(int i=0;i<2;i++){
  int y=73+i*54;
  label(79,y,i?"CODE / PRIVATE SERVERS ONLY":"SERVER HOSTNAME OR IP",cream);
  panel(78,y+12,324,28,page==i+1);
  string value=i?string(code.size(),'X'):address;
  if(value.size()>48)value=value.substr(value.size()-48);
  if(page==i+1)value+="-";
  label(92,y+22,value.c_str(),white);
 }
 label(240,184,page==3?"CONNECTING...":page==1?"PUBLIC SERVERS JOIN WITHOUT A CODE":"ENTER THE 16 HEX DIGITS FROM YOUR SERVER",mint,1,true);
 label(240,204,localGame::message.c_str(),gold,1,true);
 label(240,229,page==3?"ESC CANCEL":"CTRL V PASTE   ENTER NEXT   ESC BACK",white,1,true);
}

void localMenu(){
 using namespace localGame;
 panel(55,18,370,232);
 label(240,33,"MULTIPLAYER",gold,2,true);
 if(online::page){serverPanel();return;}
 label(240,55,"TWO PLAYERS  /  SANDBOX",mint,1,true);
 const char* entries[]={"HOST LOCAL GAME","JOIN LOCAL GAME","DIRECT CONNECT","QUICK JOIN"};
 for(int row=0;row<4;row++){
  int i=(row+3)%4,y=67+row*26;
  panel(78,y,324,24,option==i);
  label(92,y+8,entries[i],option==i?white:cream);
  label(293,y+8,i==3?"PUBLIC":i==2?"IP / HOST":i?"JAX":"POMNI",i>=2?gold:mint);
 }
 if(typing){
  label(240,176,"HOST IPV4 ADDRESS",cream,1,true);
  label(240,190,(address+"-").c_str(),mint,2,true);
 }else if(option==3){
  label(240,179,"ENTER FIND A GAME   RIGHT SERVER LIST",cream,1,true);
  label(240,195,"NO HOSTING OR CODE NEEDED",mint,1,true);
 }else if(option==2){
  label(240,179,"CONNECT TO A RENDER OR PHYSICAL SERVER",cream,1,true);
  label(240,195,"ONLY PRIVATE SERVERS ASK FOR A CODE",mint,1,true);
 }else{
  label(240,179,option?"ENTER THE HOST IP TO JOIN":"SHARE YOUR LAN IP WITH ONE FRIEND",cream,1,true);
  label(240,195,"FRESH SANDBOX  /  HOST BUILDS  /  NO SAVES",mint,1,true);
 }
 label(240,212,message.c_str(),gold,1,true);
 label(240,231,typing?"ENTER CONNECT   BACKSPACE EDIT   ESC BACK":"UP / DOWN   ENTER SELECT   ESC BACK",white,1,true);
}
void localKey(int k){
 using namespace localGame;
 message.clear();
 if(online::page){serverKey(k);return;}
 if(k==VK_ESCAPE){if(typing)typing=false;else screen=false;return;}
 if(typing){
  if(k==VK_BACK&&!address.empty())address.pop_back();
  if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9)k+='0'-VK_NUMPAD0;
  if(address.size()<15){
   if(k>='0'&&k<='9')address+=char(k);
   if(k==VK_DECIMAL||k==VK_OEM_PERIOD)address+='.';
  }
 }else if(k==VK_UP||k=='W')option=(option+3)%4;
 else if(k==VK_DOWN||k=='S')option=(option+1)%4;
 if(option==3&&k==VK_RIGHT){online::page=4;return;}
 if(k!=VK_RETURN)return;
 if(option==3){online::quickJoin(true);return;}
 if(option==2){online::page=1;return;}
 if(option==1&&!typing){typing=true;return;}
 if(start(option==0)){beginGame();cast[0].zone=-1;if(lan==2){hero=0;player.x=-3;}}
}
void title(){
 if(localGame::screen){localMenu();return;}
 for(int y=0;y<250;y++){
  int end=235+(y<125?y:250-y)/7;
  rect(0,y,end,1,blend(0x0b124e,0x2d3798,y*245/250));
  rect(end,y,4,1,0xef365a);rect(end+4,y,2,1,gold);
  if(y%14<3)rect(end-7,y,3,1,cream);
 }
 label(25,22,"THE AMAZING DIGITAL CIRCUS",cream);
 sign(24,42,"TADC",gold,8);rect(222,57,7,7,gold);rect(222,81,7,7,gold);
 sign(25,107,"SANDBOX",white,5);
 for(int i=0;i<3;i++){
  int y=146+i*29;
  panel(24,y,194,27,mode==i);
  label(122,y+7,i==2?"MULTIPLAYER":i?"STORY MODE":"SANDBOX",mode==i?white:0xd8bde4,2,true);
  if(mode==i)for(int j=0;j<5;j++)rect(34+j,y+9+j,1,9-j*2,cream);
 }
 label(25,237,mode==1?"ENTER NEW STORY   C CONTINUE":"UP / DOWN    ENTER TO PLAY",mint);
 if(!started&&flash>0)label(25,11,note,cream);
 rect(0,250,W,20,ink);label(240,257,"UNOFFICIAL FAN GAME / NOT AFFILIATED WITH GLITCH OR GOOSEWORX",cream,1,true);
}
void storyPanel(){
 const auto &s=scene();
 if(dialog){
  int npc=scene().npc;
  const char* title=npc>=0?role(npc):s.voice;
  const char* one=s.one;const char* two=s.two;
  if(!encore){
   title="THE LOST CHORD";one="OPENING NIGHT. THE LIGHTS DIE. SOMEONE STARTS CLAPPING.";
   two="YOU COUNT EIGHT PERFORMERS ON STAGE. WHO IS IN THE SEATS?";
  }else if(beat==lastBeat){
   if(ending==1){
    title="THE OPEN DOOR";one="ECHO STEPS OUT INTO THE GRASS. YOU CLAP AS IT GOES.";
    two=route==1?"JAX POCKETS THE BROKEN LEVER. TOMORROW IS A SURPRISE.":"A GOLD THREAD WINDS OVER THE HILL. GANGLE LETS IT GO.";
   }else{
    title="THE NINTH BOW";one="ECHO RAISES THE CURTAIN ON A PLAY ABOUT EIGHT PEOPLE.";
    two=route==1?"JAX SITS IN ROW ZERO. HE IS THE FIRST TO STAND AND CHEER.":"GANGLE SEWS A NINTH STAR ON THE CURTAIN. ECHO TAKES A BOW.";
   }
  }
  panel(23,169,434,88);
  label(37,179,title,gold,2);label(37,202,one,white);label(37,215,two,white);
  if(choosing())label(240,237,beat==16?"1  TRUST JAX       2  TRUST GANGLE":"1  OPEN THE DOOR       2  SHARE THE STAGE",mint,1,true);
  else label(343,237,beat==lastBeat?"ENTER   TITLE":"ENTER   NEXT",mint);
  return;
 }
 panel(153,8,174,19);label(240,14,chapter(),cream,1,true);
 V q=destination(),d=q-player;
 float angle=atan2f(d.x,d.z)-yaw;
 int x=clamp(240+int(73*atan2f(sinf(angle),cosf(angle))),16,464);
 for(int i=0;i<6;i++)rect(x-5+i,36+i,11-i*2,1,gold);
 const char* goal=s.goal;
 if(s.npc==hero)goal="FIND POMNI AT THE STAR";
 if((q-s.p).len()>1)goal=onLoft()?"RETURN TO THE BRASS LIFT":"GO THROUGH THE FRONT DOOR";
 char msg[120];sprintf(msg,"%02d/%d   %s   %d M",beat+1,lastBeat,goal,int(d.len()));
 panel(30,227,420,36);label(240,234,msg,white,1,true);
 const char* hint=inRange()?"E   INTERACT":"TURN TO CENTER THE GOLD MARKER";
 if(onLoft()&&(player-liftPos()).len()<2)hint="E   RIDE LIFT";
 if(requiredRide()>=0&&inRange())hint="E  BOARD   /   FINISH A FULL LAP";
 if(beat==14&&!inRange())hint="REVERSE THE THREE SWITCH COLORS";
 if(*sequence()&&inRange()){
  hint=beat==14?"1 GOLD   2 PINK   3 BLUE    /    REVERSE THE SWITCHES":beat==7?"1 GOLD   2 PINK   3 BLUE    /    GOLD BLUE PINK":"1 GOLD   2 PINK   3 BLUE    /    GOLD BLUE PINK GOLD";
  if(beat==32)hint="1 GOLD    2 PINK    3 BLUE    /    BLUE PINK BLUE GOLD";
  if(beat==41)hint="1 GOLD    2 PINK    3 BLUE    /    STAR SUN MOON";
  if(beat==45)hint="1 GOLD    2 PINK    3 BLUE    /    132 THEN ITS MIRROR";
  for(int i=0;sequence()[i];i++)rect(205+i*19,217,15,6,i<melody?mint:ink);
 }
 if((catching()||beat==18)&&inRange()){
  panel(143,198,194,26);
  rect(161,208,158,6,ink);rect(207,208,66,6,gold);
  rect(239+int(79*sinf(clockHand)),204,3,14,white);
  hint=(beat==18||beat==39)?(streak==0?"E ON GOLD    0/3":streak==1?"E ON GOLD    1/3":"E ON GOLD    2/3"):"E ON GOLD TO CATCH THE MEMORY";
 }
 label(240,248,hint,gold,1,true);
}
void parkUI(){
 if(ride>=0){
  panel(119,8,242,21);label(240,15,rideNames[ride],gold,1,true);
  panel(64,231,352,32);
  rect(78,237,324,4,ink);rect(78,237,int(324*progress),4,mint);
  label(240,248,"ARROWS LOOK   C CAMERA   E GET OFF",white,1,true);return;
 }
 int index=station();
 if(index>=0&&!dialog&&(!story||(requiredRide()<0&&!inRange()))){
  char line[60];sprintf(line,cycles[index]?"E  JOIN THE %s":"E  RIDE THE %s",rideNames[index]);
  panel(119,202,242,23);label(240,210,line,gold,1,true);
 }
 if(!outdoors()||dialog||build||story||index>=0)return;
 // Keep the two largest destinations legible at a distance.
 for(int i=0;i<4;i++){
  V v=view(stations[i]+up*2.65f);
  if(v.z<2||v.z>69)continue;
  V q=project(v);
  int x=int(q.x),y=int(q.y)-i%2*18;
  if(x<56||x>=W-56||y<38||y>212)continue;
  if(depth[int(q.y)*W+x]>q.z*1.14f)continue;
  panel(x-49,y-8,98,16);label(x,y-3,rideNames[i],cream,1,true);
 }
}
void drawFrame(){
 focal=(picker||!zone)?253.f:zone==1?183.f:188.f;
 if(picker){gallery();return;}
 fill_n(depth,W*H,0.f);fill_n(pixels,W*H,0x408cfc);
 float a=started?yaw:0,b=started?pitch:.035f;
 rightV=side(a);forwardV=dir(a)*cosf(b)-up*sinf(b);high=dir(a)*sinf(b)+up*cosf(b);
 V target=player+up*((hero==0||hero==2||hero==5)?1.68f:1.31f);
 if(zone>=2)target=target+rightV*.89f+up*.335f;
 if(zone==1)target.y+=.45f;
 cam=target-forwardV*(zone?4.6f:build?6.35f:5.4f);
 if(!started)cam=target-forwardV*3.36f-rightV*1.56f;
 if(poseTest>=-1){
  cam={0,1.61f,-6.45f};rightV={1,0,0};forwardV={0,0,1};high=up;
  fill_n(pixels,W*H,0x30245c);rect(0,198,W,2,0xb587d0);
  for(int i=0;i<6;i++){
   portrait=40+i*80;
   Motion m{};m.phase=.19f*i;m.speed=i<3?5.8f:10;
   if(i==4){m.air=1;m.fall=-.7f;}
   if(i==5){m.speed=0;m.land=.93f;}
   puppet({0,i==4?.53f:0.f,0},2.03f,poseTest,m);
   label(portrait,220,i==4?"JUMP":i==5?"LAND":i==3?"RUN":"WALK",cream,1,true);
  }
  portrait=-1;return;
 }
 if(lineup){
  cam={0,1.7f,-7.5f};rightV={1,0,0};forwardV={0,0,1};high=up;
  fill_n(pixels,W*H,0x544093);
  for(int i=0;i<8;i++){portrait=37+58*i;puppet({},PI,i-1);label(portrait,207,who(i-1),cream,1,true);portrait=-1;}
  label(240,43,"TADC : SANDBOX",gold,2,true);return;
 }
 if(cam.y<.27f)cam.y=.27f;
 if(started){
  V path=cam-target;
  for(float f=.16f;f<=1.01f;f+=.03f){
   V q=target+path*f;
   bool blocked=abs(q.flat().len()-tentRadius)<.23f && !(q.z<0&&abs(q.x)<3.8f&&q.y<5.35f);
   for(auto o:props)if(o.zone==zone&&q.y>o.p.y-.12f&&q.y<o.p.y+heightOf(o.type)+.12f&&footprint(q,o.p,radiusOf(o.type)+.14f))blocked=true;
   if(!zone)for(V v:podiums)if(q.y<v.y+.15f&&(q-v).flat().len()<podiumRadius+.16f)blocked=true;
   if(!zone&&q.flat().len()<.49f&&q.y<8)blocked=true;
   if(zone)blocked=blocked||abs(q.x)>limitX()-1.06f||abs(q.z)>limitZ()-1.06f||q.y>(zone==1?8.5f:6.63f);
   if(zone>=2)for(auto f:fittings)if(over(q,f)&&q.y<f.h+.11f)blocked=true;
   if(!zone)for(float k:{-1.f,1.f})for(float j:{-1.f,1.f})if(q.y<3.4f&&footprint(q,{k*16.7f+j*2.52f,0,13.44f},1.38f))blocked=true;
   if(blocked){cam=target+path*(f-.055f);break;}
  }
 }
 if(ride>=0){
  rideCamera();
  if(firstPerson){
   yaw=face+orbit;pitch=tilt;
   if(ride==3){V slope=track(phaseOf(3)+.1f)-track(phaseOf(3));pitch-=atan2f(slope.y,slope.flat().len());}
   rightV=side(yaw);forwardV=dir(yaw)*cosf(pitch)-up*sinf(pitch);high=dir(yaw)*sinf(pitch)+up*cosf(pitch);
   cam=player+up*(ride==0?2.46f:1.86f)+dir(face)*.26f;
   if(ride==0)cam=cam+side(face)*.74f;
  }
 }
 if(!zone){
  tent();
  if(player.flat().len()<tentRadius+4)bulbs();
  if(story&&ride<0)stage();
 }else if(zone==1)hallway();else bedroom(zone-2);
 for(auto o:props)if(o.zone==zone)prop(o);
 for(auto o:balls)if(o.zone==zone){ball(o.p,.4f,o.c);tube(o.p-up*.047f,o.p+up*.047f,.371f,.371f,white);}
 for(int i=0;i<7;i++){
  auto &n=cast[i];if(n.zone!=zone||(lan&&i==0&&!linked))continue;if(!n.mind.aboard&&!(i==0&&peerRide>=0))disc(n.p+up*.055f,.45f,0x3b2847);
  Motion pose=n.walk;
  if(speaking(i))pose.wave=.73f+.19f*sinf(t*6);
  float nod=speaking(i)?.041f*abs(sinf(t*6)):0;
  puppet(n.p+up*nod,n.a,costume(i),pose);
  if(n.follow)star(n.p+up*3.8f,.18f,yaw,mint);
 }
 playCatch();
 if(pulse>0){
  float progress=1-pulse/.32f;
  for(int j=0;j<12;j++){
   V at=pulseAt+dir(T*j/12)*(.36f+progress*.81f)-up*(progress*.27f);
   star(at,.15f*(1-progress),yaw,j%2?mint:gold);
  }
 }
 if(ride<0)disc(player.flat()+up*(surface(player,player.y+.09f)+.06f),.45f,0x382043);
 if((ride>=0?!firstPerson:(cam-target).len()>1.43f))puppet(player,started?face:PI+.16f,hero,started?motion:Motion{});
 if(build){
  V q=aim()+up*.055f;float r=choice<7?.55f:radiusOf(choice);
  for(int j=0;j<4;j++){
   auto corner=[&](int k){return q+dir(PI/4+k*PI/2)*(1.414f*r);};
   tube(corner(j),corner(j+1),.039f,.039f,mint,4);
   tube(corner(j),corner(j)+up*.48f,.045f,.045f,palette[colorIndex],4);
  }
 }
 finishWorld();
 if(!started){title();return;}
 if(!paused&&!zone)parkUI();
 if(ride>=0&&!paused)return;
 chatter();
 panel(8,8,139,19);label(16,14,build?"BUILD MODE":flying?"FREE FLIGHT":who(hero),gold);
 label(89,14,dedicated?"ONLINE":lan==1?"HOST":lan==2?"GUEST":"TAB CAST",mint);
 if(lan&&!zone&&portal()<0){
  string status=dedicated?(linked?"SERVER  2 / 2":"SERVER  1 / 2"):linked?"LAN  2 / 2":lan==1?"IP  "+localGame::hostIP:"CONNECTING";
  panel(159,8,217,19);label(267,14,status.c_str(),mint,1,true);
 }
 panel(394,8,78,19);label(404,14,"ESC  HELP",cream);
 if(flash>0){rect(88,37,304,18,ink);label(240,43,note,cream,1,true);}
 if(!build&&!dialog&&(zone||portal()>=0)){
  char here[60]="HALLWAY";
  if(zone>=2)sprintf(here,"%s / ROOM",who(zone-3));
  if(zone==0)strcpy(here,"RESIDENCE");
  panel(163,8,156,19);label(241,14,here,gold,1,true);
  char hint[100]="APPROACH A PORTRAIT   /   H BACK TO TENT";
  if(zone>=2)sprintf(hint,"Q %s   /   H HALLWAY",activities[zone-2]);
  int dest=portal();
  if(dest==0)strcpy(hint,"E   RETURN TO THE BIG TOP");
  if(dest==1)strcpy(hint,"E   ENTER HALLWAY");
  if(dest>=2)sprintf(hint,"E   ENTER %s ROOM",who(dest-3));
  if(lan!=2&&nearest>=0&&!story&&dest<0)sprintf(hint,"%s  E TALK   F %s   H EXIT",role(nearest),cast[nearest].follow?"RELEASE":"FOLLOW");
  panel(71,241,338,23);label(240,249,hint,mint,1,true);
 }else if(story)storyPanel();
 else if(build){
  panel(54,221,372,43);rect(62,229,11,11,palette[colorIndex]);
  label(81,230,"Q / E",cream);label(240,227,role(choice),white,2,true);label(363,230,"C COLOR",cream);
  label(240,248,lan?"X PLACE   DEL REMOVE   Z UNDO   B CLOSE":"X PLACE   DEL REMOVE   Z UNDO   F5 SAVE   B CLOSE",mint,1,true);
 }else{
  char str[80]="G GROUNDS   H ROOMS   B BUILD   V FLY   SPACE X2";
  if(outdoors())strcpy(str,"FOLLOW THE PATHS   /   E AT A GOLD RING TO RIDE");
  if(!ground&&airReady)strcpy(str,"SPACE   DOUBLE JUMP");
  if(flying)strcpy(str,"SPACE UP    CTRL DOWN    V LAND    B BUILD");
  if(nearest>=0)sprintf(str,"%s   E TALK   F %s   B BUILD",role(nearest),cast[nearest].follow?"RELEASE":"FOLLOW");
  if(dedicated&&lan==2)strcpy(str,"G GROUNDS   H ROOMS   B BUILD   E INTERACT");
  else if(lan==2)strcpy(str,"G GROUNDS   H ROOMS   V FLY   E INTERACT");
  panel(91,245,298,17);label(240,250,str,mint,1,true);
 }
 if(paused){
  panel(69,19,342,232);
  label(240,34,"TADC : SANDBOX",gold,2,true);
  const char* help[]={"WASD MOVE   SHIFT RUN   SPACE X2 DOUBLE JUMP","ARROWS OR RIGHT DRAG TO LOOK   X THROW","E TALK   F FOLLOW OR RELEASE","V FLY   SPACE UP   CTRL DOWN","B BUILD   Q / E SELECT   C COLOR","X PLACE   DEL REMOVE   Z REMOVE LAST PROP","F5 SAVE   F9 LOAD   R RETURN TO TENT","M SOUND   END QUIT   ESC RESUME"};
  const char* questHelp[]={"THE LOST CHORD","WASD MOVE   SHIFT RUN   SPACE X2 DOUBLE JUMP","ARROWS OR RIGHT DRAG TO LOOK","TAB CHANGE CHARACTER   H HALLWAY","CENTER THE GOLD MARKER TO FIND THE STAR","E INTERACT   ENTER ADVANCE","1 2 3 PLAY BELLS   R RETURN TO TENT","M SOUND   END QUIT   ESC RESUME"};
  string status=dedicated?"DEDICATED SERVER":lan==1?"HOST IP  "+localGame::hostIP:"JOINED  "+localGame::address;
  const char* lanHelp[]={status.c_str(),help[0],"ARROWS OR RIGHT DRAG TO LOOK","G GROUNDS    H ROOMS    E INTERACT","E JOIN OR EXIT A RIDE    V FLY",dedicated?"B BUILD   X THROW   POMNI CAN USE F":lan==1?"F FOLLOW   B BUILD   X THROW":"POMNI CONTROLS BUILDING AND FOLLOWERS","R RETURN TO TENT    T LEAVE SESSION",help[7]};
  for(int i=0;i<8;i++)label(240,61+i*19,lan?lanHelp[i]:story?questHelp[i]:help[i],i==7?mint:cream,1,true);
  label(240,220,story?"T   TITLE / C CONTINUE FROM STORY MENU":"G GROUNDS    H ROOMS    T TITLE",gold,1,true);
 }
}
void render(){
 drawFrame();
 // Ordered 4x4 quantization into a 5:5:5 framebuffer.
 static const int matrix[16]={-4,0,-3,1,2,-2,3,-1,-3,1,-4,0,3,-1,2,-2};
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  C &c=pixels[y*W+x];
  int k=matrix[(x&3)+4*(y&3)];
  auto channel=[&](int s){int v=clamp(int((c>>s)&255)+k,0,255)>>3;return ((v<<3)|(v>>2))<<s;};
  c=channel(16)|channel(8)|channel(0);
 }
}
void paint(HWND w,HDC dc){
 RECT r;GetClientRect(w,&r);int x=r.right,y=r.bottom;
 int width=min(x,y*16/9),height=width*9/16;
 SetStretchBltMode(dc,COLORONCOLOR);
 StretchDIBits(dc,(x-width)/2,(y-height)/2,width,height,0,0,W,H,pixels,&bmi,DIB_RGB_COLORS,SRCCOPY);
}
POINT lastMouse;
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM k,LPARAM l){
 switch(m){
 case WM_DESTROY:PostQuitMessage(0);return 0;
 case WM_KILLFOCUS:fill_n(keys,256,false);fill_n(hit,256,false);if(started){picker=false;paused=true;}return 0;
 case WM_LBUTTONDOWN:hit[VK_LBUTTON]=true;return 0;
 case WM_CHAR:
  if(!started&&localGame::screen&&online::page&&k>=32&&k<127)serverText(char(k));
  return 0;
 case WM_KEYDOWN:
  if(k<256&&!keys[k]){
   keys[k]=true;hit[k]=true;
   if(!started&&localGame::screen){localKey(int(k));fill_n(hit,256,false);return 0;}
   if(k==VK_END&&paused)DestroyWindow(w);
   if(k==VK_ESCAPE){if(picker)picker=false;else if(started)paused=!paused;else DestroyWindow(w);}
   if(k=='T'&&paused){menu();fill_n(hit,256,false);}
   if(!started&&(k==VK_UP||k==VK_DOWN||k=='W'||k=='S')){mode=(mode+((k==VK_UP||k=='W')?2:1))%3;tone(566,1.26f,.075f);}
   if(k=='C'&&!started&&mode==1){resumeStory();fill_n(hit,256,false);}
   if(k==VK_RETURN&&!started){if(mode==2){localGame::option=3;localGame::screen=true;localGame::message.clear();online::refresh();}else beginGame();fill_n(hit,256,false);}
  }return 0;
 case WM_KEYUP:if(k<256)keys[k]=false;return 0;
 case WM_MOUSEMOVE:{
  POINT now{short(LOWORD(l)),short(HIWORD(l))};
  if((k&MK_RBUTTON)&&started&&!paused&&!picker&&!dialog){yaw+=(now.x-lastMouse.x)*.005f;pitch=clamp(pitch+(now.y-lastMouse.y)*.004f,-.43f,1.18f);}
  lastMouse=now;return 0;}
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);paint(w,dc);EndPaint(w,&ps);return 0;}
 }
 return DefWindowProc(w,m,k,l);
}
void snapshot(const char*name){
 render();FILE*f=fopen(name,"wb");BITMAPFILEHEADER h{0x4d42,sizeof(h)+40+sizeof pixels,0,0,sizeof(h)+40};
 fwrite(&h,sizeof h,1,f);fwrite(&bmi.bmiHeader,40,1,f);fwrite(pixels,sizeof pixels,1,f);fclose(f);
}
int testGame(){
 snapshot("TADC-title.bmp");localGame::screen=true;localGame::option=3;snapshot("TADC-local.bmp");
 localKey(VK_RIGHT);snapshot("TADC-public.bmp");localKey(VK_ESCAPE);
 if(online::parseDirectory("# list\nhttps://one.onrender.com/\r\none.onrender.com\ntwo.onrender.com\n127.0.0.1\n").size()!=2)return 218;
 localGame::option=2;localKey(VK_RETURN);if(lan||started||online::page!=1)return 219;snapshot("TADC-server.bmp");online::page=0;localGame::screen=false;localGame::option=0;beginGame();snapshot("TADC-play.bmp");
 lineup=true;snapshot("TADC-cast.bmp");lineup=false;
 poseTest=-1;snapshot("pomni-motion.bmp");poseTest=0;snapshot("jax-motion.bmp");poseTest=-2;
 auto run=[](int n){while(n--){tick(.01f);fill_n(hit,256,false);}};
 hit[VK_SPACE]=true;run(34);if(player.y<1.6f)return 1;run(80);
 keys['W']=true;run(40);keys['W']=false;if(player.z<-8)return 2;
 player=cast[0].p;velocity={};hit['F']=true;run(1);if(!cast[0].follow)return 3;
 hit['R']=hit['B']=hit['X']=true;run(1);if(props.size()!=1)return 4;
 hit['X']=true;run(1);if(aim().y!=3)return 5;
 hit[VK_DELETE]=true;run(1);if(props.size()!=1)return 6;
 hit['Z']=true;run(1);if(!props.empty())return 7;
 choice=9;hit['X']=true;run(1);player=props[0].p+up*.23f;run(49);if(player.y<4)return 8;
 hit['V']=true;keys[VK_SPACE]=true;run(70);keys[VK_SPACE]=false;if(player.y<8)return 9;
 build=false;player={4,10,-9};pitch=.57f;snapshot("TADC-pipes.bmp");
 player={0,0,-19-extra};keys['S']=true;run(100);keys['S']=false;if(player.z>-22-extra)return 10;
 player={0,0,-82};pitch=-.24f;ground=true;airReady=true;pulse=0;face=0;snapshot("TADC-tent.bmp");
 saveFile="TADC-test.tmp";saveScene();props.clear();loadScene();
 if(props.size()!=1||props[0].type!=9)return 11;
 hit['X']=true;run(3);if(balls.size()!=1)return 12;
 hit['R']=true;hit['B']=true;choice=0;hit['X']=true;run(1);
 if((cast[0].p-aim()).len()>.1f)return 13;
 for(int i=0;i<8;i++){
  hit[VK_TAB]=true;run(1);hit['1'+i]=true;run(1);
  if(i==4)snapshot("TADC-select.bmp");
  char file[44];sprintf(file,"TADC-model-%d.bmp",i);snapshot(file);
  hit[VK_RETURN]=true;run(1);if(hero!=i-1||picker)return 14;
  int mask=1<<i;for(int j=0;j<7;j++)mask|=1<<(costume(j)+1);
  if(mask!=255)return 15;
 }
 menu();mode=1;beginGame();snapshot("TADC-story.bmp");
 hit[VK_RETURN]=true;run(1);
 hit['B']=hit['V']=hit['X']=hit['F']=hit[VK_F9]=true;run(1);
 if(build||flying||!balls.empty()||!props.empty())return 16;
 snapshot("TADC-quest.bmp");
 storyFile="test-chord.tmp";
 for(int path=1;path<=2;path++)for(int finale=1;finale<=2;finale++){
  if(!started){mode=1;beginGame();hit[VK_RETURN]=true;run(1);}
  for(int i=0;i<lastBeat;i++){
   if(beat!=i||dialog)return 40+i;
   player=scene().p;velocity={};ground=true;airReady=true;pulse=0;vy=0;
   if(i==11){
    if(path==1&&finale==1){pitch=.34f;snapshot("TADC-loft.bmp");}
    player=liftPos();hit['E']=true;run(1);if(player.y<7.95f)return 80;
    player=scene().p;
   }
   if(requiredRide()>=0){
    int expected=requiredRide();
    hit['E']=true;run(1);if(ride!=expected)return 201;
    run(32);hit['E']=true;run(1);if(ride!=-1||dialog||beat!=i)return 202;
    hit['E']=true;run(1);run(int(tripTimes[expected]*50));
    if(ride!=expected||(player-stations[expected]).len()<1)return 203;
    run(int(tripTimes[expected]*51));
    if(ride!=-1||!dialog)return 204;
   }else if(*sequence()){
    hit['2']=true;run(1);if(melody)return 82;
    for(const char* c=sequence();*c;c++){hit[int(*c)]=true;run(1);}
   }else if(catching()||i==18){
    clockHand=PI/2;hit['E']=true;run(1);if(dialog||streak)return 83;
    for(int j=0;j<((i==18||i==39)?3:1);j++){clockHand=0;hit['E']=true;run(1);}
   }else{hit['E']=true;run(1);}
   if(!dialog)return 90+i;
   if(i==16&&path==1&&finale==1)snapshot("TADC-choice.bmp");
   hit[i==16?'0'+path:i==lastBeat-1?'0'+finale:VK_RETURN]=true;run(1);
   if(i==17){menu();resumeStory();if(beat!=18||route!=path)return 122;}
  }
  if(beat!=lastBeat||ending!=finale||route!=path)return 123;
  hit[VK_RETURN]=true;run(1);
 }
 mode=0;beginGame();
 if(story||hero!=6||props.size()!=1)return 26;
 saveScene();hero=-1;loadScene();if(hero!=6)return 27;
 Motion check;
 for(int i=0;i<50;i++)check.update(.058f,.01f,true,0,-1);
 if(check.speed<5.7f||check.phase<=0)return 30;
 float stopped=check.phase;
 for(int i=0;i<50;i++)check.update(0,.01f,true,0,-1);
 if(check.speed!=0||check.phase!=stopped)return 31;
 for(int i=0;i<30;i++)check.update(.06f,.01f,false,3,-1);
 if(check.air<.95f||check.phase!=stopped)return 32;
 check.update(0,.01f,true,0,-1);
 if(check.land<.75f)return 33;
 menu();mode=1;beginGame();dialog=false;encore=true;beat=5;
 player={-10,0,-6.3f};keys['W']=hit[VK_SPACE]=true;run(60);keys['W']=false;run(35);
 if(player.y<1.39f)return 28;
 keys['W']=keys['A']=hit[VK_SPACE]=true;run(61);keys['W']=keys['A']=false;run(35);
 if(player.y<2.79f||!inRange())return 29;
 player={0,0,17+extra};hit['E']=true;run(1);if(zone!=1)return 130;
 snapshot("TADC-hall.bmp");
 for(int i=0;i<8;i++){
  player=doorPos(i)*1.f;player.x*=.65f;hit['E']=true;run(1);
  if(zone!=i+2||beat!=5)return 131+i;
  hit['Q']=true;run(1);if(!effects[i])return 140+i;
  char n[40];sprintf(n,"TADC-room-%d.bmp",i);snapshot(n);
  player={0,0,-5};hit['E']=true;run(1);if(zone!=1)return 150+i;
 }
 player={0,0,-16};hit['E']=true;run(1);if(zone!=0)return 159;
 menu();mode=0;beginGame();build=false;travel(2);
 choice=7;hit['B']=hit['X']=true;run(1);
 if(props.empty()||props.back().zone!=2)return 160;
 saveScene();props.clear();loadScene();if(props.empty()||props.back().zone!=2)return 161;
 travel(3);if(surface({0,0,1},6)!=0)return 162;
 travel(0);hero=-1;yaw=face=0;player={0,0,10+extra};snapshot("TADC-arch.bmp");
 stored=false;mode=0;t=0;beginGame();
 bool met=false;int entered=0,returned=0,passages=0;
 for(int frame=0;frame<15500;frame++){
  run(1);
  if(frame==159)snapshot("TADC-social.bmp");
  if(frame==389)snapshot("TADC-reply.bmp");
  for(int i=0;i<7;i++){
   auto &n=cast[i];auto &s=n.mind;
   if(!isfinite(n.p.x)||!isfinite(n.a))return 165;
   if(s.partner>=0){
    if(cast[s.partner].mind.partner!=i||cast[s.partner].zone!=n.zone)return 166;
    met=true;
   }
   if(n.zone==1)passages|=1<<i;
   if(n.zone>=2){
    if(n.zone!=i+3)return 167;
    entered|=1<<i;
   }
   if(n.zone==0&&(entered&(1<<i)))returned|=1<<i;
  }
 }
 if(!met||passages!=127)return 168;
 for(int i=0;i<7;i++)if(!(entered&(1<<i)))return 170+i;
 for(int i=0;i<7;i++)if(!(returned&(1<<i)))return 180+i;
 beginGame();hero=0;run(1);cast[0].mind.homeIn=0;
 for(int i=0;i<6000&&cast[0].zone!=2;i++)run(1);
 if(cast[0].zone!=2)return 190;
 travel(2);snapshot("TADC-home.bmp");
 travel(1);run(1950);snapshot("TADC-walking.bmp");
 beginGame();props.push_back({7,2,{0,0,-3},0});
 cast[0].p={0,0,-6};initialize(0);cast[0].mind.aim({0,0,2});cast[0].mind.cooldown=12;
 bool reached=false;FILE *trail=fopen("detour.txt","w");
 for(int i=0;i<700;i++){
  run(1);
  if(trail&&i%25==0)fprintf(trail,"%d %.2f %.2f goal %.2f %.2f\n",i,cast[0].p.x,cast[0].p.z,cast[0].mind.goal.x,cast[0].mind.goal.z);
  if((cast[0].p-V{0,0,2}).len()<.3f)reached=true;
  if(footprint(cast[0].p,{0,0,-3},.9f))return 191;
 }
 if(trail)fclose(trail);
 if(!reached)return 192;
 beginGame();run(145);if(cast[0].mind.partner!=1)return 193;
 player=cast[0].p;hit['F']=true;run(1);
 if(!cast[0].follow||cast[1].mind.partner!=-1)return 194;
 travel(1);run(200);if(cast[0].zone!=zone||!cast[0].follow)return 195;
 for(mode=0;mode<=1;mode++){
  beginGame();dialog=false;encore=true;
  keys[VK_SPACE]=true;hit[VK_SPACE]=true;run(45);
  if(!airReady||player.y<2.f||player.y>2.2f)return 196;
  keys[VK_SPACE]=false;run(1);
  hit[VK_SPACE]=true;run(31);
  if(airReady||player.y<3.8f)return 197;
  float oldSpeed=vy;hit[VK_SPACE]=true;run(1);
  if(vy>=oldSpeed)return 198;
  run(120);if(!airReady||!ground)return 199;
  player={17,0,-13};keys['W']=true;hit[VK_SPACE]=true;run(43);
  hit[VK_SPACE]=true;run(32);keys['W']=false;run(66);
  if(!ground||abs(player.y-2.85f)>.05f)return 200;
 }
 mode=0;beginGame();player={13,0,-17};yaw=.38f;pitch=.13f;
 snapshot("TADC-platforms.bmp");
 player={-12,10,-18};yaw=.51f;pitch=.37f;flying=true;snapshot("TADC-expanded.bmp");
 beginGame();hit['G']=true;run(1);if(!outdoors())return 205;
 flash=0;player={9,4,-40};yaw=2.06f;pitch=.1f;snapshot("park.bmp");
 player={-15,2,-48};yaw=-1.94f;pitch=.14f;snapshot("lake.bmp");
 player={-22,0,-94};yaw=.34f;pitch=-.24f;snapshot("TADC-exterior.bmp");
 for(int i=0;i<4;i++){
  player=stations[i];hit['E']=true;run(1);if(ride!=i)return 210+i;
  run(int(tripTimes[i]*38));char filename[30];
  sprintf(filename,"ride-%d.bmp",i);snapshot(filename);
  hit['C']=true;run(2);sprintf(filename,"pov-%d.bmp",i);snapshot(filename);
  run(int(tripTimes[i]*64));if(ride>=0||(player-stations[i]).len()>.12f)return 214+i;
 }
 mode=0;stored=false;beginGame();
 int seen=0;
 for(int k=0;k<52000&&seen!=15;k++){
  run(1);
  for(int r=0;r<4;r++){
   int together=0;
   for(auto &n:cast)if(n.mind.trip==r&&n.mind.aboard&&n.p.z<-32)together++;
   if(together==2&&!(seen&(1<<r))){
    seen|=1<<r;player=stations[r];hit['E']=true;run(2);
    if(ride!=r)return 220+r;
    if(!r){run(340);snapshot("TADC-company.bmp");}
   }
  }
 }
 if(seen!=15)return 240+seen;
 beginGame();cast[1].follow=true;hit['G']=true;run(1);
 if((cast[1].p-player).len()>3)return 224;
 player=stations[1];cast[1].p=player;hit['E']=true;run(5);
 if(!cast[1].mind.aboard)return 225;
 run(2300);if(cast[1].mind.aboard||!cast[1].follow)return 226;
 return 0;
}
int linkCheck(bool hosting){
 using namespace localGame;
 mode=2;address="127.0.0.1";
 if(!start(hosting,true))return 231;
 Frame invalid{};capture(invalid);invalid.people[0].area=42;
 if(valid(invalid))return 234;
 beginGame();hero=hosting?-1:0;
 if(hosting){props.push_back({8,2,{5,0,1},0});player={1,0,-42};}
 else player={-3,0,-37};
 // Keep the simulation step fixed even on slow CI hosts. Allow the OS to
 // schedule enough frames for the carousel to reach the comparison point.
 auto until=GetTickCount64()+25000;
 int confirmations=0;
 while(GetTickCount64()<until){
  if(!pump())return confirmations>2?0:232;
  stepRides(.01f);if(ride>=0)rideTick(.01f);
  if(linked){
   if(!hosting&&ride<0&&cast[0].p.z==-42&&props.size()==1&&props[0].type==8)launch(2);
   if(hosting&&peerRide==2&&cycles[2]>0&&ride<0)launch(2);
   if(peerRide==2&&ride==2&&cycles[2]>.12f&&(cast[0].p-player).len()>2&&
      (cast[0].p-seat(2,phaseOf(2)+(hosting?T/8:0))).len()<.75f){
    if(++confirmations>10){stop();return 0;}
   }
  }
  Sleep(10);
 }
 return 233;
}
int serverCheck(bool first,bool publicTest=false){
 using namespace online;
 host="127.0.0.1:17346";code="0123456789abcdef";
 if(publicTest){servers={"127.0.0.1:17345",host};quickJoin(true);}
 else if(!connectServer())return 101;
 auto deadline=GetTickCount64()+12500;
 bool sent=false;
 int matched=0;
 while(GetTickCount64()<deadline){
  poll();
  if(!current)return 102;
  if(dedicated){
   if(lan!=(first?1:2))return 103;
   if(!sent){
    if(first)command(1,7,{4,0,-9});
    sent=true;
   }
   if(linked&&props.size()==1&&ride<0){
    player=stations[2];launch(2);
   }
   stepRides(.01f);if(ride>=0)rideTick(.01f);
   if(ride==2&&peerRide==2&&cycles[2]>.09f&&(player-cast[0].p).len()>2)matched++;
   if(matched>=10||(!linked&&matched>2)){stop();Sleep(100);return 0;}
  }
  Sleep(10);
 }
 stop();return 104;
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR cmd,int){
 bmi.bmiHeader={40,W,-H,1,32,BI_RGB,0,0,0,0,0};
 troupe();
 if(strstr(cmd,"--server-one"))return serverCheck(true,strstr(cmd,"--public")!=nullptr);
 if(strstr(cmd,"--server-two"))return serverCheck(false,strstr(cmd,"--public")!=nullptr);
 if(strstr(cmd,"--link-host"))return linkCheck(true);
 if(strstr(cmd,"--link-join"))return linkCheck(false);
 if(strstr(cmd,"--test"))return testGame();
 SetProcessDPIAware();
 WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName="TADCSandbox";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
 wc.hIcon=LoadIcon(inst,MAKEINTRESOURCE(101));
 RegisterClass(&wc);
 int width=min(1280,GetSystemMetrics(SM_CXSCREEN)*85/100);
 RECT r{0,0,width,width*9/16};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 HWND w=CreateWindow(wc.lpszClassName,"TADC : Sandbox",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,inst,nullptr);
 if(!w)return 1;
 HICON small=(HICON)LoadImage(inst,MAKEINTRESOURCE(101),IMAGE_ICON,
     GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
 if(small)SendMessage(w,WM_SETICON,ICON_SMALL,(LPARAM)small);
 WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,22050,44100,2,16,0};
 waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL);
 timeBeginPeriod(1);ULONGLONG prev=GetTickCount64();
 for(;;){
  MSG m;
  while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){
   if(m.message==WM_QUIT){localGame::stop();if(localGame::ready)WSACleanup();if(device){waveOutReset(device);waveOutUnprepareHeader(device,&wh,sizeof wh);waveOutClose(device);}timeEndPeriod(1);return 0;}
   TranslateMessage(&m);DispatchMessage(&m);
  }
  auto now=GetTickCount64();if(now-prev<16){Sleep(1);continue;}
  float dt=min(.065f,(now-prev)*.001f);prev=now;
  online::poll();
  if(lan&&!dedicated&&!localGame::pump()){
   if(lan==1){localGame::drop();cast[0].zone=-1;say("GUEST DISCONNECTED");}
   else{menu();localGame::screen=true;localGame::message="CONNECTION LOST / CHECK HOST IP";}
  }
  if(!started)t+=dt;
  // LAN sessions keep running while either player reads the help screen.
  if(lan&&paused){
   fill_n(hit,256,false);
   while(dt>0){
    float h=min(dt,.01f);t+=h;stepRides(h);
    if(ride>=0)rideTick(h);
    simulateCast(h);dt-=h;
   }
  }
  if(started&&!paused)while(dt>0){float h=min(dt,.01f);tick(h);dt-=h;fill_n(hit,256,false);}
  fill_n(hit,256,false);
  if(!IsIconic(w)){render();HDC dc=GetDC(w);paint(w,dc);ReleaseDC(w,dc);}else Sleep(60);
 }
}
#endif
