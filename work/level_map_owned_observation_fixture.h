#pragma once
#include "level_map_observation_test_fixture.h"
// TEST ONLY actual guarded owned allocations; map storage is distinct from
// voice, table and cache resources so their accepted ownership checks remain.
struct LevelMapMemory {
 Memory backing;LevelMapEvidence& evidence;
 explicit LevelMapMemory(LevelMapEvidence& e):evidence(e){}
 void* allocate(size_t bytes){auto* p=backing.allocate(bytes);evidence.allocated(p,bytes);return p;}
 void release(void* p){backing.find(p);evidence.released(p);backing.release(p);}
 bool live(const LevelMapEvidence::Record& record){for(const auto& b:backing.blocks)if(reinterpret_cast<const uint8_t*>(b.storage.get())+32==record.pointer){require(b.bytes==record.size,"actual native map extent");return b.active;}throw std::runtime_error("unknown native map storage");}
};
using LevelMap=SourceLevelMapLifecycleCandidate<LevelMapMemory,Services,Rules,Frames>;
struct LevelMapOwnedObservation {
 StartedOwnedObservation& startup;Rules& rules;Frames& frames;
 LevelMapEvidence evidence;LevelMapMemory memory{evidence};LevelMap level;
 std::vector<std::array<uint32_t,5>> trace;
 void(*configCallback)(void*)=nullptr;void(*rulesCallback)(void*)=nullptr;
 inline static LevelMapOwnedObservation* current=nullptr;
 LevelMapOwnedObservation(StartedOwnedObservation& s,Rules& r,Frames& f):startup(s),rules(r),frames(f),level(memory,s.services,r,f){trace.reserve(56);}
 void record(unsigned kind,unsigned id){require(trace.size()<56,"bounded actual level dispatch trace");std::array<uint32_t,5> row{{kind,id,0,0,0}};for(unsigned i=0;i<3;++i){auto* frame=startup.parts[i]->frame(startup.cache.selectedThreadSlot());row[2+i]=frame?frame->depth:0;}trace.push_back(row);}
 void callback(unsigned kind,unsigned id){require(level.name()&&memory.live(evidence.records[evidence.identity(level.name())-1]),"native callback sees actual published map owner");record(kind,id);}
 static void cacheEvent(void* context,unsigned kind,const void* section,uint32_t)noexcept{
  try{auto& self=*static_cast<LevelMapOwnedObservation*>(context);require(current==&self&&(kind==0||kind==3),"real level cache observer");const auto found=std::find(self.startup.parts.begin(),self.startup.parts.end(),section);require(found!=self.startup.parts.end(),"actual level section receiver");self.record(kind==0?0u:1u,unsigned(found-self.startup.parts.begin())+1);}catch(...){ExitProcess(91);}
 }
 static void configEntry(void* context){auto& self=*current;require(context==self.startup.services.configNode.context&&context==&self.startup.services,"actual config pre-entity context");self.callback(2,1);self.configCallback(context);}
 static void rulesEntry(void* context){auto& self=*current;require(context==&self.rules&&context==self.rules.rootNode.context,"actual final pre-entity context");self.callback(2,2);self.rulesCallback(context);}
 static void reverseEntry(void* observationContext,unsigned kind,uintptr_t identity,void* context,void(*callback)(void*))noexcept{
  try{auto& self=*static_cast<LevelMapOwnedObservation*>(observationContext);require(current==&self&&(kind==3||kind==4),"actual reverse capability dispatch");auto& s=self.startup.services;unsigned id=0;
   if(identity==s.configRoot.identity){id=1;require(context==s.configNode.context&&callback==(kind==3?&Services::shutdownPre:&Services::shutdownPost),"real config shutdown capability");}
   else if(identity==self.rules.base.root.identity){id=2;require(context==self.rules.rootNode.context&&callback==&Rules::knownPreEntity,"actual final shared installed RET capability");}
   require(id&&uintptr_t(context)>UINT32_MAX&&uintptr_t(callback)>UINT32_MAX,"fullwidth actual shutdown callback/context");self.callback(kind,id);
  }catch(...){ExitProcess(92);}
 }
 void snapshot(std::ostream& out,unsigned phase){
  evidence.snapshot(out,phase,level.name(),uint32_t(startup.services.levelShutdownActive),[&](const auto& record){return memory.live(record);},[&](unsigned i){auto* part=startup.parts[i];require(startup.cache.actualUsage(part).items==0,"no fabricated native model records");for(unsigned slot=0;slot<32;++slot)require(!part->frame(slot),"all native map cache scopes retired");return std::make_pair(0u,part->taggedFreeState());});memory.backing.check();
 }
 template<class Action>void refused(Action action){const auto count=trace.size(),eventCount=evidence.events.size();auto* name=level.name();const auto state=level.state();bool caught=false;try{action();}catch(const std::invalid_argument&){caught=true;}require(caught&&trace.size()==count&&evidence.events.size()==eventCount&&name==level.name()&&state==level.state(),"unsupported lifecycle input refused before effects");}
 void run(std::ostream& stateWire,std::ostream& calls){
  auto& s=startup.services;require(!current&&uintptr_t(this)>UINT32_MAX&&uintptr_t(&configEntry)>UINT32_MAX&&uintptr_t(&rulesEntry)>UINT32_MAX&&uintptr_t(&cacheEvent)>UINT32_MAX,"fullwidth level observation bindings");
  configCallback=s.configNode.preEntity;rulesCallback=rules.rootNode.preEntity;require(configCallback&&rulesCallback,"actual registered callbacks saved");current=this;s.configNode.preEntity=&configEntry;rules.rootNode.preEntity=&rulesEntry;startup.cache.setObserver({this,&cacheEvent});level.setObservation(this,&reverseEntry);
  snapshot(stateWire,0);refused([&]{level.shutdownPost();});refused([&]{level.preEntity(std::string_view("bad\0tail",8));});
  level.preEntity(evidence.caller(0));require(level.bytes()==10&&uintptr_t(level.name())>UINT32_MAX,"actual fullwidth owned map allocation");snapshot(stateWire,1);refused([&]{level.preEntity(std::string_view(level.name(),9));});
  evidence.caller(0)[0]='X';snapshot(stateWire,2);level.preEntity(evidence.caller(1));require(level.bytes()==13,"second native map exact extent");snapshot(stateWire,3);evidence.caller(1)[0]='Y';snapshot(stateWire,4);
  level.shutdownPre();snapshot(stateWire,5);refused([&]{level.shutdownPre();});refused([&]{level.preEntity("after-shutdown");});level.shutdownPost();snapshot(stateWire,6);refused([&]{level.shutdownPost();});
  level.setObservation(nullptr,nullptr);startup.cache.setObserver({&startup,&StartedOwnedObservation::cacheEvent});s.configNode.preEntity=configCallback;rules.rootNode.preEntity=rulesCallback;current=nullptr;
  require(level.state()==3&&!level.name()&&!level.bytes()&&!s.levelShutdownActive&&memory.backing.active()==0&&trace.size()==56&&startup.trace.size()==7,"native real level retirement and observer restoration");
  for(const auto& row:trace)for(auto v:row)put(calls,v);require(bool(calls),"native actual level callback wire");
 }
};
