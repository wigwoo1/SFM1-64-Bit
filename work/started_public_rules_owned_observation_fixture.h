#pragma once
// Native test observations only. Generic empty sections are genuine owned
// resources, not native implementations of the original three model clients.
struct StartedOwnedObservation {
 Cache& cache;std::array<Cache::Section*,3> parts;Services& services;
 uintptr_t rulesIdentity=0;std::vector<std::array<uint32_t,5>> trace;
 inline static StartedOwnedObservation* current=nullptr;
 StartedOwnedObservation(Cache& c,std::array<Cache::Section*,3> p,Services& s):cache(c),parts(p),services(s){require(!current,"exclusive started observation");current=this;trace.reserve(7);}
 static void noRetirement(void*,const SourceCacheNotificationCandidate&)noexcept{ExitProcess(97);}
 void record(unsigned kind,unsigned id){
  require(trace.size()<7,"only actual config startup entries in this profile");std::array<uint32_t,5> row{{kind,id,0,0,0}};
  for(unsigned i=0;i<3;++i){const auto* frame=parts[i]->frame(cache.selectedThreadSlot());row[i+2]=frame?frame->depth:0;}trace.push_back(row);
 }
 static void cacheEvent(void* context,unsigned kind,const void* section,uint32_t)noexcept{
  try{auto& a=*static_cast<StartedOwnedObservation*>(context);require(kind==0||kind==3,"only actual Begin/End");const auto found=std::find(a.parts.begin(),a.parts.end(),section);require(found!=a.parts.end(),"actual native section receiver");a.record(kind==0?0u:1u,unsigned(found-a.parts.begin())+1);}catch(...){ExitProcess(98);}
 }
 static bool initializeConfig(void* context){
  require(current&&context==&current->services,"actual config callback receiver");auto& a=*current;auto& s=a.services;
  require(s.systems.started()&&&s.configNode.root==&s.configRoot&&s.configRoot.identity==uintptr_t(&s.configRoot)&&s.configNode.context==&s,"one authoritative actual config root/context");a.record(2,1);
  return Services::initializeConfig(context); // Observe, then delegate actual leaf.
 }
 unsigned id(uintptr_t p)const{
  if(!p)return 0;if(p==UINT64_C(0xa5a5a5a5a5a5a5a5))return 0xa5a5a5a5u;if(p==uintptr_t(&services.configRoot))return 1;
  require(rulesIdentity&&p==rulesIdentity,"known live/retained native owner identity");return 2;
 }
 void snapshot(std::ostream& out,unsigned phase){
  require(phase<=6,"bounded started phase");auto& s=services;auto& systems=s.systems;
  require(&s.configNode.root==&s.configRoot&&uintptr_t(&s.configRoot)>UINT32_MAX&&uintptr_t(&s.configNode)>UINT32_MAX&&uintptr_t(&s)>UINT32_MAX&&uintptr_t(&systems)>UINT32_MAX&&uintptr_t(this)>UINT32_MAX&&uintptr_t(&cacheEvent)>UINT32_MAX&&uintptr_t(&initializeConfig)>UINT32_MAX,"actual fullwidth borrowed config/system/cache observer identities");
  put(out,uint32_t(phase));put(out,uint32_t(systems.started()));put(out,uint32_t(id(systems.ordinaryDeferred())));put(out,uint32_t(id(systems.frameDeferredIdentity())));
  for(bool frame:{false,true}){const auto capacity=systems.capacity(frame);put(out,capacity);put(out,systems.count(frame));for(unsigned i=0;i<capacity;++i)put(out,uint32_t(id(systems.entry(i,frame))));}
  for(auto* part:parts){const auto* active=part->frame(cache.selectedThreadSlot());put(out,active?active->depth:0u);put(out,part->taggedFreeState());require(!active&&cache.actualUsage(part).items==0,"no fake model resources or retained frames");for(unsigned i=0;i<32;++i)require(part->frame(i)==nullptr,"all cache frame slots empty");}
  put(out,uint32_t(trace.size()));for(const auto& row:trace)for(auto value:row)put(out,value);require(bool(out),"actual started membership/cache wire");
 }
 ~StartedOwnedObservation(){current=nullptr;}
};
