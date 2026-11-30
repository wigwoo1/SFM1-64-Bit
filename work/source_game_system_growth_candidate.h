#pragma once
#include "source_game_system_membership_candidate.h"
#include "owner_symbol_pointer_growth_candidate.h"
#include <algorithm>

// Normal successful-storage path of the system pointer vectors. The reference
// keeps its eight-entry zero-capacity policy; owned entries have native width.
template<class Allocator>struct SourceGameSystemGrowingMembershipCandidate {
    uintptr_t* slots=nullptr;uintptr_t* perFrame=nullptr;
    int32_t capacity=4,perFrameCapacity=4;
    uint32_t count=0,perFrameCount=0;uintptr_t deferred=0;bool started=false;
    Allocator& allocator;
    explicit SourceGameSystemGrowingMembershipCandidate(Allocator& service):allocator(service){
        slots=allocator.allocate(4*sizeof(uintptr_t));perFrame=allocator.allocate(4*sizeof(uintptr_t));
    }
    void appendTo(uintptr_t*& data,int32_t& limit,uint32_t& size,uintptr_t id){
        if(size>=uint32_t(limit))growRecoveredStorageCandidate(data,limit,0,1,8,allocator);
        data[size++]=id;
    }
    void append(uintptr_t identity){
        if(!identity)throw std::invalid_argument("root identity required");
        appendTo(slots,capacity,count,identity);appendTo(perFrame,perFrameCapacity,perFrameCount,identity);
    }
    void construct(SourceRootGameSystemCandidate& object,uintptr_t identity,uintptr_t name){
        object.identity=identity;object.name=name;object.stage=1;
        if(started)append(identity);else{object.next=deferred;deferred=identity;}
    }
    template<class Lookup,class Observe>void start(Lookup lookup,Observe observe){
        if(started)throw std::invalid_argument("one startup drain required");
        for(uintptr_t p=deferred;p;p=lookup(p).next)append(p);
        started=true;for(uint32_t i=0;i<count;++i)for(unsigned j=0;j<4;++j)observe(j);
    }
    static void remove(uintptr_t* data,uint32_t& size,uintptr_t id){
        for(uint32_t i=0;i<size;++i)if(data[i]==id){std::move(data+i+1,data+size,data+i);--size;return;}
        throw std::invalid_argument("registered root required");
    }
    void retire(SourceRootGameSystemCandidate& object){
        if(!started||object.stage!=1)throw std::invalid_argument("live started root required");
        object.stage=2;remove(slots,count,object.identity);remove(perFrame,perFrameCount,object.identity);
    }
    void clearStorage(){allocator.release(slots);allocator.release(perFrame);slots=perFrame=nullptr;capacity=perFrameCapacity=0;}
};
