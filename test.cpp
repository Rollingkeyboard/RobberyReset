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
static float x=-1992.7f;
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
 a.menu_create=[](void*,const char*){return 1u;};
 a.add_int=[](void*,KeroMenu,const char*,const char*,int,int,int,int,const char*,KeroIntFn,void*){return 1u;};
 a.add_action=[](void*,KeroMenu,const char* k,const char*,KeroActionFn fn,void*){actions[k]=fn;return 1u;};
 a.subscribe=[](void*,unsigned k,KeroEventFn fn,void*){events[k]=fn;return 1;};
 a.notify=[](void*,const char* s){last=s;};
 a.log=[](void*,int,const char* s){cout<<s<<endl;};
 a.get_player_position=[](void*,float* p){p[0]=x;p[1]=-5344.9f;p[2]=0;return ready?0:1;};
 assert(init(&a)==0&&events.size()==3&&actions.size()==7);
 auto press=[](string k){actions.at(k)(nullptr);};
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
 assert(!getline(log,line));cout<<"PASS"<<endl;FreeLibrary(lib);
}