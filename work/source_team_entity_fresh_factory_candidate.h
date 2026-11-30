#pragma once
#include "source_team_entity_initialization_candidate.h"
#include "source_team_spawn_fresh_factory_candidate.h"

struct SourceTeamEntityFreshFactoryStateCandidate:SourceTeamEntityInitialStateCandidate {
    const char* classname=nullptr; // Borrowed from separate owning classname pool.
};
// Actual CTFTeam factory + shared CBaseEntity PostConstructor fresh domain.
// Reuses established zero construction, pool, network, reserved registration
// and absent-notification primitives. No classname grouping or team-manager
// insertion/scheduling here; those occur later in CreateEntityByName/manager.
template<class Host,class Pool,class Observe>
SourceTeamEntityFreshFactoryStateCandidate sourceTeamEntityFreshFactoryCandidate(
    Host& host,Pool& pool,SourceEntityListInitialStateCandidate& owner,
    SourceFreshEntityNotificationCandidate& notifications,
    const SourceBaseEntityConstructionBindingsCandidate& binding,
    uintptr_t teamInterface,uintptr_t networkIdentity,uint32_t tick,
    const char* classname,SourceServerEdictStateCandidate*& pending,Observe observe){
    if(reinterpret_cast<uintptr_t>(sourceEntityZeroStorageCandidate(host,0x42c))!=binding.entity)
        throw std::invalid_argument("team storage identity mismatch");
    SourceTeamEntityFreshFactoryStateCandidate value;
    static_cast<SourceTeamEntityInitialStateCandidate&>(value)=sourceTeamEntityZeroConstructCandidate(binding,teamInterface,tick,[](unsigned,unsigned){});
    observe(0u,value);
    if(classname)value.classname=pool.intern(classname);
    observe(1u,value);
    sourceServerNetworkAttachCandidate(value.base.network,pending,host);pending=nullptr;
    auto* record=reinterpret_cast<SourceServerEdictStateCandidate*>(value.base.network.slot0c);
    if(!record)throw std::invalid_argument("successful retained team record required");
    uint32_t handle=UINT32_MAX;
    sourceEntityReservedRegisterCandidate(owner,true,value.base,record,binding.entity,host.edictIndex(record),-1,handle,[](unsigned){});
    record->networkable=networkIdentity;
    observe(2u,value);
    if(value.base.entityFlags!=0xc40000u)throw std::invalid_argument("fresh team notification flags required");
    notifications.removeAbsent(handle&0xffffu);observe(3u,value);
    return value;
}
