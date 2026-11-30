#pragma once
#include "source_event_schema_int32_candidate.h"
#include "owner_symbol_pointer_growth_candidate.h"
#include <algorithm>
// Borrowed listener addresses; only the separately allocated wrapper belongs to
// this component. No dispatch,console registration or allocator-failure claim.
struct SourceEventListenerWrapperCandidate {uintptr_t listener;uint32_t mode;};
template<class Storage>struct SourceEventListenerRegistryCandidate {
 struct Slots {uintptr_t* data=nullptr;int32_t capacity=0;uint32_t count=0;};
 SourceEventSchemaRegistryCandidate& schemas;Storage& storage;
 Slots listeners;std::vector<Slots> events;std::vector<std::string> missing;
 SourceEventListenerRegistryCandidate(SourceEventSchemaRegistryCandidate& s,Storage& a):schemas(s),storage(a){}
 void sync(){events.resize(schemas.descriptors.size());}
 void append(Slots& a,uintptr_t id){if(a.count==uint32_t(a.capacity))growRecoveredStorageCandidate(a.data,a.capacity,0,1,8,storage);a.data[a.count++]=id;}
 static bool erase(Slots& a,uintptr_t id){for(uint32_t i=0;i<a.count;++i)if(a.data[i]==id){std::move(a.data+i+1,a.data+a.count,a.data+i);--a.count;return true;}return false;}
 int32_t add(uintptr_t listener,const char* name,bool server){
  if(!name)return -1;const auto lower=sourceMaterialPatchLowerCandidate(name);size_t index=0;
  for(;index<schemas.descriptors.size();++index)if(sourceMaterialPatchLowerCandidate(schemas.descriptors[index].name)==lower)break;
  if(!*name||index==schemas.descriptors.size()){missing.emplace_back(name);return -1;}
  if(!listener)return -1;sync();uintptr_t wrapper=0;
  for(uint32_t i=0;i<listeners.count;++i)if(storage.wrapper(listeners.data[i]).listener==listener){wrapper=listeners.data[i];break;}
  if(!wrapper){wrapper=storage.newWrapper(listener,server?0u:1u);append(listeners,wrapper);}
  auto& event=events[index];bool present=false;for(uint32_t i=0;i<event.count;++i)if(event.data[i]==wrapper)present=true;if(!present)append(event,wrapper);
  // Checked initial dictionary/insertion domain: its ID equals stable descriptor
  // index. Post-reset dictionary-slot reuse has not been verified here.
  return int32_t(index);
 }
 void remove(uintptr_t listener){uintptr_t wrapper=0;for(uint32_t i=0;i<listeners.count;++i)if(storage.wrapper(listeners.data[i]).listener==listener){wrapper=listeners.data[i];break;}
  if(!wrapper)return;for(auto& event:events)(void)erase(event,wrapper);(void)erase(listeners,wrapper);storage.retireWrapper(wrapper);
 }
 void clear(Slots& a){storage.release(a.data);a={};}
 void reset(){for(auto& event:events)clear(event);events.clear();for(uint32_t i=0;i<listeners.count;++i)storage.retireWrapper(listeners.data[i]);clear(listeners);schemas.reset();}
};
