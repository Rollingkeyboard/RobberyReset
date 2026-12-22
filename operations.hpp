#pragma once
// Kerosene 1.3. These are local notebook IDs, not script globals or game IDs.
namespace ops {
using namespace std;
struct Point { const char* id; const char* name; double x,y; };
constexpr Point points[]={
 {"june","June Warehouse",-6502,3562},
 {"brooks","Brooks Boatworks",-6565,4334},
 {"stash","Stash House",-6364,4323},
 {"kingpin","Kingpin Bowling",-6393,3223},
 {"cascara","La Cascara Motel",-6878,3955}
};
constexpr int count=int(size(points));
struct Note {
 string last="unknown",guards="?",loot="?";
 long long cleared=0,latest=0;
};
Note notes[count];
int selected=0;
fs::path file;
double distanceTo(int i,const float* p){return hypot(points[i].x-p[0],points[i].y-p[1]);}
int nearest(const float* p){
 int best=0;
 for(int i=1;i<count;++i)if(distanceTo(i,p)<distanceTo(best,p))best=i;
 return best;
}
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
 file=dir/"operations-v2.tsv";selected=0;
 for(auto& n:notes)n=Note{};
 ifstream in(file);string line;
 while(getline(in,line)){
  istringstream row(line);long long when;string id,action;double x,y,z;
  if(!(row>>when>>id>>action>>x>>y>>z)||when<=0)continue;
  for(int i=0;i<count;i++)if(id==points[i].id)apply(notes[i],action,when);
 }
}
string detail(int i,const float* p){
 auto& n=notes[i];
 string s=string(points[i].name)+" "+to_string(lround(distanceTo(i,p)))+" m | "+n.last;
 if(n.cleared&&time(nullptr)>=n.cleared)s+=" "+to_string((time(nullptr)-n.cleared)/60)+" real min since clear";
 return s+" | guards "+n.guards+" loot "+n.loot;
}
void show(void*){
 float p[4];if(!position(p))return;
 int i=selected?selected-1:nearest(p);
 say(detail(i,p));logline("RR2 last report: "+detail(i,p));
}
void all(void*){
 float p[4];if(!position(p))return;
 string summary;
 for(int i=0;i<count;i++){
  logline("RR2 "+detail(i,p));
  summary+=(i?" / ":"")+string(points[i].id)+" "+notes[i].last;
 }
 say(summary);
}
void markAt(const char* action){
 float p[4];if(!position(p))return;
 int i=selected?selected-1:nearest(p);
 if(distanceTo(i,p)>(selected?150:90)){
  say(string("Too far to mark ")+points[i].name+" ("+to_string(lround(distanceTo(i,p)))+" m)");return;
 }
 auto when=time(nullptr);
 ofstream out(file,ios::app);
 if(!(out<<when<<'\t'<<points[i].id<<'\t'<<action<<'\t'<<p[0]<<'\t'<<p[1]<<'\t'<<p[2]<<endl)){
  say("Observation not saved. Check addon data folder.");return;
 }
 apply(notes[i],action,when);
 logline(string("RR2 manual ")+action+" "+detail(i,p));say(detail(i,p));
}
bool build(const KeroseneApiV1* a,KeroMenu m){
 static const char* options[]={"Nearest",points[0].name,points[1].name,points[2].name,points[3].name,points[4].name};
 if(!a->add_list(a->context,m,"Operation","Port Gellhorn / Kolt. Nearest: 90 m. Named: 150 m. Manual notes only.",
 options,count+1,0,[](void*,int v){if(v>=0&&v<=count)selected=v;},nullptr))return false;
 auto add=[&](const char* l,const char* d,KeroActionFn fn){return a->add_action(a->context,m,l,d,fn,nullptr);};
 return add("Check Operation","Last manual report and real elapsed time. No game timer is read.",show)
 &&add("All Five Reports","Summary of last reports. Details in ViceHook.log.",all)
 &&add("Mark Cleared","Start a new record after clearing the site.",[](void*){markAt("cleared");})
 &&add("Mark On Cooldown","Record a gray map icon or a blocked retry.",[](void*){markAt("cooldown");})
 &&add("Mark Ready","Record confirmed availability. Clears prior guard and loot notes.",[](void*){markAt("ready");})
 &&add("Guards Present","Record guards independently.",[](void*){markAt("guards-yes");})
 &&add("Guards Absent","Record no guards.",[](void*){markAt("guards-no");})
 &&add("Loot Present","Record repeatable loot independently.",[](void*){markAt("loot-yes");})
 &&add("Loot Empty","Record no repeatable loot.",[](void*){markAt("loot-no");})
 &&add("Forget Report","Clear only this local summary. Does not reset the game.",[](void*){markAt("forget");});
}
}
