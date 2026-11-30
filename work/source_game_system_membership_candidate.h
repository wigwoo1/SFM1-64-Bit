#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>

// Bounded per-frame root systems: retained capacity4, no per-frame subtype,
// no duplicate registration, and retirement only after the one startup drain.
struct SourceRootGameSystemCandidate { uintptr_t identity=0,next=0,name=0;uint32_t stage=0; };
struct SourceGameSystemMembershipCandidate {
    std::array<uintptr_t,4> slots{},perFrame{};
    uint32_t count=0,perFrameCount=0;uintptr_t deferred=0;bool started=false;
    void append(uintptr_t identity) {
        if(!identity||count>=slots.size())throw std::invalid_argument("bounded root-system capacity");
        slots[count++]=identity;perFrame[perFrameCount++]=identity;
    }
    void construct(SourceRootGameSystemCandidate& object,uintptr_t identity,uintptr_t name) {
        object.identity=identity;object.name=name;object.stage=1;
        if(started)append(identity);
        else {object.next=deferred;deferred=identity;}
    }
    template<class Lookup,class Observe>void start(Lookup lookup,Observe observe) {
        if(started)throw std::invalid_argument("single startup drain required");
        for(uintptr_t p=deferred;p;p=lookup(p).next)append(p);
        // Native drain leaves the per-frame-root deferred head retained after
        // startup; it must not be traversed again or treated as active ownership.
        started=true;
        for(uint32_t i=0;i<count;++i){observe(0u);observe(1u);observe(2u);observe(3u);}
    }
    void retire(SourceRootGameSystemCandidate& object) {
        if(!started||object.stage!=1)throw std::invalid_argument("live started root system required");
        object.stage=2;
        for(uint32_t i=0;i<count;++i)if(slots[i]==object.identity){
            for(uint32_t j=i;j+1<count;++j)slots[j]=slots[j+1];
            --count;
            for(uint32_t k=0;k<perFrameCount;++k)if(perFrame[k]==object.identity){
                for(uint32_t j=k;j+1<perFrameCount;++j)perFrame[j]=perFrame[j+1];
                --perFrameCount;return;
            }
            throw std::invalid_argument("per-frame membership required");
        }
        throw std::invalid_argument("registered root system required");
    }
};
