#pragma once
#include <cstdint>

// CBaseEntity team mutation policy. The host owns its team/notification state;
// this does not allocate an entity or initialize its lifetime.
template<class Host>
void sourceEntityChangeTeamCandidate(Host& host,int32_t team) {
    if(host.team()==team)return;
    if(host.localNetworkFlag())host.markLocalNetworkDirty();
    else if(host.hasEdict()){
        host.markEdictChanged(0x101u);
        host.resetChangeAccessor();
    }
    host.setTeam(team);
}
