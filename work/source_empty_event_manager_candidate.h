#pragma once
#include <cstdint>
#include <stdexcept>

// Logical empty-manager lifecycle only. Original offsets/vtables are solely
// test-wire details. No definitions, subscriptions or event dispatch are implied.
struct SourceEmptyEventManagerCandidate {
    enum class Phase { Unconstructed,Live,Retired } phase=Phase::Unconstructed;
    uint32_t symbolRoot=0xffff,symbolLast=UINT32_MAX,symbolGrowth=8;
    uint32_t dictionaryRoot=UINT32_MAX,dictionaryFree=UINT32_MAX,dictionaryLast=UINT32_MAX;
    uint64_t retiredSymbolAllocation=0; // Identity only; never dereferenced.
    bool changed=false;
    template<class Storage>void construct(Storage& storage){
        if(phase!=Phase::Unconstructed)throw std::invalid_argument("fresh empty manager required");
        auto allocation=storage.allocateSymbolNodes(16);
        retiredSymbolAllocation=storage.identity(allocation);
        storage.releaseSymbolNodes(allocation);
        phase=Phase::Live;changed=true;
    }
    void reset(){
        if(phase!=Phase::Live)throw std::invalid_argument("live empty manager required");
        changed=true;
    }
    void retire(){reset();phase=Phase::Retired;}
};
