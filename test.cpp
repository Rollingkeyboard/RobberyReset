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
static KeroIntFn selectSite;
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
 a.add_list=[](void*,KeroMenu,const char*,const char*,const char*const* opts,unsigned n,int initial,KeroIntFn cb,void*){
 assert(n==6&&initial==0&&string(opts[1])=="June Warehouse");selectSite=cb;return 1u;};
 a.add_link=[](void*,KeroMenu,const char*,const char*,KeroMenu){return 1u;};
 a.add_int=[](void*,KeroMenu,const char*,const char*,int,int,int,int,const char*,KeroIntFn,void*){return 1u;};
 a.add_action=[](void*,KeroMenu,const char* k,const char*,KeroActionFn fn,void*){actions[k]=fn;return 1u;};
 a.subscribe=[](void*,unsigned k,KeroEventFn fn,void*){events[k]=fn;return 1;};
 a.notify=[](void*,const char* s){last=s;};
 a.log=[](void*,int,const char* s){cout<<s<<endl;};
 a.get_player_position=[](void*,float* p){p[0]=x;p[1]=y;p[2]=0;return ready?0:1;};
 assert(init(&a)==0&&events.size()==3&&actions.size()==17);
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
 assert(!getline(log,line));assert(string(i.version)=="0.2.0");
 const float loc[][2]={{-6502,3562},{-6565,4334},{-6364,4323},{-6393,3223},{-6878,3955}};
 const char* names[]={"June Warehouse","Brooks Boatworks","Stash House","Kingpin Bowling","La Cascara Motel"};
 for(int j=0;j<5;j++){
  x=loc[j][0];y=loc[j][1];press("Check Operation");
  assert(last.find(names[j])==0&&last.find("unknown")!=string::npos);
  press("Mark Cleared");press("Mark On Cooldown");assert(last.find("cooldown")!=string::npos);
 }
 x=-6465;y=4329;press("Mark Ready");assert(last.find("Too far")==0);
 selectSite(nullptr,2);press("Mark Ready");assert(last.find("Brooks Boatworks")==0);
 selectSite(nullptr,3);press("Check Operation");assert(last.find("cooldown")!=string::npos);
 x=-6502;y=3562;press("Mark Ready");assert(last.find("Too far")==0);
 selectSite(nullptr,0);press("Guards Present");press("Loot Empty");
 fs::remove(root/"locations.txt");actions.clear();
 assert(init(&a)==0&&actions.size()==10);
 press("Check Operation");assert(last.find("guards yes loot no")!=string::npos);
 press("All Five Reports");assert(last.find("brooks ready")!=string::npos&&last.find("stash cooldown")!=string::npos);
 press("Forget Report");assert(last.find("unknown")!=string::npos);
 cout<<"PASS"<<endl;FreeLibrary(lib);
}