#pragma once
#include "source_event_listener_registry_candidate.h"
#include <memory>

// Logical event ownership for the checked non-network listener domain. Caller
// must retire outstanding events before resetting schemas/listeners. Not the
// original binary ABI, wire serialization, network broadcast or replay logging.
struct SourceGameEventCandidate {
    size_t descriptor=0;
    SourceMaterialPatchNodeCandidate payload;
    void setInt(const char* key,int32_t value){
        auto* field=sourceMaterialPatchFindCandidate(payload,key?key:"",true);
        if(field){field->kind=2;field->bits=uint32_t(value);}
    }
};
template<class Storage>class SourceGameEventDispatchCandidate {
    SourceEventListenerRegistryCandidate<Storage>& memberships;
public:
    explicit SourceGameEventDispatchCandidate(SourceEventListenerRegistryCandidate<Storage>& owner):memberships(owner){}
    std::unique_ptr<SourceGameEventCandidate> create(const char* name,bool force,int32_t splitScreenPlayer){
        if(!name||!*name)return {};
        const auto lower=sourceMaterialPatchLowerCandidate(name);
        size_t index=0;
        for(;index<memberships.schemas.descriptors.size();++index)
            if(sourceMaterialPatchLowerCandidate(memberships.schemas.descriptors[index].name)==lower)break;
        if(index==memberships.schemas.descriptors.size())return {};
        memberships.sync();
        if(!force&&!memberships.events[index].count)return {};
        auto event=std::make_unique<SourceGameEventCandidate>();
        event->descriptor=index;event->payload.key=name;
        event->setInt("splitscreenplayer",splitScreenPlayer);
        return event;
    }
    template<class DebugId,class Receive>bool fire(std::unique_ptr<SourceGameEventCandidate> event,bool dontBroadcast,bool clientOnly,DebugId debugId,Receive receive){
        (void)dontBroadcast; // Only mode0/1 registrations exist through add(bool).
        if(!event)return false;
        if(event->descriptor>=memberships.events.size()||event->descriptor>=memberships.schemas.descriptors.size()||
           sourceMaterialPatchLowerCandidate(event->payload.key)!=sourceMaterialPatchLowerCandidate(memberships.schemas.descriptors[event->descriptor].name))
            throw std::invalid_argument("live schema binding required");
        auto& slots=memberships.events[event->descriptor];
        for(uint32_t i=0;i<slots.count;++i){
            const auto& wrapper=memberships.storage.wrapper(slots.data[i]);
            if(wrapper.mode>1)throw std::invalid_argument("network/legacy listener mode unverified");
            if((wrapper.mode==0&&clientOnly)||(wrapper.mode==1&&!clientOnly))continue;
            if(wrapper.listener&&debugId(wrapper.listener)==42)receive(wrapper.listener,*event);
        }
        return true; // The unique owner consumes the event after callbacks.
    }
};
