#pragma once
#include "studio_cvar_startup_candidate.h"
#include "source_event_debug_configuration_candidate.h"
#include "source_material_patch_policy_candidate.h"
// Bounded unique-name registration/common-node ownership. Composes the existing
// startup/shutdown protocol and event value owner;does not implement arbitrary
// ConVar aliases,setters,commands,callbacks or ICvar binary ABI.
struct SourceConsoleRegistrationNodeCandidate : StudioCvarPendingNodeCandidate {
 std::string name;SourceEventDebugValueCandidate* value=nullptr;
 uint32_t owner=UINT32_MAX,flags=0;bool registered=false;
};
struct SourceConsoleRegistryCandidate {
 uint32_t nextModule=0;StudioCvarPendingNodeCandidate* head=nullptr;
 static SourceConsoleRegistrationNodeCandidate* node(StudioCvarPendingNodeCandidate* n){return static_cast<SourceConsoleRegistrationNodeCandidate*>(n);}
 SourceConsoleRegistrationNodeCandidate* find(const std::string& name)const{
  const auto key=sourceMaterialPatchLowerCandidate(name);
  for(auto* p=head;p;p=p->next)if(sourceMaterialPatchLowerCandidate(node(p)->name)==key)return node(p);return nullptr;
 }
 uint32_t allocateModule(){return nextModule++;}
 void add(SourceConsoleRegistrationNodeCandidate& value){
  if(value.registered)return;
  if(value.name.empty()||find(value.name))throw std::runtime_error("console unique nonempty names required");
  value.registered=true;value.next=head;head=&value;
 }
 void unregisterModule(uint32_t owner){
  // Original rebuild reverses all surviving nodes while detaching this module.
  StudioCvarPendingNodeCandidate* survivors=nullptr;
  for(auto* p=head;p;){auto* next=p->next;if(node(p)->owner==owner){node(p)->registered=false;p->next=nullptr;}else{p->next=survivors;survivors=p;}p=next;}head=survivors;
 }
};
struct SourceConsoleRegistrationOpsCandidate {
 SourceConsoleRegistryCandidate& registry;StudioShutdownServicesCandidate& services;
 uint32_t cvarSlot8(uintptr_t){return registry.allocateModule();}
 void nodeSlot3(StudioCvarPendingNodeCandidate* p,uint32_t flags){if(flags)throw std::runtime_error("only checked engine module flags0 supported");SourceConsoleRegistryCandidate::node(p)->flags|=flags;}
 void nodeSlot11(StudioCvarPendingNodeCandidate* p){auto* n=SourceConsoleRegistryCandidate::node(p);n->owner=services.cvarHandle;registry.add(*n);}
 void checkTrivialDomain()const{for(auto* p=registry.head;p;p=p->next)if(SourceConsoleRegistryCandidate::node(p)->flags)throw std::runtime_error("only checked console flags0/max slots1/empty setters supported");}
 void cvarSlot31(uintptr_t){checkTrivialDomain();} // max slots1, no split controls.
 void cvarSlot40(uintptr_t){checkTrivialDomain();} // No setter queue API in this bounded registry.
 void cvarSlot32(uintptr_t,uint32_t){checkTrivialDomain();} // max slots1 retirement.
 void cvarSlot11(uintptr_t,uint32_t owner){registry.unregisterModule(owner);}
};
