#pragma once
#include "source_pending_string_control_candidate.h"
#include "source_console_registration_candidate.h"

// A typed numeric control with common console-list membership. The registry's
// legacy event-debug value pointer is intentionally unused: this control's
// numeric/string authority is value, not a second event-debug shadow object.
struct SourceWhitelistTraceControlCandidate {
 static constexpr const char* helpText="If set to 1, the server will print a message whenever a client is verifying a CRC for a file.";
 SourcePendingStringControlCandidate value;
 SourceConsoleRegistrationNodeCandidate node;
 void construct(StudioCvarStartupCandidate& startup){
  if(value.stage||node.registered)throw std::logic_error("fresh whitelist trace control required");
  value.construct("0");node.name="sv_pure_trace";node.flags=0x80000;
  node.next=startup.head;startup.head=&node;
 }
 bool spewEnabled()const{if(value.stage!=1)throw std::logic_error("live whitelist trace control required");return value.integer>0;}
 SourcePendingStringControlCandidate* findValue(SourceConsoleRegistryCandidate& registry,const std::string& name){return registry.find(name)==&node?&value:nullptr;}
 void retire(){if(node.registered)throw std::logic_error("unregister before whitelist trace retirement");value.retire();std::vector<uint8_t>().swap(value.bytes);}
};
// This named extension admits only the tested single-slot, empty setter-queue
// domain with ordinary flags0 or the real trace control's80000 flag. The frozen
// event-only adapter retains its original flags0 restriction.
struct SourceWhitelistTraceRegistrationOpsCandidate : SourceConsoleRegistrationOpsCandidate {
 SourceWhitelistTraceRegistrationOpsCandidate(SourceConsoleRegistryCandidate& context,StudioShutdownServicesCandidate& state):SourceConsoleRegistrationOpsCandidate{context,state}{}
 void checkedDomain()const{for(auto* p=registry.head;p;p=p->next){auto flags=SourceConsoleRegistryCandidate::node(p)->flags;if(flags!=0&&flags!=0x80000)throw std::logic_error("unverified trace registry flag profile");}}
 void cvarSlot31(uintptr_t){checkedDomain();}
 void cvarSlot40(uintptr_t){checkedDomain();}
 void cvarSlot32(uintptr_t,uint32_t){checkedDomain();}
};
