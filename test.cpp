#include <windows.h>
#include "include/kerosene_addon.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <map>
namespace fs=std::filesystem;
using namespace std;
static map<string,KeroActionFn> actions;
static map<unsigned,KeroEventFn> events;
static string dir,last;
static bool ready=false;
static float x=-1992.7f,y=-5344.9f;
static KeroIntFn selectSite[5]; static unsigned menu=0,reads=0;
int main(int argc,char** argv){
 assert(argc==2);
 auto lib=LoadLibraryW(L".\\RobberyReset.asi");assert(lib);
 auto init=(int(*)(const KeroseneApiV1*))GetProcAddress(lib,"kerosene_addon_init");
 auto info=(int(*)(KeroseneAddonInfoV1*))GetProcAddress(lib,"kerosene_addon_info");
 KeroseneAddonInfoV1 i{};i.size=sizeof(i);assert(info&&init&&info(&i)==0);
 auto root=fs::temp_directory_path()/("rr-"+to_string(GetCurrentProcessId())+"-"+to_string(GetTickCount64()));
 auto path=root/"addons"/i.id;
 fs::create_directories(path);fs::copy_file(argv[1],root/"locations.txt");
 dir=path.u8string()+"\\";
 KeroseneApiV1 a{};a.size=sizeof(a);a.abi_major=1;a.abi_minor=2;
 assert(init(&a)==KEROSENE_UNSUPPORTED_ABI);a.abi_minor=3;
 a.get_data_dir=[](void*,char* p,uint32_t n){return int(snprintf(p,n,"%s",dir.c_str())>=int(n));};
 a.menu_create=[](void*,const char*){return ++menu;};
 a.add_list=[](void*,KeroMenu m,const char*,const char*,const char*const* opts,unsigned n,int initial,KeroIntFn cb,void*){
 assert(n==(m==2?5u:3u)&&initial==0&&string(opts[0])==(m==2?"June Warehouse":"Fishing Shacks"));selectSite[m]=cb;return 1u;};
 a.add_link=[](void*,KeroMenu,const char*,const char*,KeroMenu){return 1u;};
 a.add_int=[](void*,KeroMenu,const char*,const char*,int,int,int,int,const char*,KeroIntFn,void*){return 1u;};
 a.add_action=[](void*,KeroMenu m,const char* k,const char*,KeroActionFn fn,void*){actions[to_string(m)+k]=fn;return 1u;};
 a.subscribe=[](void*,unsigned k,KeroEventFn fn,void*){events[k]=fn;return 1;};
 a.notify=[](void*,const char* s){last=s;};
 a.log=[](void*,int,const char* s){cout<<s<<endl;};
 a.get_player_position=[](void*,float* p){++reads;p[0]=x;p[1]=y;p[2]=0;return ready?0:1;};
 assert(init(&a)==0&&events.size()==6&&actions.size()==41);
 auto press=[](string k,int m=4){actions.at(to_string(m)+k)(nullptr);};
 press("Scan Nearby");assert(last.find("unavailable")!=string::npos);ready=true;
 press("Scan Nearby");assert(last.find("L341")!=string::npos);
 press("Start Observation");press("Mark Available Again");assert(last=="Mark Robbed first.");
 press("Mark Robbed");
 KeroWantedEventV1 w{2,0};KeroEventV1 e{sizeof(e),KEROSENE_EVENT_WANTED_CHANGED,1,&w,sizeof(w)};
 events.at(e.type)(nullptr,&e);e.type=KEROSENE_EVENT_SAVE_DONE;events.at(e.type)(nullptr,&e);
 x+=300;press("Mark Available Again");assert(last.find("Return to L341")!=string::npos);
 x-=300;press("Mark Unavailable");press("Mark Available Again");
 ifstream log(path/"observations.tsv");string line;
 for(auto label:{"before","robbed","wanted:0->2","autosave","unavailable","available"}){
 assert(getline(log,line)&&line.find(string("\tL341\t")+label+"\t")!=string::npos);}
 assert(!getline(log,line));assert(string(i.version)=="0.4.0");
 ready=false;reads=0;
 const char* names[]={"June Warehouse","Brooks Boatworks","Stash House","Kingpin Bowling","La Cascara Motel","Fishing Shacks","Sunrise RV Park","Manatee Motel"};
 const char* aliases[]={"june","brooks","stash","kingpin","cascara","fishing","sunrise","manatee"};
 auto target=[&](){ifstream f(path/"reset-v3.txt");string id;assert(getline(f,id));return id;};
 for(int j=0;j<8;j++){

  int m=j<5?2:3;selectSite[m](nullptr,j<5?j:j-5);
  press("Preview Site",m);assert(last=="Preview: "+string(names[j])+" | unknown | guards ? loot ?");
  for(auto key:{"Check Site Timers","Reset Site Timers","Reset Gang Timers"}){
   press(key,m);assert(last.find("unavailable")!=string::npos);
  }
  press("Read Live Site",m);assert(last.find("unavailable")!=string::npos);
  press("Offline Site Export",m);assert(target()==aliases[j]);
  press("Mark Cleared",m);press("Mark On Cooldown",m);
 }
 selectSite[2](nullptr,1);press("Mark Ready",2);
 press("Preview Entire Gang",2);assert(last.find("brooks ready")!=string::npos&&last.find("stash cooldown")!=string::npos&&last.find("fishing")==string::npos);
 press("Preview Entire Gang",3);assert(last.find("fishing cooldown")!=string::npos&&last.find("brooks")==string::npos);
 press("Guards Present",3);press("Loot Empty",3);
 fs::remove(root/"locations.txt");actions.clear();menu=0;
 assert(init(&a)==0&&actions.size()==34);
 selectSite[3](nullptr,2);press("Preview Site",3);assert(last.find("guards yes loot no")!=string::npos);
 press("Forget Report",3);assert(last.find("unknown")!=string::npos);
 press("Read Live Gang",3);assert(last.find("unavailable")!=string::npos);
 press("Offline Gang Export",2);assert(target()=="kolt");
 press("Offline Gang Export",3);assert(target()=="kingfishers");
 assert(reads==0);
 cout<<"PASS"<<endl;FreeLibrary(lib);
}
