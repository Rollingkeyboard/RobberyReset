#pragma once
// Kerosene 1.3. Aliases index local notes. Owner IDs select story progress stats.
namespace ops {
using namespace std;
struct Point { const char* id; const char* name; uint32_t owner; double x,y; };
constexpr Point points[]={
 {"june","June Warehouse",0x3953cce8,-6502,3562},
 {"brooks","Brooks Boatworks",0x56e1500e,-6565,4334},
 {"stash","Stash House",0x4a01380e,-6364,4323},
 {"kingpin","Kingpin Bowling",0xab25ee93,-6393,3223},
 {"cascara","La Cascara Motel",0xd07a0139,-6878,3955},
 {"fishing","Fishing Shacks",0x2e7a0f25,-4503,-4431},
 {"sunrise","Sunrise RV Park",0x96c8a5c5,-3477,-4494},
 {"manatee","Manatee Motel",0x0043448f,-3009,-4114}
};
constexpr int count=int(size(points));
struct Note {
 string last="unknown",guards="?",loot="?";
 long long cleared=0,latest=0;
};
Note notes[count];
live::Snapshot previous[count];
void inspect(int first,int end,const char* phase){
 auto h=getHook();
 live::Snapshot now;
 if(!now.capture(h)){
  say("Live stats unavailable. Check ViceHook and story build. No changes.");
  return;
 }
 std::string summary;
 for(int i=first;i<end;++i){
  auto& p=points[i];
  auto d=h.read(p.owner,live::discovered);
  auto c=h.read(p.owner,live::cleared);
  auto n=h.read(p.owner,live::hits);
  std::string line=std::string(p.name)+" discovered="+d+" cleared="+c+" hits="+n;
  logline(std::string("RR31 ")+phase+" "+line);
  auto delta=now.difference(previous[i]);
  std::string label=previous[i].running.empty()?"baseline":"delta";
  std::istringstream items(delta);
  std::string token,chunk;
  while(items>>token){
   chunk+=" "+token;
   if(chunk.size()>=180){logline("RR31 "+std::string(p.id)+" "+label+chunk);chunk.clear();}
  }
  if(!chunk.empty())logline("RR31 "+std::string(p.id)+" "+label+chunk);
  previous[i]=now;
  if(end-first==1)summary=line;
  else summary+=std::string(p.id)+"="+n+" ";
 }
 say(end-first==1?summary:"Hits: "+summary+"Details in ViceHook.log");
}
fs::path file;
template<int Begin,int End> struct Gang {
 static_assert(Begin>=0 && Begin<End && End<=count);
 static inline int selected=Begin;
 static inline const char* names[End-Begin]{};
 static inline const char* title=nullptr;
 static bool build(const KeroseneApiV1*,KeroMenu,const char*);
};
using Kolt=Gang<0,5>;
using Fish=Gang<5,8>;
void apply(Note& n,const string& action,long long when){
 if(action=="cleared"||action=="cooldown"||action=="ready"){
  if(action=="cleared"||action=="ready")n=Note{};
  if(action=="cleared")n.cleared=when;
  n.last=action;n.latest=when;
 }else if(action=="guards-yes")n.guards="yes";
 else if(action=="guards-no")n.guards="no";
 else if(action=="loot-yes")n.loot="yes";
 else if(action=="loot-no")n.loot="no";
 else if(action=="forget")n=Note{};
}
void loadNotes(const fs::path& dir){
 file=dir/"operations-v2.tsv";Kolt::selected=0;Fish::selected=5;
 for(auto& n:notes)n=Note{};
 for(auto& snapshot:previous)snapshot.running.clear();
 ifstream in(file);string line;
 while(getline(in,line)){
  istringstream row(line);long long when;string id,action;
  if(!(row>>when>>id>>action)||when<=0)continue;
  for(int i=0;i<count;i++)if(id==points[i].id)apply(notes[i],action,when);
 }
}
string detail(int i){
 auto& n=notes[i];
 string s=string(points[i].name)+" | "+n.last;
 if(n.cleared&&time(nullptr)>=n.cleared)s+=" "+to_string((time(nullptr)-n.cleared)/60)+" real min since clear";
 return s+" | guards "+n.guards+" loot "+n.loot;
}
void markAt(int i,const char* action){
 auto when=time(nullptr);
 ofstream out(file,ios::app);
 if(!(out<<when<<'\t'<<points[i].id<<'\t'<<action<<'\t'<<"remote"<<endl)){
  say("Observation not saved. Check addon data folder.");return;
 }
 apply(notes[i],action,when);
 logline(string("RR2 manual ")+action+" "+detail(i));say(detail(i));
}

void requestReset(const char* scope,const char* label){
 auto dest=file.parent_path()/"reset-v3.txt";
 auto tmp=file.parent_path()/"reset-v3.tmp";
 ofstream out(tmp,ios::trunc);
 out<<scope<<'\n';
 out.close();
 error_code ec;
 if(out)fs::rename(tmp,dest,ec);
 if(!out||ec){say("Cannot save selection. Check addon folder.");return;}
 string msg=string("Selected ")+label+". Run reset.py on an export. No live changes.";
 logline("RR3 "+msg);say(msg);
}

template<int Begin,int End>
bool Gang<Begin,End>::build(const KeroseneApiV1* a,KeroMenu root,const char* name){
 title=name;
 auto m=a->menu_create(a->context,title);
 if(!m||!a->add_link(a->context,root,title,"Choose a site or preview the entire gang. No range limit.",m))return false;
 for(int i=Begin;i<End;i++)names[i-Begin]=points[i].name;
 if(!a->add_list(a->context,m,"Operation","Select by name from anywhere.",names,End-Begin,0,
 [](void*,int v){if(v>=0&&v<End-Begin)selected=Begin+v;},nullptr))return false;
 auto add=[&](const char* l,const char* d,KeroActionFn fn){return a->add_action(a->context,m,l,d,fn,nullptr);};
 return add("Check Site Timers","Read only. See RR4 in ViceHook.log for values.",[](void*){
   rr4::start({points[selected].owner},false,points[selected].name);
 })
 &&add("Reset Site Timers","Experimental. Zero cooldown, recovery and restock for the selected site.",[](void*){
   rr4::start({points[selected].owner},true,points[selected].name);
 })
 &&add("Reset Gang Timers","Experimental. Reset registered sites in this gang anywhere. Use a backup save.",[](void*){
   vector<uint32_t> owners;
   for(int i=Begin;i<End;++i)owners.push_back(points[i].owner);
   rr4::start(owners,true,title);
 })
 &&add("Read Live Site","Read progress and active scripts. Does not change cooldown.",[](void*){
   inspect(selected,selected+1,"site");
 })
 &&add("Read Live Gang","Read all site progress for this gang. No range limit.",[](void*){
   inspect(Begin,End,"gang");
 })
 &&add("Offline Site Export","Offline export only. Replaces previous selection.",[](void*){
   requestReset(points[selected].id,points[selected].name);
 })
 &&add("Offline Gang Export","Offline export only. Select all sites of this gang at any distance.",[](void*){
   requestReset(Begin==0?"kolt":"kingfishers",title);
 })
 &&add("Preview Site","Check a single target and last report. No reset.",[](void*){
   auto msg="Preview: "+detail(selected);say(msg);logline("RR2 "+msg);
 })
 &&add("Preview Entire Gang","List every target in this gang. No reset.",[](void*){
   string msg=string(title)+" ("+to_string(End-Begin)+")";
   for(int i=Begin;i<End;++i){
    msg+=" / "+string(points[i].id)+" "+notes[i].last;
    logline(string("RR2 preview ")+title+" "+detail(i));
   }
   say(msg);
 })
 &&add("Mark Cleared","Record a clear manually.",[](void*){markAt(selected,"cleared");})
 &&add("Mark On Cooldown","Record a blocked retry.",[](void*){markAt(selected,"cooldown");})
 &&add("Mark Ready","Record observed availability. No reset.",[](void*){markAt(selected,"ready");})
 &&add("Guards Present","Record guards.",[](void*){markAt(selected,"guards-yes");})
 &&add("Guards Absent","Record no guards.",[](void*){markAt(selected,"guards-no");})
 &&add("Loot Present","Record loot.",[](void*){markAt(selected,"loot-yes");})
 &&add("Loot Empty","Record no loot.",[](void*){markAt(selected,"loot-no");})
 &&add("Forget Report","Clear only this local summary.",[](void*){markAt(selected,"forget");});
}
bool build(const KeroseneApiV1* a,KeroMenu root){
 return Kolt::build(a,root,"Kolt & Associates") && Fish::build(a,root,"Kingfishers");
}
}
