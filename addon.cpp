#include "include/kerosene_addon.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <ctime>
namespace fs=std::filesystem;
namespace {
using namespace std;
struct Site { string id,name; double x,y; bool entered; };
vector<Site> sites;
const KeroseneApiV1* api;
fs::path journal;
int radius=500, choice=1;
int tracked=-1;
bool robbed=false;
chrono::steady_clock::time_point started;
void say(const string& s){api->notify(api->context,s.c_str());}
void logline(const string& s){api->log(api->context,KEROSENE_LOG_INFO,s.c_str());}
bool number(const string& s,double& v){
 char* e=nullptr; v=strtod(s.c_str(),&e);
 return e!=s.c_str() && !*e && isfinite(v) && abs(v)<100000;
}
void parse(istream& input){
 sites.clear();
 string line;
 while(getline(input,line)){
  if(line.empty()||line[0]=='#')continue;
  istringstream row(line); string f[9]; bool ok=true;
  for(auto& x:f)if(!getline(row,x,'|')){ok=false;break;}
  if(!ok||f[0].empty()||f[8].empty()||(f[6]!="Shops"&&f[6]!="Gas Stations"))continue;
  if(f[7].find("closed")!=string::npos||f[7].find("demolished")!=string::npos||
     f[7].find("may-not-exist")!=string::npos||f[7].find("under-construction")!=string::npos)continue;
  double x,y;
  if(number(f[1],x)&&number(f[2],y))sites.push_back({f[0],f[8],x,y,f[7]=="enterable"});
 }
}
double dist(int i,const float* p){return hypot(sites[i].x-p[0],sites[i].y-p[1]);}
vector<pair<double,int>> nearby(const float* p){
 vector<pair<double,int>> found;
 for(size_t i=0;i<sites.size();++i){double d=dist(i,p);if(d<=radius)found.emplace_back(d,int(i));}
 sort(found.begin(),found.end());return found;
}
bool position(float* p){
 if(api->get_player_position(api->context,p)!=KEROSENE_OK||!isfinite(p[0])||!isfinite(p[1])){
  say("Player position unavailable"); return false;
 } return true;
}
string describe(int i,double d){
 return sites[i].id+" "+sites[i].name+" ("+to_string(lround(d))+" m)"+(sites[i].entered?"":" [unverified]");
}
void record(const string& action,const float* p=nullptr){
 auto elapsed=chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now()-started).count();
 ostringstream row;
 row<<time(nullptr)<<'\t'<<sites[tracked].id<<'\t'<<action<<'\t'<<elapsed;
 if(p)row<<'\t'<<p[0]<<'\t'<<p[1]<<'\t'<<p[2]<<'\t'<<dist(tracked,p);
 logline("RR "+row.str());
 ofstream out(journal,ios::app);
 if(!(out<<row.str()<<endl))say("Journal unavailable. Check ViceHook.log.");
}
void scan(void*){
 float p[4];if(!position(p))return;
 auto list=nearby(p);
 for(int j=0;j<min(10,int(list.size()));++j)
  logline(to_string(j+1)+". "+describe(list[j].second,list[j].first));
 if(choice>int(list.size())){say(to_string(list.size())+" candidates. Adjust Store # or radius.");return;}
 auto [d,i]=list[choice-1];
 say("#"+to_string(choice)+" of "+to_string(list.size())+": "+describe(i,d));
}
void beginTest(void*){
 if(tracked>=0){say("Finish or cancel your current observation first.");return;}
 float p[4];if(!position(p))return;
 auto list=nearby(p);
 if(choice>int(list.size())||list[choice-1].first>75){say("Select a store within 75 m.");return;}
 tracked=list[choice-1].second;started=chrono::steady_clock::now();robbed=false;
 record("before",p);say("Tracking "+describe(tracked,dist(tracked,p)));
}
void status(void*){
 if(tracked<0){say("No store selected. Use Start Observation.");return;}
 float p[4];if(!position(p))return;
 record("check",p);say(describe(tracked,dist(tracked,p)));
}
void mark(const char* label,bool finish){
 if(tracked<0){say("Start an observation first.");return;}
 float p[4];if(!position(p))return;
 if(dist(tracked,p)>75){say("Return to "+describe(tracked,dist(tracked,p)));return;}
 bool first=string(label)=="robbed";
 if(robbed==first){say(robbed?"Already marked robbed.":"Mark Robbed first.");return;}
 robbed=true;record(label,p);say(sites[tracked].id+" marked "+label);
 if(finish)tracked=-1;
}
void cancel(void*){if(tracked>=0){record("cancel");tracked=-1;say("Observation cancelled");}}
}
namespace rr4 {void guard(unsigned);}
namespace {
void event(void*,const KeroEventV1* e){
 if(!e)return;
 rr4::guard(e->type);
 if(tracked<0)return;
 if(e->type==KEROSENE_EVENT_WANTED_CHANGED&&e->data&&e->data_size>=sizeof(KeroWantedEventV1)){
  auto v=static_cast<const KeroWantedEventV1*>(e->data);
  record("wanted:"+to_string(v->was)+"->"+to_string(v->level));
 }else if(e->type==KEROSENE_EVENT_SAVE_DONE)record("autosave");
 else if(e->type==KEROSENE_EVENT_PLAYER_SPAWNED)record("spawn");
}
}
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "live.hpp"
template<typename T> T resolveHook(HMODULE module,const char* name){
 auto addr=GetProcAddress(module,name);
 T fn{};
 static_assert(sizeof(fn)==sizeof(addr));
 std::memcpy(&fn,&addr,sizeof(fn));
 return fn;
}
live::Hook getHook(){
 auto module=GetModuleHandleW(L"ViceHook.dll");
 if(!module)return {};
 live::Hook h{};
 h.version=resolveHook<decltype(h.version)>(module,"getGameVersion");
 h.known=resolveHook<decltype(h.known)>(module,"gameStoryKnown");
 h.scripts=resolveHook<decltype(h.scripts)>(module,"scriptList");
 h.exists=resolveHook<decltype(h.exists)>(module,"nativeExists");
 h.init=resolveHook<decltype(h.init)>(module,"nativeInit");
 h.push=resolveHook<decltype(h.push)>(module,"nativePush64");
 h.call=resolveHook<decltype(h.call)>(module,"nativeCall");
 return h;
}
#include "runtime.hpp"
#include "operations.hpp"
extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* o){
 if(!o)return KEROSENE_BAD_ARG;
 o->abi_major=1;o->abi_minor=3;
 snprintf(o->id,sizeof o->id,"io.github.rollingkeyboard.robberyreset");
 snprintf(o->name,sizeof o->name,"Illegal Operations");
 snprintf(o->version,sizeof o->version,"0.4.0"); return KEROSENE_OK;
}
extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* a){
 if(!a||a->abi_major!=1||a->abi_minor<3||!KEROSENE_API_HAS(a,get_player_position)||!a->get_player_position||
 !a->get_data_dir||!a->menu_create||!a->add_action||!a->add_int||!a->add_list||!a->add_link||!a->log||!a->notify)return KEROSENE_UNSUPPORTED_ABI;
 api=a;tracked=-1;robbed=false;
 char data[4096]={};void* c=a->context;
 if(a->get_data_dir(c,data,sizeof data)!=KEROSENE_OK)return KEROSENE_ERROR;
 fs::path dir=fs::u8path(data);if(dir.filename().empty())dir=dir.parent_path();
 journal=dir/"observations.tsv";
 ifstream in(dir.parent_path().parent_path()/"locations.txt");parse(in);
 ops::loadNotes(dir);
 auto mainPage=a->menu_create(c,"Illegal Operations");
 if(!mainPage||!ops::build(a,mainPage))return KEROSENE_ERROR;
 if(!sites.empty()){
 auto m=a->menu_create(c,"Nearby Stores");
 if(!m||!a->add_link(c,mainPage,"Nearby Stores","Search local shops and gas stations by radius.",m))return KEROSENE_ERROR;
 if(!a->add_int(c,m,"Radius","2D map distance.",500,50,2000,50,"%d m",[](void*,int32_t v){radius=v;},nullptr)||
 !a->add_int(c,m,"Store #","Rank by current distance. Scan again after moving.",1,1,10,1,"%d",[](void*,int32_t v){choice=v;},nullptr))return KEROSENE_ERROR;
 auto add=[&](const char* n,const char* d,KeroActionFn fn){return a->add_action(c,m,n,d,fn,nullptr);};
 if(!add("Scan Nearby","Candidates only. See ViceHook.log for up to ten.",scan)||
 !add("Start Observation","Lock the selected nearby marker before a test.",beginTest)||
 !add("Mark Robbed","Record your observation. No game state is changed.",[](void*){mark("robbed",false);})||
 !add("Check Distance","Log position relative to the locked store.",status)||
 !add("Mark Unavailable","Record a failed retry at this store.",[](void*){mark("unavailable",false);})||
 !add("Mark Available Again","Record a successful retry and end tracking.",[](void*){mark("available",true);})||
 !add("Cancel Observation","Stop tracking this store.",cancel))return KEROSENE_ERROR;
 }
 rr4::pending={};rr4::later={};rr4::saving=false;
 rr4::enabled=a->register_tick&&a->subscribe&&a->register_tick(c,rr4::tick,nullptr)==KEROSENE_OK;
 if(a->subscribe)for(auto type:{KEROSENE_EVENT_WANTED_CHANGED,KEROSENE_EVENT_SAVE_DONE,KEROSENE_EVENT_PLAYER_SPAWNED,
      KEROSENE_EVENT_SAVE_STARTED,KEROSENE_EVENT_MISSION_STARTED,KEROSENE_EVENT_EFFECTS_OFF})
 if(a->subscribe(c,type,event,nullptr)<=0){rr4::enabled=false;logline("Event unavailable: "+to_string(type));}
 logline(std::string("RR4 runtime checks ")+(rr4::enabled?"available":"disabled"));
 logline("RR4 Illegal Operations 0.4.0 ready: 5 Kolt and 3 Kingfishers locations, "+to_string(sites.size())+" store candidates, experimental live timers");
 return KEROSENE_OK;
}
