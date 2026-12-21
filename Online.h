// A single background worker handles blocking WinHTTP calls. Only the
// game thread reads or mutates gameplay state.
namespace online {
using localGame::Input;
using localGame::Frame;
struct Session {
 string name,code;
 INTERNET_PORT port=443;
 bool tls=true;
 atomic<bool> cancel{false};
 atomic<int> status{0};
 mutex guard;
 Input send{};
 Frame received{};
 bool fresh=false,present=false;
};
shared_ptr<Session> current;
string host,code;
int page=0;
const char *firstPublic="tadc-server-1.onrender.com";
vector<string> servers{firstPublic},attempts;
size_t nextAttempt=0,selected=0;
bool quick=false;
struct Directory {
 vector<string> hosts;
 atomic<bool> done{false};
};
shared_ptr<Directory> directory;
unsigned sequence=0;
Input action{};
struct Handle{
 HINTERNET h;
 ~Handle(){if(h)WinHttpCloseHandle(h);}
};
// The directory contains hostnames only. Never forward a player's private
// join code when trying the public list, including on automatic retries.
vector<string> parseDirectory(const string &text){
 vector<string> result;
 for(size_t pos=0;pos<text.size()&&result.size()<32;){
  size_t end=text.find('\n',pos);
  string line=text.substr(pos,end-pos);
  pos=end==string::npos?text.size():end+1;
  if(!line.empty()&&line.back()=='\r')line.pop_back();
  if(line.rfind("https://",0)==0)line.erase(0,8);
  if(!line.empty()&&line.back()=='/')line.pop_back();
  for(auto &c:line)c=char(tolower((unsigned char)c));
  if(line.empty()||line.size()>60||line.front()=='.'||line.find('.')==string::npos||
     line.find("..")!=string::npos||line.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-")!=string::npos||
     !isalpha((unsigned char)line.back())||line.substr(line.size()>6?line.size()-6:0)==".local")continue;
  if(find(result.begin(),result.end(),line)==result.end())result.push_back(line);
 }
 return result;
}
void refresh(){
 if(directory)return;
 directory=make_shared<Directory>();
 thread([](shared_ptr<Directory> d){
  Handle session{WinHttpOpen(L"TADC/3",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0)};
  if(session.h){
   WinHttpSetTimeouts(session.h,2500,3000,3000,5000);
   Handle conn{WinHttpConnect(session.h,L"raw.githubusercontent.com",443,0)};
   Handle req{conn.h?WinHttpOpenRequest(conn.h,L"GET",L"/kradenlabs/tadc-ss/main/public-servers.txt",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE):nullptr};
   DWORD status=0,size=sizeof status,policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
   if(req.h&&WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)&&
      WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)&&WinHttpReceiveResponse(req.h,nullptr)&&
      WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr)&&status==200){
    string body;char buf[1024];DWORD got;
    while(body.size()<=8192&&WinHttpReadData(req.h,buf,sizeof buf,&got)){
     if(!got){d->hosts=parseDirectory(body);break;}
     body.append(buf,got);
    }
   }
  }
  d->done=true;
 },directory).detach();
}
void worker(shared_ptr<Session> s){
 Handle session{WinHttpOpen(L"TADC/2",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0)};
 if(!session.h){s->status=-1;return;}
 WinHttpSetTimeouts(session.h,5000,7000,7000,90000);
 wstring name(s->name.begin(),s->name.end());
 Handle conn{WinHttpConnect(session.h,name.c_str(),s->port,0)};
 if(!conn.h){s->status=-1;return;}
 unsigned char response[sizeof(Frame)+2]{};
 DWORD length=0;
 auto post=[&](const wchar_t* path,const string &token,Input *body=nullptr)->int{
  Handle req{WinHttpOpenRequest(conn.h,L"POST",path,nullptr,nullptr,nullptr,s->tls?WINHTTP_FLAG_SECURE:0)};
  if(!req.h)return 0;
  DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  if(!WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)))return 0;
  wstring auth=L"Content-Type: application/octet-stream\r\n";
  if(!token.empty())auth+=L"Authorization: Bearer "+wstring(token.begin(),token.end())+L"\r\n";
  DWORD n=body?sizeof(Input):0,status=0,size=sizeof(status);
  if(!WinHttpSendRequest(req.h,auth.c_str(),-1L,body,n,n,0)||!WinHttpReceiveResponse(req.h,nullptr)||
     !WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr))return 0;
  length=0;
  while(length<sizeof response){
   DWORD got=0;
   if(!WinHttpReadData(req.h,response+length,sizeof(response)-length,&got))return 0;
   if(!got)break;
   length+=got;
  }
  return int(status);
 };
 int rc=post(L"/v1/join",s->code);
 if(rc!=200||length!=33||(response[0]!='1'&&response[0]!='2')){
  s->status=rc==403?-2:rc==409?-3:-1;return;
 }
 string token((char*)response+1,32);
 WinHttpSetTimeouts(session.h,5000,5000,5000,7000);
 s->status=response[0]-'0';
 while(!s->cancel){
  auto start=GetTickCount64();
  Input in;
  {lock_guard<mutex> lock(s->guard);in=s->send;}
  if(in.version){
   rc=post(L"/v1/play",token,&in);
   if(rc==200&&length>=421&&length<=sizeof(Frame)+1){
    Frame frame{};
    memcpy(&frame,response+1,length-1);
    if(!localGame::valid(frame)||length!=1u+(frame.ballCount?5224u+frame.ballCount*32u:420u+frame.count*24u)){
     s->status=-4;break;
    }
    lock_guard<mutex> lock(s->guard);
    s->received=frame;s->present=response[0]!=0;s->fresh=true;
   }else if(rc!=204){s->status=-1;break;}
  }
  auto elapsed=GetTickCount64()-start;
  if(elapsed<40)Sleep(DWORD(40-elapsed));
 }
 post(L"/v1/leave",token);
}
void stop(){
 if(current)current->cancel=true;
 current.reset();dedicated=false;page=0;action={};sequence=0;quick=false;attempts.clear();code.clear();
}
bool connectServer(){
 auto s=make_shared<Session>();
 auto sep=host.find(':');
 s->name=host.substr(0,sep);s->code=code;
 if(s->name.empty()||s->name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-")!=string::npos)return false;
 in_addr a{};
 if(s->name=="localhost"||(inet_pton(AF_INET,s->name.c_str(),&a)==1&&localGame::local(a))){
  s->tls=false;s->port=10000;
 }
 if(sep!=string::npos){
  string port=host.substr(sep+1);
  if(port.empty()||port.size()>5||port.find_first_not_of("0123456789")!=string::npos)return false;
  int n=atoi(port.c_str());if(n<1||n>65535)return false;s->port=n;
 }
 if(!code.empty()&&code.size()!=16)return false;
 current=s;page=3;thread(worker,s).detach();return true;
}
bool tryNext(){
 while(nextAttempt<attempts.size()){
  host=attempts[nextAttempt++];code.clear();
  if(connectServer())return true;
 }
 return false;
}
void quickJoin(bool all){
 selected=min(selected,servers.size()-1);
 attempts=all?servers:vector<string>{servers[selected]};
 nextAttempt=0;quick=true;
 if(!tryNext()){quick=false;page=4;localGame::message="NO AVAILABLE SERVERS";}
}
void command(int kind,int type=0,V target={}){
 action.seq=++sequence;action.action=kind;action.type=type;action.target=target;
 action.pitch=pitch;action.color=colorIndex;
}
void poll(){
 if(directory&&directory->done){
  if(!directory->hosts.empty())servers=directory->hosts;
  selected=min(selected,servers.size()-1);directory.reset();
 }
 if(!current)return;
 auto &s=*current;
 int state=s.status;
 if(!state)return;
 if(state<0){
  bool listed=quick&&!started,empty=s.code.empty();
  if(listed&&tryNext())return;
  if(started)menu();else stop();
  localGame::screen=true;page=listed?4:state==-2?2:1;
  localGame::message=state==-2?(listed?"SERVER IS PRIVATE":empty?"PRIVATE SERVER / ENTER CODE":"INCORRECT CODE"):state==-3?"SERVER FULL":state==-4?"CHECK SERVER VERSION":"SERVER UNREACHABLE";
  return;
 }
 if(!dedicated){
  dedicated=true;lan=state;mode=2;beginGame();hero=lan==2?0:-1;
  if(lan==2)player.x=-3;
  cast[0].zone=-1;localGame::screen=false;page=0;
  choice=7;code.clear();fill_n(hit,256,false);
 }
 lock_guard<mutex> lock(s.guard);
 s.send=action;s.send.version=0x54414403;s.send.riding=ride;
 s.send.person={player,face,motion,zone,-1,0,0};
 if(s.fresh){
  localGame::applyFrame(s.received);linked=s.present;s.fresh=false;
  if(!linked)cast[0].zone=-1;
 }
}
}
