// Private IPv4, two Windows clients running the same build. The host owns
// world state. Only pose and ride requests are accepted from the visitor.
namespace localGame {
constexpr int port=42842;
SOCKET listener=INVALID_SOCKET,peer=INVALID_SOCKET;
bool connecting=false,ready=false,screen=false,typing=false;
int option=0;
string address,hostIP,message;
ULONGLONG lastRx=0,lastTx=0;
struct Pose {V p;float angle;Motion m;int area,partner,topic;float chat;};
struct Frame {
 unsigned version;
 int riding;
 float clocks[4];
 Pose people[7];
 int count;
 Prop items[200];
 int ballCount;
 Toss thrown[18];
};
static_assert(sizeof(Pose)==56 && sizeof(Prop)==24 && sizeof(Toss)==32);
Frame incoming{},outgoing{};
int received=0,pending=0;
bool local(in_addr addr){
 unsigned a=ntohl(addr.s_addr);
 return a>>24==10||a>>24==127||a>>20==0xac1||a>>16==0xc0a8||a>>16==0xa9fe;
}
string findIP(){
 char name[256]{};
 addrinfo hints{},*list=nullptr;hints.ai_family=AF_INET;
 string result="127.0.0.1";
 if(!gethostname(name,sizeof name)&&!getaddrinfo(name,nullptr,&hints,&list)){
  for(auto p=list;p;p=p->ai_next){
   auto a=reinterpret_cast<sockaddr_in*>(p->ai_addr)->sin_addr;
   if(local(a)&&ntohl(a.s_addr)>>24!=127){result=inet_ntoa(a);break;}
  }
  freeaddrinfo(list);
 }
 return result;
}
void drop(){
 if(peer!=INVALID_SOCKET)closesocket(peer);
 peer=INVALID_SOCKET;linked=connecting=false;peerRide=-1;
 received=pending=0;lastTx=0;
}
void stop(){
 drop();
 if(listener!=INVALID_SOCKET)closesocket(listener);
 listener=INVALID_SOCKET;lan=0;screen=typing=false;
}
SOCKET openSocket(){
 SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
 u_long on=1;
 if(s!=INVALID_SOCKET&&ioctlsocket(s,FIONBIO,&on)){closesocket(s);return INVALID_SOCKET;}
 return s;
}
bool start(bool hosting,bool loop=false){
 if(!ready){WSADATA w{};ready=WSAStartup(MAKEWORD(2,2),&w)==0;}
 if(!ready){message="NETWORK UNAVAILABLE";return false;}
 sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);
 message.clear();
 if(hosting)hostIP=loop?"127.0.0.1":findIP();
 if(inet_pton(AF_INET,(hosting?hostIP:address).c_str(),&a.sin_addr)!=1||!local(a.sin_addr)){
  message="ENTER A PRIVATE IPV4 ADDRESS";return false;
 }
 if(hosting){
  listener=openSocket();
  if(listener==INVALID_SOCKET||bind(listener,(sockaddr*)&a,sizeof a)||listen(listener,1)){
   stop();screen=true;message="CANNOT HOST ON PORT 42842";return false;
  }
  lan=1;
 }else{
  peer=openSocket();
  if(peer==INVALID_SOCKET){message="NETWORK UNAVAILABLE";return false;}
  connecting=connect(peer,(sockaddr*)&a,sizeof a)!=0;
  if(connecting&&WSAGetLastError()!=WSAEWOULDBLOCK){drop();message="HOST UNREACHABLE";return false;}
  lastRx=GetTickCount64();lan=2;
 }
 screen=typing=false;return true;
}
bool bounded(float v,float limit){return isfinite(v)&&abs(v)<=limit;}
bool validPoint(V v){return bounded(v.x,256)&&bounded(v.z,256)&&bounded(v.y,256);}
bool areaOK(int z){return z>=0&&z<=9;}
bool valid(const Frame &f){
 if(f.version!=0x54414403||f.riding < -1||f.riding>3)return false;
 for(float u:f.clocks)if(!(u>=0&&u<=1))return false;
 for(int i=0;i<(lan==1?1:7);i++){
  auto &p=f.people[i];auto &m=p.m;
  if(!validPoint(p.p)||!bounded(p.angle,100000)||!areaOK(p.area)||
     !bounded(m.wave,10)||!bounded(m.phase,100000)||!bounded(m.speed,12)||
     !bounded(m.air,2)||!bounded(m.fall,10)||!bounded(m.land,2)||
     p.partner< -1||p.partner>=7||p.topic<0||p.topic>=int(sizeof(banter)/sizeof(*banter))||!bounded(p.chat,10))return false;
 }
 if(lan==1)return true;
 if(f.count<0||f.count>200||f.ballCount<0||f.ballCount>18)return false;
 for(int i=0;i<f.count;i++){
  auto &o=f.items[i];
  if(!areaOK(o.zone)||!validPoint(o.p)||o.type<7||o.type>12||o.color<0||o.color>=8)return false;
 }
 for(int i=0;i<f.ballCount;i++){
  auto &o=f.thrown[i];if(!areaOK(o.zone)||!validPoint(o.p)||!validPoint(o.v))return false;
 }
 return true;
}
void capture(Frame &f){
 f.version=0x54414403;f.riding=ride;copy_n(cycles,4,f.clocks);
 f.people[0]={player,face,motion,zone,-1,0,0};
 if(lan!=1)return;
 for(int i=1;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  f.people[i]={n.p,n.a,n.walk,n.zone,s.partner,s.topic,max(0.f,s.chat)};
 }
 f.count=int(props.size());copy(props.begin(),props.end(),f.items);
 f.ballCount=int(balls.size());copy(balls.begin(),balls.end(),f.thrown);
}
void applyFrame(const Frame &f){
 int r=f.riding;
 if(lan==1&&r>=0&&r!=peerRide&&!cycles[r])cycles[r]=max(.00001f,f.clocks[r]);
 peerRide=r;
 for(int i=0;i<(lan==1?1:7);i++){
  auto &p=f.people[i];auto &n=cast[i];
  n.p=p.p;n.zone=p.area;n.walk=p.m;n.a=p.angle;
  n.mind.partner=p.partner;n.mind.topic=p.topic;n.mind.chat=p.chat;
 }
 if(lan==2){
  for(int j=0;j<4;j++)if(j!=ride||f.clocks[j]>0)cycles[j]=f.clocks[j];
  props.assign(f.items,f.items+f.count);balls.assign(f.thrown,f.thrown+f.ballCount);
 }
 linked=true;
}
bool pump(){
 auto now=GetTickCount64();
 if(peer==INVALID_SOCKET){
  sockaddr_in a{};int size=sizeof a;
  peer=accept(listener,(sockaddr*)&a,&size);
  if(peer==INVALID_SOCKET)return true;
  if(!local(a.sin_addr)){drop();return true;}
  lastRx=now;
 }
 if(now-lastRx>6000)return false;
 if(connecting){
  fd_set good,bad;FD_ZERO(&good);FD_ZERO(&bad);FD_SET(peer,&good);FD_SET(peer,&bad);
  timeval timeout{};
  if(select(0,nullptr,&good,&bad,&timeout)<0||FD_ISSET(peer,&bad))return false;
  if(!FD_ISSET(peer,&good))return true;
  connecting=false;
 }
 for(int j=0;j<8;j++){
  int n=recv(peer,(char*)&incoming+received,sizeof(Frame)-received,0);
  if(n==SOCKET_ERROR&&WSAGetLastError()==WSAEWOULDBLOCK)break;
  if(n<=0)return false;
  received+=n;
  if(received==sizeof(Frame)){
   if(!valid(incoming))return false;
   applyFrame(incoming);received=0;lastRx=now;
  }
 }
 if(!pending&&now-lastTx>=33){capture(outgoing);pending=sizeof(Frame);lastTx=now;}
 if(pending){
  int n=send(peer,(char*)&outgoing+sizeof(Frame)-pending,pending,0);
  if(n==SOCKET_ERROR)return WSAGetLastError()==WSAEWOULDBLOCK;
  pending-=n;
 }
 return true;
}
}
