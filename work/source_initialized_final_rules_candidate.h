#pragma once
#include "source_started_public_rules_owner_candidate.h"

// Explicit extension of the verified actual started owner. Reuses its real
// construction/retirement and actual root; no second service/root or flag flip.
// One successful late Init is verified. Failure after side effects is not a
// transaction; an attempted Init cannot silently retry/replay those effects.
template<class Memory,class Memberships,class Teams,class Systems>
struct SourceInitializedFinalRulesCandidate : SourceStartedFinalRulesCandidate<Memory,Memberships,Teams,Systems> {
 using Base=SourceStartedFinalRulesCandidate<Memory,Memberships,Teams,Systems>;
 using Self=SourceInitializedFinalRulesCandidate;
 using Observation=void(*)(void*,unsigned,const Self&,bool,bool)noexcept;
 bool initAttempted=false,initialized=false;
private:
 void* observationContext=nullptr;Observation observation=nullptr;
 void observed(unsigned phase,bool force=false,bool returned=false)const noexcept{if(observation)observation(observationContext,phase,*this,force,returned);}
 // Installed final +A8 thunk forwards the actual owner and forced flag to
 // the common skill/config helper; these are typed calls, not original ABI.
 void invokeSkill(bool force){observed(2,force);auto& s=this->finalServices;s.skill.invoke(force,s.mapName);}
 void forwardSkill(bool force){observed(1,force);invokeSkill(force);}
public:
 SourceInitializedFinalRulesCandidate(SourceStartedFinalRulesServicesCandidate<Systems>& services,Memory& memory,Memberships& subscriptions,Teams& teams):Base(services,memory,subscriptions,teams){}
 void setInitObservation(void* context,Observation callback){
  if(initAttempted||bool(context)!=bool(callback))throw std::invalid_argument("complete observer before first Init required");observationContext=context;observation=callback;
 }
 bool initialize(){
  auto& s=this->finalServices;
  if(initAttempted||!this->live||!this->finalReady||this->base.root.stage!=1||&this->rootNode.root!=&this->base.root||this->base.root.identity!=uintptr_t(this)||this->rootNode.context!=this||s.base.currentRules!=uintptr_t(this)||s.retired||!s.systems.started()||s.systems.count()!=2||s.systems.count(true)!=1||s.systems.entry(0)!=s.configRoot.identity||s.systems.entry(1)!=uintptr_t(this)||s.systems.entry(0,true)!=uintptr_t(this))
   throw std::invalid_argument("one first Init of actual registered live final owner required");
  initAttempted=true;observed(0);forwardSkill(true);initialized=true;const bool result=true;observed(3,false,result);return result;
 }
 static bool initializeRegistered(void* context){if(!context)throw std::invalid_argument("actual Init owner context required");return static_cast<Self*>(context)->initialize();}
 template<class Files,class Host,class Diagnostic>void construct(Files& files,Host& host,Diagnostic diagnostic){
  Base::construct(files,host,diagnostic);
  // Construction registers late without initializing. Install this actual
  // derived capability before returning the owner to its public factory.
  if(this->rootNode.context!=this||this->base.root.identity!=uintptr_t(this))throw std::runtime_error("actual fullwidth derived owner binding required");
  this->rootNode.initialize=&initializeRegistered;
 }
 template<class Files,class Host,class Diagnostic>static std::unique_ptr<Self> create(SourceStartedFinalRulesServicesCandidate<Systems>& services,Memory& memory,Memberships& subscriptions,Teams& teams,Files& files,Host& host,Diagnostic diagnostic){
  auto result=std::make_unique<Self>(services,memory,subscriptions,teams);result->construct(files,host,diagnostic);return result;
 }
};
