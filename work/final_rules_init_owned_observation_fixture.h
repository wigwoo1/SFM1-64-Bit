#pragma once
// TEST ONLY observe actual typed Init/forward/helper/return entries. The helper
// executes real registered controls/files/queues; traces are not canned results.
std::vector<std::array<uint32_t,7>> ownedInitTrace;
void observeOwnedFinalInit(void* context,unsigned phase,const Rules& owner,bool force,bool returned)noexcept{
 try{
  auto* cache=StartedOwnedObservation::current;require(cache&&context==cache&&phase==ownedInitTrace.size()&&phase<4,"ordered actual native initializer observations");
  require(&owner.rootNode.root==&owner.base.root&&owner.rootNode.context==&owner&&owner.base.root.identity==uintptr_t(&owner)&&owner.finalServices.base.currentRules==uintptr_t(&owner),"actual authoritative published native Init receiver");
  require(uintptr_t(&owner)>UINT32_MAX&&uintptr_t(&owner.base.root)>UINT32_MAX&&uintptr_t(&owner.rootNode)>UINT32_MAX&&uintptr_t(&observeOwnedFinalInit)>UINT32_MAX&&uintptr_t(context)>UINT32_MAX,"fullwidth actual initializer owner/root/node/observer/context");
  std::array<uint32_t,7> row{{phase,uint32_t(phase<3),uint32_t(force),uint32_t(returned),0,0,0}};
  for(unsigned i=0;i<3;++i){auto* frame=cache->parts[i]->frame(cache->cache.selectedThreadSlot());row[4+i]=frame?frame->depth:0;}
  ownedInitTrace.push_back(row);
 }catch(...){ExitProcess(96);}
}
