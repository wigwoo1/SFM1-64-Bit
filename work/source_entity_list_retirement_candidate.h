#pragma once
#include "source_entity_reserved_registration_candidate.h"

// Logical lifecycle on the already initialized owner. Storage remains owned by
// the caller; removal invalidates identity but does NOT destroy/free an entity.
// No native ABI/vtable or engine-record allocation is reconstructed here.
template<class Observe>
bool sourceEntityListRemoveCandidate(SourceEntityListInitialStateCandidate& owner,
    bool globalList,uint32_t index,SourceBaseEntityInitialStateCandidate* entity,
    SourceServerEdictStateCandidate* edict,uintptr_t identity,Observe observe){
    if(index>=owner.slotCount)throw std::invalid_argument("entity slot out of range");
    auto& slot=owner.slots[index];
    if(!slot.entity)return false;
    constexpr size_t handleSlot=size_t(SourceBaseEntityInitialReferenceCandidate::Slot354);
    if(!entity||!identity||slot.entity!=identity||entity->network.slot08!=identity||
        entity->network.slot0c!=reinterpret_cast<uintptr_t>(edict)||
        entity->references[handleSlot]!=(index|(slot.serial<<16)))
        throw std::invalid_argument("live entity registration required");
    observe(0u); // Real setter receives INVALID, while old slot is still live.
    entity->references[handleSlot]=UINT32_MAX;if(edict)edict->serial=1023;
    observe(1u); // Real OnRemove receives the OLD packed slot handle.
    if(globalList){observe(2u);if(edict)--owner.globalWords[2];--owner.globalWords[1];}
    slot.serial=(slot.serial+1)&0x7fffu;slot.entity=0;
    if(slot.previous!=int32_t(index)){
        if(slot.previous!=-1)owner.slots[size_t(slot.previous)].next=slot.next;
        else owner.activeHead=slot.next;
        if(slot.next!=-1)owner.slots[size_t(slot.next)].previous=slot.previous;
        else owner.activeTail=slot.previous;
        slot.previous=slot.next=int32_t(index);
    }
    // Authenticated removal threshold differs from initializer firstFreeSlot.
    if(index>=2048){
        observe(3u);slot.next=-1;slot.previous=owner.freeTail;
        if(owner.freeTail!=-1)owner.slots[size_t(owner.freeTail)].next=int32_t(index);
        else owner.freeHead=int32_t(index);
        owner.freeTail=int32_t(index);
    }
    return true;
}

// Consume an actual free-head slot, preserving its initialized/advanced serial.
// Bounded to nonempty free list and no listeners. Exhaustion/warning contract
// and listener ownership are separate work. All identities retain native width.
template<class Observe>
uint32_t sourceEntityFreeRegisterCandidate(SourceEntityListInitialStateCandidate& owner,
    bool globalList,SourceBaseEntityInitialStateCandidate& entity,
    SourceServerEdictStateCandidate* edict,uintptr_t identity,uint32_t& output,Observe observe){
    constexpr size_t handleSlot=size_t(SourceBaseEntityInitialReferenceCandidate::Slot354);
    if(owner.freeHead<0||size_t(owner.freeHead)>=owner.slotCount||!identity||
        entity.network.slot08!=identity||entity.network.slot0c!=reinterpret_cast<uintptr_t>(edict)||
        entity.references[handleSlot]!=UINT32_MAX||
        (globalList&&(owner.globalWords[3]||owner.globalWords[4]||owner.globalWords[5]||owner.globalWords[6]||owner.globalWords[7])))
        throw std::invalid_argument("nonempty free list, invalid entity handle and empty listeners required");
    const auto index=uint32_t(owner.freeHead);auto& slot=owner.slots[index];
    if(slot.entity||slot.previous!=-1)throw std::invalid_argument("unoccupied free head required");
    owner.freeHead=slot.next;
    if(slot.next!=-1)owner.slots[size_t(slot.next)].previous=-1;else owner.freeTail=-1;
    slot.previous=slot.next=int32_t(index);slot.entity=identity;observe(0u);
    slot.next=-1;slot.previous=owner.activeTail;
    if(owner.activeTail!=-1)owner.slots[size_t(owner.activeTail)].next=int32_t(index);
    else owner.activeHead=int32_t(index);
    owner.activeTail=int32_t(index);output=index|(slot.serial<<16);observe(1u);
    entity.references[handleSlot]=output;if(edict)edict->serial=(output>>16)&1023;observe(2u);
    if(globalList){++owner.globalWords[1];if(index>owner.globalWords[0])owner.globalWords[0]=index;observe(3u);if(edict)++owner.globalWords[2];}
    return output;
}
