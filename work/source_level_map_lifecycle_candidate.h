#pragma once
#include "source_initialized_final_rules_candidate.h"
#include <cstring>
#include <string_view>
#include <thread>

// Named bounded extension, preserving the sole authoritative config root.
// The installed config shutdown +18/+1C methods set/clear its +44 byte.
template<class Systems>struct SourceLevelMapServicesCandidate : SourceStartedFinalRulesServicesCandidate<Systems> {
 using Base=SourceStartedFinalRulesServicesCandidate<Systems>;
 bool levelShutdownActive=false;
 explicit SourceLevelMapServicesCandidate(Systems& systems):Base(systems){}
 static SourceLevelMapServicesCandidate& fromContext(void* context){
  auto& self=*static_cast<SourceLevelMapServicesCandidate*>(static_cast<Base*>(context));
  if(self.retired||self.configRoot.stage!=1)throw std::invalid_argument("live actual config root required");return self;
 }
 static void shutdownPre(void* context){fromContext(context).levelShutdownActive=true;}
 static void shutdownPost(void* context){fromContext(context).levelShutdownActive=false;}
};

// Independently owned equivalent of the successful map-name wrapper and its
// two real shutdown dispatches. Borrows the actual started services/roots/cache.
// Native typed semantics, not original C++ ABI. Only these two known callback
// owners are supported; arbitrary callback mutation/concurrency is unverified.
template<class Memory,class Services,class Rules,class Frames>class SourceLevelMapLifecycleCandidate {
 Memory& memory;Services& services;Rules& rules;Frames& frames;
 char* map=nullptr;size_t extent=0;unsigned stage=0;bool busy=false;
 std::thread::id ownerThread=std::this_thread::get_id();
 using Callback=void(*)(void*);
public:
 using Observation=void(*)(void*,unsigned,uintptr_t,void*,Callback)noexcept;
private:
 void* observationContext=nullptr;Observation observation=nullptr;
 void validate()const{
  auto& systems=services.systems;
  if(std::this_thread::get_id()!=ownerThread||busy||services.retired||!rules.initialized||!rules.live||!systems.started()||systems.count()!=2||systems.count(true)!=1||
     systems.entry(0)!=services.configRoot.identity||systems.entry(1)!=uintptr_t(&rules)||systems.entry(0,true)!=uintptr_t(&rules)||
     services.configRoot.stage!=1||rules.base.root.stage!=1||&services.configNode.root!=&services.configRoot||&rules.rootNode.root!=&rules.base.root||
     services.configNode.context!=static_cast<typename Services::Base*>(&services)||rules.rootNode.context!=&rules||services.base.currentRules!=uintptr_t(&rules))
   throw std::invalid_argument("idle owner-thread initialized actual config/final roots required");
 }
 struct Leave{bool& value;~Leave(){value=false;}};
 void reverse(bool post){
  // Read actual registered membership in reverse. No copied or desired list.
  const auto count=services.systems.count();
  for(auto i=count;i>0;--i){
   const auto identity=services.systems.entry(i-1);void* context=nullptr;Callback callback=nullptr;
   if(identity==services.configRoot.identity){context=services.configNode.context;callback=post?&Services::shutdownPost:&Services::shutdownPre;}
   else if(identity==rules.base.root.identity){context=rules.rootNode.context;callback=&Rules::knownPreEntity;}
   else throw std::invalid_argument("shutdown capability for actual registered root required");
   frames.withFrames([&]{if(observation)observation(observationContext,post?4u:3u,identity,context,callback);callback(context);});
   if(services.systems.count()!=count||services.systems.entry(0)!=services.configRoot.identity||services.systems.entry(1)!=uintptr_t(&rules))
    throw std::invalid_argument("callback membership mutation outside verified profile");
  }
 }
 void release(){if(map){memory.release(map);map=nullptr;extent=0;}}
public:
 SourceLevelMapLifecycleCandidate(Memory& m,Services& s,Rules& r,Frames& f):memory(m),services(s),rules(r),frames(f){validate();if(s.levelShutdownActive)throw std::invalid_argument("fresh level shutdown state required");}
 SourceLevelMapLifecycleCandidate(const SourceLevelMapLifecycleCandidate&)=delete;
 SourceLevelMapLifecycleCandidate&operator=(const SourceLevelMapLifecycleCandidate&)=delete;
 // Exceptional destruction releases only this owned storage, never invents
 // system callbacks. Normal verified retirement requires shutdownPre/Post.
 ~SourceLevelMapLifecycleCandidate(){release();}
 const char* name()const{return map;}
 size_t bytes()const{return extent;}
 unsigned state()const{return stage;}
 void setObservation(void* context,Observation callback){validate();if(bool(context)!=bool(callback))throw std::invalid_argument("complete observer binding required");observationContext=context;observation=callback;}
 void preEntity(std::string_view input){
  validate();if(stage>1||services.levelShutdownActive||input.size()>=INT32_MAX||input.find('\0')!=std::string_view::npos)
   throw std::invalid_argument("bounded non-NUL map bytes before shutdown required");
  // Reject aliasing before the original successful free-before-allocate order.
  if(map&&!input.empty()){
   const auto a=uintptr_t(input.data()),b=uintptr_t(map);
   if(a>UINTPTR_MAX-input.size()||(a<b+extent&&b<a+input.size()))throw std::invalid_argument("map input must not alias its previous owner");
  }
  busy=true;Leave leave{busy};stage=4;release();
  extent=input.size()+1;map=static_cast<char*>(memory.allocate(extent));
  if(!map){extent=0;throw std::bad_alloc();}
  if(!input.empty())std::memcpy(map,input.data(),input.size());map[input.size()]=0;
  services.systems.levelPreEntity();stage=1;
  // If allocation or a callback fails, state4 disallows replay. Original failure
  // semantics and transactional replacement are NOT established by this gate.
 }
 void shutdownPre(){validate();if(stage!=1)throw std::invalid_argument("active map required before shutdown");busy=true;Leave leave{busy};stage=4;reverse(false);stage=2;}
 void shutdownPost(){validate();if(stage!=2)throw std::invalid_argument("shutdown-pre must precede shutdown-post");busy=true;Leave leave{busy};stage=4;reverse(true);release();stage=3;}
};
