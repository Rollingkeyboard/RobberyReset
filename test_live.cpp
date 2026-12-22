#include <cassert>
#include <cstdint>
#include <sstream>
#include "live.hpp"

static uint64_t native, args[2], result;
static int count, generation;
int main(){
 live::Hook h{
  [](){return live::build;},[](){return true;},
  [](uint32_t*,uint32_t* hashes,int cap){
   assert(cap>2);hashes[0]=0x123;hashes[1]=generation?2:1;return 2;
  },
  [](uint64_t){return 1;},
  [](uint64_t n){native=n;count=0;},
  [](uint64_t v){assert(count<2);args[count++]=v;},
  [](){
   auto key=reinterpret_cast<uint64_t*>(args[0]);
   assert(key[1]==0xab25ee93 && !key[2]&&!key[3]);
   result=1;
   if(native==live::valid){assert(count==1);result=key[0]!=0;}
   else{
    assert(count==2);
    assert(native==(key[0]==live::hits?live::integer:live::boolean));
    *reinterpret_cast<uint64_t*>(args[1])=key[0]==live::hits?9:key[0]==live::discovered;
   }
   return &result;
  }};
 live::Snapshot a,b;
 assert(a.capture(h));
 generation=1;
 assert(b.capture(h));
 assert(b.difference(a)==" +00000002 -00000001");
 assert(h.read(0xab25ee93,live::discovered)=="yes");
 assert(h.read(0xab25ee93,live::cleared)=="no");
 assert(h.read(0xab25ee93,live::hits)=="9");
 assert(h.read(0xab25ee93,0)=="?");
 h.scripts=[](uint32_t*,uint32_t*,int n){return n+1;};
 assert(!a.capture(h));
 h.version=[](){return 0u;};assert(!h.ready());
 h={};assert(!h.ready());
}
