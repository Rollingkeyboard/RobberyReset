#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <set>
#include <vector>

namespace timers {
using Addr=uintptr_t;
using Word=uint32_t;
struct Array {Addr data; uint16_t count,capacity; Word reserved;};
struct Table {Array sites,gangs;};
struct Times {Word cooldown,recovery,restock;};
struct Site {
 Word id,status;
 unsigned char history[36];
 Times times;
 Word tip;
 unsigned char flags[5],unlocked,padding[6];
 Array tasks;
};
struct Gang {Word id; unsigned char rest[16];};
static_assert(sizeof(Table)==32 && sizeof(Site)==88 && sizeof(Gang)==20);
static_assert(offsetof(Site,times)==44 && sizeof(Times)==12 && offsetof(Site,tasks)==72);
constexpr Word known[]={0x4162581a,0x56cfd6e2,0xe6902700,0x7fc09fac,0xd8e66f3b,0xc41c3def,0xfb08eb6e,0xca5c31e9,0xaac2bafb,0x4b3cabc3,0x5fe3c3ea,0xc6168629,0x865ff13b,0x28173bc2,0x4058221e,0xe1be0096,0x06f093e8,0x43cbea22,0x9571600d,0x7bdf2ca6,0x2163727e,0xae6567c4,0xf7cab3c1,0x2e7a0f25,0x0cd52291,0x0043448f,0x96c8a5c5,0x56e1500e,0x3953cce8,0xab25ee93,0xd07a0139,0x4a01380e,0xdfbba237,0x70e97b95,0x8e304ce4,0x2c2805fa,0x4f0275f5,0xcbc14f15,0x889f3695,0x8d415898,0x0199cf00,0x67370147,0x0c5eab74,0xae66d898,0x932cc5e2};
template<class T> bool same(const T& a,const T& b){return std::memcmp(&a,&b,sizeof(T))==0;}
bool pointer(Addr a){return a>=65536 && a<0x00007fffffff0000ULL && !(a&7);}
bool plausible(const Table& t){
 return t.gangs.count==15 && t.gangs.capacity>=15 && t.gangs.capacity<=128 &&
        t.sites.count>=2 && t.sites.count<=std::size(known) &&
        t.sites.capacity>=t.sites.count && t.sites.capacity<=256 &&
        pointer(t.sites.data) && pointer(t.gangs.data) &&
        (t.sites.data+sizeof(Site)*t.sites.capacity<=t.gangs.data ||
         t.gangs.data+sizeof(Gang)*t.gangs.capacity<=t.sites.data);
}
struct View {
 Addr root{};
 Table table{};
 std::vector<Site> rows;
};
template<class IO> bool capture(IO& io,Addr root,View& out){
 View v;v.root=root;
 if(!io.get(root,v.table)||!plausible(v.table))return false;
 auto& t=v.table;
 Gang gangs[15]{};
 if(!io.get(t.gangs.data,gangs))return false;
 std::set<Word> groupIds,locations;
 for(auto& g:gangs)if(!g.id||!groupIds.insert(g.id).second)return false;
 v.rows.resize(t.sites.count);
 if(!io.read(t.sites.data,v.rows.data(),v.rows.size()*sizeof(Site)))return false;
 for(auto& row:v.rows){
  if(std::find(std::begin(known),std::end(known),row.id)==std::end(known) ||
     !locations.insert(row.id).second || row.unlocked>1 ||
     row.tasks.count>row.tasks.capacity || row.tasks.capacity>256 ||
     (row.tasks.count&&!pointer(row.tasks.data)))return false;
 }
 Table now{};
 if(!io.get(root,now)||!same(now,t))return false;
 out=std::move(v);return true;
}
struct Change {Addr addr;Site before;};
struct Plan {std::vector<Change> edits;unsigned absent=0;};
template<class Stats> bool prepare(const View& v,const std::vector<Word>& ids,Stats check,Plan& plan){
 plan={};
 if(ids.empty())return false;
 std::set<Word> unique;
 Plan work;
 for(auto id:ids){
  if(!unique.insert(id).second)return false;
  auto it=std::find_if(v.rows.begin(),v.rows.end(),[&](auto& r){return r.id==id;});
  if(it==v.rows.end()){
   if(!check(id,nullptr))return false;
   ++work.absent;continue;
  }
  if(!check(id,&*it))return false;
  if(same(it->times,Times{}))continue;
  if(!(it->status&0x10)||!(it->status&0x80)||
     it->times.cooldown>INT32_MAX||it->times.recovery>INT32_MAX||it->times.restock>INT32_MAX)return false;
  work.edits.push_back({v.table.sites.data+sizeof(Site)*size_t(it-v.rows.begin()),*it});
 }
 plan=std::move(work);return true;
}
enum class Result { verified, cancelled, rolledBack, uncertain };
template<class IO> Result apply(IO& io,const View& view,const Plan& plan){
 auto stable=[&](){Table current{};return io.get(view.root,current)&&same(view.table,current);};
 auto matches=[&](const Change& e,bool reset){
  Site row{},expected=e.before;
  if(reset)expected.times={};
  return io.get(e.addr,row)&&same(row,expected);
 };
 if(plan.edits.empty()||!stable())return Result::cancelled;
 constexpr size_t offset=offsetof(Site,times);
 for(auto& e:plan.edits)if(!matches(e,false)||!io.writable(e.addr+offset,sizeof(Times)))return Result::cancelled;
 size_t attempted=0;
 bool ok=true;
 for(auto& e:plan.edits){
  if(!stable()||!matches(e,false)){ok=false;break;}
  ++attempted;
  if(!io.put(e.addr+offset,Times{})||!matches(e,true)){ok=false;break;}
 }
 if(ok&&stable()&&std::all_of(plan.edits.begin(),plan.edits.end(),[&](auto& e){return matches(e,true);}))return Result::verified;
 bool restored=true;
 while(attempted){
  auto& e=plan.edits[--attempted];
  if(!stable()){restored=false;break;}
  if(matches(e,false))continue;
  if(!matches(e,true)||!io.put(e.addr+offset,e.before.times)||!matches(e,false))restored=false;
 }
 return restored?Result::rolledBack:Result::uncertain;
}
}
