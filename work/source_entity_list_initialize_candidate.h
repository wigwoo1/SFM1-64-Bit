#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// Logical slot/link initialization, not an original C++ ABI layout. Entity
// identities retain native pointer width; links are explicit slot indices.
// Fresh construction only: no live entities may be discarded through this API.
struct SourceEntityListInitialSlotCandidate {
    uintptr_t entity=0;
    uint32_t serial=0;
    int32_t previous=-1,next=-1;
};
struct SourceEntityListInitialStateCandidate {
    static constexpr size_t slotCount=8192,firstFreeSlot=2049;
    uintptr_t interfaceIdentity=0;
    std::array<SourceEntityListInitialSlotCandidate,slotCount> slots{};
    int32_t activeHead=-1,activeTail=-1,freeHead=-1,freeTail=-1;
    std::array<uint32_t,8> globalWords{};
    uint8_t globalFlag=0;
};
template<class RandomInt>
void sourceEntityListInitializeCandidate(SourceEntityListInitialStateCandidate& owner,
    uintptr_t identity,bool globalList,RandomInt randomInt){
    owner.interfaceIdentity=identity;
    owner.activeHead=owner.activeTail=owner.freeHead=owner.freeTail=-1;
    for(size_t i=0;i<owner.slots.size();++i){
        auto& slot=owner.slots[i];slot.entity=0;
        slot.serial=uint32_t(randomInt(0,32767))&0x7fffu;
        slot.previous=slot.next=int32_t(i);
    }
    for(size_t i=owner.firstFreeSlot;i<owner.slots.size();++i){
        auto& slot=owner.slots[i];slot.previous=i==owner.firstFreeSlot?-1:int32_t(i-1);
        slot.next=i+1==owner.slots.size()?-1:int32_t(i+1);
    }
    owner.freeHead=int32_t(owner.firstFreeSlot);owner.freeTail=int32_t(owner.slots.size()-1);
    if(globalList){owner.globalWords.fill(0);owner.globalFlag=0;}
}
