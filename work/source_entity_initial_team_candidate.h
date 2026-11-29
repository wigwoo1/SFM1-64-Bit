#pragma once
#include <cstdint>

// Initial-team part of base Spawn only. Targetname/model initialization and
// the remaining entity lifecycle are separate caller responsibilities.
template<class Host>
void sourceEntityInitialTeamCandidate(Host& host) {
    const int32_t initial=host.initialTeam();
    if(initial!=0)host.changeTeam(initial);
}
