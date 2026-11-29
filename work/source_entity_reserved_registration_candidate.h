#pragma once
#include <stdexcept>
#include "source_entity_list_initialize_candidate.h"
#include "source_base_entity_zero_construction_candidate.h"
#include "source_server_network_attach_candidate.h"

// Bounded logical registration: fresh reserved slots0..2048, no listeners.
// Not an engine ABI, allocator, removal API, or general registration interface.
// globalWords[0..2] are now authenticated numeric highest/total/networked counts.
// The opaque constructor markers at[3..7] NEVER hold native pointer addresses.
// Listener registration/storage and free-list allocation remain unsupported.
template<class Observe>
uint32_t sourceEntityReservedRegisterCandidate(SourceEntityListInitialStateCandidate& owner,
    bool globalList,SourceBaseEntityInitialStateCandidate& entity,
    SourceServerEdictStateCandidate* edict,uintptr_t identity,uint32_t index,
    int32_t serialOverride,uint32_t& output,Observe observe){
    constexpr size_t handleSlot=size_t(SourceBaseEntityInitialReferenceCandidate::Slot354);
    if(index>=owner.firstFreeSlot||!identity||entity.network.slot08!=identity||
        entity.network.slot0c!=reinterpret_cast<uintptr_t>(edict)||
        entity.references[handleSlot]!=UINT32_MAX||serialOverride< -1||serialOverride>32767)
        throw std::invalid_argument("fresh reserved entity registration precondition");
    auto& slot=owner.slots[index];
    if(slot.entity||slot.previous!=int32_t(index)||slot.next!=int32_t(index)||
        (globalList&&(owner.globalWords[3]||owner.globalWords[4]||owner.globalWords[5]||owner.globalWords[6]||owner.globalWords[7])))
        throw std::invalid_argument("unoccupied reserved slot and empty listeners required");
    slot.entity=identity;
    if(serialOverride!=-1)slot.serial=uint32_t(serialOverride);
    observe(0u); // Actual link helper entry; output and entity handle still old.
    slot.next=-1;slot.previous=owner.activeTail;
    if(owner.activeTail==-1)owner.activeHead=int32_t(index);
    else owner.slots[size_t(owner.activeTail)].next=int32_t(index);
    owner.activeTail=int32_t(index);
    output=index|(slot.serial<<16);
    observe(1u); // Actual entity handle setter entry.
    entity.references[handleSlot]=output;
    if(edict)edict->serial=(output>>16)&0x3ffu;
    observe(2u); // Actual base no-op or global OnAdd entry.
    if(globalList){
        ++owner.globalWords[1];
        if(index>owner.globalWords[0])owner.globalWords[0]=index;
        observe(3u); // Actual identity getter, after highest/total update.
        if(edict)++owner.globalWords[2];
    }
    return output;
}
