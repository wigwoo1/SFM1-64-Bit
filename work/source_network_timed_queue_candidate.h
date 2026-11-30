#pragma once
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include "source_server_network_initialize_candidate.h"
#include "owner_symbol_pointer_growth_candidate.h"

// Separate logical event values supplement the existing network state. The
// historical deferredScheduled byte is NOT authoritative queue membership:
// original removal/zero interval leave it set. No callback dispatch is provided.
struct SourceNetworkTimedEventCandidate {
    SourceServerNetworkInitializationStateCandidate* network=nullptr;
    float dueTime=0,interval=0;
};
template<class Entry,class Storage>struct SourceTimedStorageAdapterCandidate {
    Storage& storage;
    Entry* allocate(size_t n){return static_cast<Entry*>(storage.allocate(n));}
    Entry* reallocate(Entry* p,size_t n){return static_cast<Entry*>(storage.reallocate(p,n));}
};
template<class Storage>class SourceNetworkTimedQueueCandidate {
    Storage& storage;
public:
    SourceNetworkTimedEventCandidate** data=nullptr;
    int32_t capacity=0;uint32_t count=0;
    explicit SourceNetworkTimedQueueCandidate(Storage& owner):storage(owner){}
    SourceNetworkTimedQueueCandidate(const SourceNetworkTimedQueueCandidate&)=delete;
    SourceNetworkTimedQueueCandidate& operator=(const SourceNetworkTimedQueueCandidate&)=delete;
    ~SourceNetworkTimedQueueCandidate(){storage.release(data);}
    template<class Observe>bool greater(SourceNetworkTimedEventCandidate* a,SourceNetworkTimedEventCandidate* b,Observe observe){observe(a,b);return a->dueTime>b->dueTime;}
    template<class Observe>void remove(SourceNetworkTimedEventCandidate& event,Observe observe){
        if(!event.network||!event.network->deferredScheduled)return;
        uint32_t position=0;for(;position<count;++position)if(data[position]==&event)break;
        if(position==count)return;
        if(position!=count-1)data[position]=data[count-1];--count;
        // Exact observed downward-only repair; do not substitute a general heap
        // erase/upward repair or clear the event byte as a supposed correction.
        const uint32_t internal=count/2;
        while(position<internal){
            uint32_t best=position,child=position*2+1;
            if(child<count&&greater(data[best],data[child],observe))best=child;
            ++child;if(child<count&&greater(data[best],data[child],observe))best=child;
            if(best==position)break;
            auto* swap=data[position];data[position]=data[best];data[best]=swap;position=best;
        }
    }
    template<class Observe>void append(SourceNetworkTimedEventCandidate& event,Observe observe){
        if(count==uint32_t(capacity)){
            SourceTimedStorageAdapterCandidate<SourceNetworkTimedEventCandidate*,Storage> adapter{storage};
            growRecoveredStorageCandidate(data,capacity,0,1,8,adapter);
        }
        uint32_t position=count++;data[position]=&event;
        while(position){const uint32_t parent=(position-1)/2;
            if(greater(data[position],data[parent],observe))break;
            auto* swap=data[parent];data[parent]=data[position];data[position]=swap;position=parent;
        }
    }
    template<class Observe>void setInterval(SourceNetworkTimedEventCandidate& event,float interval,float now,Observe observe){
        if(!event.network)throw std::invalid_argument("network event binding required");
        if(!event.network->deferredList)return;
        if(event.network->deferredList!=uintptr_t(this))throw std::invalid_argument("event queue owner mismatch");
        if(!std::isfinite(interval)||!std::isfinite(now)||!std::isfinite(float(now+interval)))throw std::invalid_argument("finite timer inputs required");
        if(interval==0){remove(event,observe);return;}
        event.interval=interval;event.dueTime=float(now+interval);
        remove(event,observe);append(event,observe);event.network->deferredScheduled=1;
    }
    void clear(){if(count)throw std::invalid_argument("detach events before queue retirement");storage.release(data);data=nullptr;capacity=0;}
};
