#pragma once
#include "source_entity_reserved_registration_candidate.h"
#include "source_entity_zero_storage_candidate.h"
#include "source_classname_pool_candidate.h"

// Authenticated fresh notification collection, not the original C++ ABI.
// No live scheduled entries/storage may be discarded through initialization.
struct SourceFreshEntityNotificationCandidate {
    uintptr_t interfaceIdentity=0;
    std::array<uint16_t,8192> positions{};
    void initialize(uintptr_t identity){interfaceIdentity=identity;positions.fill(0xffff);}
    void removeAbsent(uint32_t index)const{
        if(index>=positions.size()||positions[index]!=0xffff)
            throw std::invalid_argument("fresh empty notification entry required");
    }
};
struct SourceTeamSpawnFreshStateCandidate {
    SourceBaseEntityInitialStateCandidate base;
    const char* classname=nullptr; // Borrowed from the owning stable pool.
    bool disabled=false;
    std::array<uint32_t,3> derivedReferences{};
};

// Complete normal fresh CTFTeamSpawn creation policy. Valid storage/record
// services only. Host owns entity/record memory, pool lifetime and record indices.
// Notification behavior is bounded to natural fresh C40000 flags/empty list;
// dynamic movement/think changes and record retirement are separate work.
template<class Host,class Pool,class Observe>
SourceTeamSpawnFreshStateCandidate sourceTeamSpawnFreshFactoryCandidate(
    Host& host,Pool& pool,SourceEntityListInitialStateCandidate& owner,
    SourceFreshEntityNotificationCandidate& notifications,
    const SourceBaseEntityConstructionBindingsCandidate& binding,
    uintptr_t derivedInterface,uintptr_t networkIdentity,uint32_t tick,
    const char* classname,SourceServerEdictStateCandidate*& pending,Observe observe){
    if(reinterpret_cast<uintptr_t>(sourceEntityZeroStorageCandidate(host,0x3c8))!=binding.entity)
        throw std::invalid_argument("entity storage identity mismatch");
    SourceTeamSpawnFreshStateCandidate state;
    state.base=sourceBaseEntityZeroConstructCandidate(binding,tick,false,[](unsigned,unsigned){});
    state.base.primaryInterface=derivedInterface;state.derivedReferences.fill(UINT32_MAX);
    observe(0u,state);
    if(classname)state.classname=pool.intern(classname);
    observe(1u,state);
    sourceServerNetworkAttachCandidate(state.base.network,pending,host);pending=nullptr;
    auto* record=reinterpret_cast<SourceServerEdictStateCandidate*>(state.base.network.slot0c);
    if(!record)throw std::invalid_argument("successful retained engine record required");
    uint32_t output=UINT32_MAX;
    sourceEntityReservedRegisterCandidate(owner,true,state.base,record,binding.entity,
        host.edictIndex(record),-1,output,[](unsigned){});
    record->networkable=networkIdentity;
    // Actual virtual6C is a no-op. These observers match entries of real
    //100CD1A0(false) and100CD200, whose full original bodies execute in the probe.
    observe(2u,state);
    if(state.base.entityFlags!=0xc40000u)throw std::invalid_argument("fresh notification flags required");
    notifications.removeAbsent(output&0xffffu);
    observe(3u,state);
    // Real virtual158 returns false; zero move type and bit23 already set leave
    // the fresh state unchanged. This is not a general movement/think updater.
    return state;
}
