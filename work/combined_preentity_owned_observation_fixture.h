#pragma once
// TEST ONLY temporary wrappers delegate the real registered callbacks. Only
// actual systems.levelPreEntity chooses order/cache scopes; no manual dispatch.
struct CombinedPreEntityOwnedObservation {
 StartedOwnedObservation& startup;Rules& rules;
 void(*configCallback)(void*)=nullptr;void(*rulesCallback)(void*)=nullptr;
 std::vector<std::array<uint32_t,5>> trace;
 inline static CombinedPreEntityOwnedObservation* current=nullptr;
 CombinedPreEntityOwnedObservation(StartedOwnedObservation& s,Rules& r):startup(s),rules(r){trace.reserve(14);}
 void record(unsigned kind,unsigned id){
  require(trace.size()<14,"bounded actual native pre-entity trace");std::array<uint32_t,5> row{{kind,id,0,0,0}};
  for(unsigned i=0;i<3;++i){auto* frame=startup.parts[i]->frame(startup.cache.selectedThreadSlot());row[2+i]=frame?frame->depth:0;}trace.push_back(row);
 }
 static void cacheEvent(void* context,unsigned kind,const void* section,uint32_t)noexcept{
  try{auto& self=*static_cast<CombinedPreEntityOwnedObservation*>(context);require(current==&self&&(kind==0||kind==3),"actual temporary native cache observer");auto found=std::find(self.startup.parts.begin(),self.startup.parts.end(),section);require(found!=self.startup.parts.end(),"actual native section receiver");self.record(kind==0?0u:1u,unsigned(found-self.startup.parts.begin())+1);}catch(...){ExitProcess(94);}
 }
 static void configEntry(void* context){
  require(current,"live combined observation");auto& self=*current;auto& s=self.startup.services;
  require(context==&s&&&s.configNode.root==&s.configRoot&&s.configNode.context==context&&s.configRoot.stage==1,"actual authoritative config callback binding");self.record(2,1);self.configCallback(context);
 }
 static void rulesEntry(void* context){
  require(current,"live combined observation");auto& self=*current;auto& r=self.rules;
  require(context==&r&&&r.rootNode.root==&r.base.root&&r.rootNode.context==context&&r.finalServices.base.currentRules==uintptr_t(&r)&&r.base.root.stage==1,"actual authoritative final callback binding");self.record(2,2);self.rulesCallback(context);
 }
 void run(std::ostream& out){
  auto& s=startup.services;require(!current&&s.systems.count()==2&&s.systems.count(true)==1&&s.systems.entry(0)==s.configRoot.identity&&s.systems.entry(1)==uintptr_t(&rules),"actual combined root order before dispatch");
  configCallback=s.configNode.preEntity;rulesCallback=rules.rootNode.preEntity;require(configCallback&&rulesCallback&&configCallback!=&configEntry&&rulesCallback!=&rulesEntry,"real callbacks before instrumentation");
  for(auto* part:startup.parts)require(uintptr_t(part)>UINT32_MAX&&part->frame(startup.cache.selectedThreadSlot())==nullptr&&part->taggedFreeState()==0x70006,"actual native pre-dispatch sections");
  require(uintptr_t(this)>UINT32_MAX&&uintptr_t(&cacheEvent)>UINT32_MAX&&uintptr_t(&configEntry)>UINT32_MAX&&uintptr_t(&rulesEntry)>UINT32_MAX&&uintptr_t(configCallback)>UINT32_MAX&&uintptr_t(rulesCallback)>UINT32_MAX&&uintptr_t(s.configNode.context)>UINT32_MAX&&uintptr_t(rules.rootNode.context)>UINT32_MAX,"fullwidth native callbacks/contexts/observer");
  current=this;s.configNode.preEntity=&configEntry;rules.rootNode.preEntity=&rulesEntry;startup.cache.setObserver({this,&cacheEvent});
  s.systems.levelPreEntity();
  startup.cache.setObserver({&startup,&StartedOwnedObservation::cacheEvent});s.configNode.preEntity=configCallback;rules.rootNode.preEntity=rulesCallback;current=nullptr;
  require(trace.size()==14&&s.configNode.preEntity==configCallback&&rules.rootNode.preEntity==rulesCallback&&startup.trace.size()==7,"actual callbacks restored and independent traces retained");
  for(auto* part:startup.parts){require(part->taggedFreeState()==0x90006&&part->freeCount()==6&&startup.cache.actualUsage(part).items==0,"both actual callback cache scopes released");for(unsigned i=0;i<32;++i)require(part->frame(i)==nullptr,"no remaining native callback frame");}
  for(const auto& row:trace)for(auto value:row)put(out,value);require(bool(out),"native dispatcher trace write");
 }
};
