// Compiled instead of the Windows frontend by -DTADC_SERVER.
#include "Wire.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
namespace localGame {void stop(){}}
using namespace localGame;

struct Slot {
 Input last{};
 bool live=false;
 void update(Input in,int slot){
  Frame check{};
  check.version=in.version;check.riding=in.riding;check.people[0]=in.person;
  if(!valid(check,true)||in.person.partner!=-1||!bounded(in.pitch,2)){
   if(!slot&&live)for(auto &n:cast)if(n.follow){n.follow=false;n.mind={};}
   live=false;last={};return;
  }
  auto &p=in.person;
  if(!slot){player=p.p;zone=p.area;}
  else{cast[0].p=p.p;cast[0].zone=p.area;}
  int r=in.riding;
  if(r>=0&&(!live||last.riding!=r)&&p.area==0){
   if(!cycles[r])cycles[r]=.00001f;
   if(!slot)boardParty(r,stations[r]);
  }
  if(!slot&&live&&(last.person.area!=p.area||(last.person.p-p.p).len()>18)&&r<0){
   for(int i=1;i<7;i++)if(cast[i].follow&&!cast[i].mind.aboard){
    cast[i].zone=p.area;cast[i].p=p.p+dir(i*T/7)*2;
   }
  }
  if(in.seq&&in.seq!=last.seq){
   V q=in.target;
   bool close=validPoint(q)&&(q-p.p).len()<14&&q.flat().len()<=lawnRadius&&q.y>=0&&q.y<=18;
   if(in.action==1&&close&&in.type>=7&&in.type<=12&&in.color>=0&&in.color<8&&props.size()<200){
    if(!p.area||(abs(q.x)<=6&&abs(q.z)<=15&&q.y+heightOf(in.type)<=6))
     props.push_back({in.type,in.color,q,p.area});
   }else if(in.action==2&&close){
    int index=-1;float top=-1;
    for(int i=0;i<int(props.size());i++)if(props[i].zone==p.area&&footprint(q,props[i].p,radiusOf(props[i].type))&&props[i].p.y>=top){
     top=props[i].p.y;index=i;
    }
    if(index>=0)props.erase(props.begin()+index);
   }else if(in.action==3){
    for(int i=int(props.size())-1;i>=0;i--)if(props[i].zone==p.area){props.erase(props.begin()+i);break;}
   }else if(in.action==4){
    if(balls.size()>=18)balls.erase(balls.begin());
    V d=dir(p.angle);
    balls.push_back({p.p+up*1.25f+d*.79f,d*15+up*(6-8*sinf(in.pitch)),palette[balls.size()%7],p.area});
   }else if(!slot&&in.action==5&&in.type>0&&in.type<7){
    auto &n=cast[in.type];
    if(n.zone==zone&&(n.p-player).len()<4&&!reserved(in.type)){
     leaveChat(in.type);n.follow=!n.follow;n.mind={};
    }
   }
  }
  live=true;last=in;
 }
};
int main(){
#ifdef _WIN32
 _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
#endif
 lan=1;beginGame();Slot slots[2];Input input[2];
 while(fread(input,sizeof input,1,stdin)==1){
  for(int i=0;i<2;i++)slots[i].update(input[i],i);
  if(!slots[1].live)cast[0].zone=-1;
  if(!slots[0].live){player={0,0,-9};zone=0;}
  for(int step=0;step<4;step++){
   constexpr float dt=.01f;
   t+=dt;stepRides(dt);simulateCast(dt);
   int before=zone;
   for(int z=0;z<10;z++){zone=z;moveBalls(dt);}
   zone=before;
  }
  Frame f{};f.version=0x54414403;
  copy_n(cycles,4,f.clocks);
  for(int i=1;i<7;i++){
   auto &n=cast[i];auto &s=n.mind;
   f.people[i]={n.p,n.a,n.walk,n.zone,s.partner,s.topic,max(0.f,s.chat)};
  }
  f.count=int(props.size());copy(props.begin(),props.end(),f.items);
  f.ballCount=int(balls.size());copy(balls.begin(),balls.end(),f.thrown);
  for(int i=0;i<2;i++){
   auto &other=slots[1-i];
   f.people[0]=other.last.person;
   f.riding=other.live?other.last.riding:-1;
   if(!other.live)f.people[0].partner=-1;
   if(fwrite(&f,sizeof f,1,stdout)!=1)return 1;
  }
  fflush(stdout);
 }
}
