#pragma once
// Owned test instrumentation: guarded allocations, real payload retirement and
// full-width normalized snapshots. No original module inputs or ABI offsets.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "source_cache_budget_resources_candidate.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
inline void require(bool v,const char* message){if(!v)throw std::runtime_error(message);}
template<class T>void emit(std::ostream& out,T value){out.write(reinterpret_cast<const char*>(&value),sizeof(value));}
struct Memory {
 struct Block {std::unique_ptr<uint64_t[]> storage;size_t bytes,words;bool active;};
 std::vector<Block> blocks;size_t attempts=0,failAt=SIZE_MAX;bool returnNull=false;
 void* allocate(size_t bytes){
  if(attempts++==failAt){if(returnNull)return nullptr;throw std::bad_alloc();}
  require(bytes>0,"positive native allocation");size_t words=(bytes+7)/8+8;auto p=std::make_unique<uint64_t[]>(words);std::memset(p.get(),0xaf,words*8);auto* data=reinterpret_cast<uint8_t*>(p.get())+32;std::memset(data,0xa5,bytes);require(uintptr_t(data)>UINT32_MAX,"fullwidth native allocation");blocks.push_back({std::move(p),bytes,words,true});return data;
 }
 Block& find(const void* p){for(auto& b:blocks)if(reinterpret_cast<const uint8_t*>(b.storage.get())+32==p)return b;throw std::runtime_error("unknown native allocation");}
 void release(void* p){auto& b=find(p);require(b.active,"native single retirement");b.active=false;std::memset(p,0xdd,b.bytes);}
 size_t active()const{size_t n=0;for(const auto& b:blocks)n+=size_t(b.active);return n;}
 void check()const{for(const auto& b:blocks){auto* p=reinterpret_cast<const uint8_t*>(b.storage.get());for(size_t i=0;i<b.words*8;++i){if(i<32||i>=32+b.bytes)require(p[i]==0xaf,"native redzones");else if(!b.active)require(p[i]==0xdd,"retired native storage poison");}}}
};
using Cache=SourceCacheBudgetResourcesCandidate<Memory>;
struct Payload {
 std::vector<uint8_t> storage;unsigned bytes;bool alive=true;
 explicit Payload(unsigned count):storage(count+64,0xaf),bytes(count){std::fill(storage.begin()+32,storage.begin()+32+count,uint8_t(0x40+count));}
 void* data(){return storage.data()+32;}
 void check()const{for(unsigned i=0;i<32;++i)require(storage[i]==0xaf&&storage[32+bytes+i]==0xaf,"native payload guards");for(unsigned i=0;i<bytes;++i)require(storage[32+i]==(alive?uint8_t(0x40+bytes):0xdd),"native payload lifetime/content");}
 void retire(){check();require(alive,"native payload single retirement");std::fill(storage.begin()+32,storage.begin()+32+bytes,uint8_t(0xdd));alive=false;}
};
struct Notice {uint32_t reason;uintptr_t id;uint32_t bytes;};
struct Client {
 std::array<Payload,3> payloads{{Payload(32),Payload(48),Payload(16)}};
 std::vector<Notice> notices;unsigned transfers=0;uintptr_t baseId=0xb001;
 Client(){notices.reserve(4);require(uintptr_t(this)>UINT32_MAX&&uintptr_t(&Client::notify)>UINT32_MAX,"fullwidth native client and callback");}
 static void notify(void* context,const SourceCacheNotificationCandidate& n)noexcept{try{
  auto& self=*static_cast<Client*>(context);require(n.section=="OwnedFrame"||n.section=="Extra","real native section notification name");require(n.clientId>=self.baseId&&n.clientId<self.baseId+3,"fullwidth native client id retained");auto& p=self.payloads[n.clientId-self.baseId];require(n.payload==p.data()&&n.bytes==p.bytes&&(n.reason==2||n.reason==3),"native callback actual owned payload");p.retire();self.notices.push_back({n.reason,n.clientId,n.bytes});
 }catch(const std::exception& e){std::cerr<<"CLIENT_FAILURE: "<<e.what()<<'\n';ExitProcess(97);}}
 SourceCacheClientCandidate service(){return {this,&Client::notify};}
};
struct Event {unsigned kind;const void* section;uint32_t handle;};
struct Trace {
 std::vector<Event> events;
 Trace(){events.reserve(128);require(uintptr_t(this)>UINT32_MAX&&uintptr_t(&Trace::observe)>UINT32_MAX,"fullwidth native observer context/function");}
 static void observe(void* context,unsigned kind,const void* section,uint32_t handle)noexcept{auto& self=*static_cast<Trace*>(context);if(self.events.size()>=128)ExitProcess(98);self.events.push_back({kind,section,handle});}
 SourceCacheObserverCandidate service(){return {this,&Trace::observe};}
};
struct Scenario {
 Cache& cache;Memory& memory;Client& client;Cache::Section* section;
 std::array<uint32_t,3> handles{};std::array<const Cache::Record*,3> records{};
 std::array<const Cache::Frame*,6> frames{};
 unsigned identity(const Cache::Record* p)const{if(!p)return 0;for(unsigned i=0;i<3;++i)if(p==records[i])return i+1;throw std::runtime_error("unexpected native record identity");}
 void snapshot(std::ostream& out,unsigned phase,std::ostream* actualWire=nullptr){
  emit(out,uint32_t(phase));emit(out,uint32_t(section!=nullptr));emit(out,uint32_t(cache.count()));const auto& stats=cache.legacyStatistics();for(auto v:{stats.bytes,stats.items,stats.lockedBytes,stats.lockedItems})emit(out,v);
  const auto actual=cache.actualUsage();emit(out,uint32_t(actual.items));emit(out,uint32_t(client.notices.size()));emit(out,uint32_t(client.transfers));for(const auto& p:client.payloads)p.check();
  if(actualWire){emit(*actualWire,uint32_t(phase));for(auto v:{actual.bytes,actual.items,actual.heldBytes,actual.heldItems})emit(*actualWire,v);}
  if(section){require(uintptr_t(section)>UINT32_MAX&&section->client().context==&client&&section->client().retire==&Client::notify,"native section/client fullwidth ownership");const auto& s=section->legacyStatistics();emit(out,section->changes());for(auto v:{s.bytes,s.items,s.lockedBytes,s.lockedItems})emit(out,v);emit(out,section->taggedFreeState());
   std::vector<unsigned> ids;auto* free=section->freeFrames();while(free){require(ids.size()<6&&free->id<6&&frames[free->id]==free&&uintptr_t(free)>UINT32_MAX,"exact native free-frame identities");ids.push_back(free->id);free=free->next;}
   require(ids.size()==section->freeCount(),"native free count");emit(out,uint32_t(ids.size()));for(auto id:ids)emit(out,uint32_t(id));auto* active=section->frame(cache.selectedThreadSlot());emit(out,uint32_t(active!=nullptr));
   for(unsigned i=0;i<32;++i)if(i!=cache.selectedThreadSlot())require(section->frame(i)==nullptr,"only selected thread owns a native frame");
   if(active){require(active->id<6&&frames[active->id]==active&&std::find(ids.begin(),ids.end(),active->id)==ids.end(),"native active frame identity/partition");ids.push_back(active->id);emit(out,active->depth);emit(out,active->id);std::vector<unsigned> chain;for(auto* p=active->head;p;p=p->next[active->id]){require(chain.size()<3,"native bounded acyclic record chain");chain.push_back(identity(p));}emit(out,uint32_t(chain.size()));for(auto id:chain)emit(out,uint32_t(id));}
   std::sort(ids.begin(),ids.end());require(ids==std::vector<unsigned>({0,1,2,3,4,5}),"native all six frame identities");
  }
  for(unsigned i=0;i<3;++i){const auto* record=cache.record(handles[i]);emit(out,uint32_t(record!=nullptr));emit(out,uint32_t(client.payloads[i].alive));if(record){require(record==records[i]&&uintptr_t(record)>UINT32_MAX&&record->section==section&&record->payload==client.payloads[i].data()&&uintptr_t(record->payload)>UINT32_MAX,"native stable record/fullwidth section and payload");emit(out,record->bytes);require(record->clientId==client.baseId+i&&record->clientId<=UINT32_MAX,"reference profile scalar client id");emit(out,uint32_t(record->clientId));emit(out,record->handle);emit(out,uint32_t(record->holds));for(unsigned j=0;j<6;++j)emit(out,record->linked[j]?uint32_t(identity(record->next[j])):0xffffffffu);}}
  for(const auto& n:client.notices){emit(out,n.reason);require(n.id<=UINT32_MAX,"reference notice scalar id");emit(out,uint32_t(n.id));emit(out,n.bytes);}require(bool(out),"native logical wire write");memory.check();
 }
 std::string fingerprint(){std::ostringstream out(std::ios::binary|std::ios::out);snapshot(out,0);return out.str();}
};
