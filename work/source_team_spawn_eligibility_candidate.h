#pragma once
#include <array>

// Game-rule policy only. Host owns entity types, current transforms, standing
// bounds and strict/relaxed occupancy. Valid nonnull player and spawn required.
template<class Host>
bool sourceTeamSpawnEligibilityCandidate(Host& host, bool relaxed) {
    if(host.playerTeam()!=host.spawnTeam()) return false;
    if(!host.spawnPredicate()) return false;
    if(host.typedDisabled()) return false;
    const auto minimum=host.bounds().minimum;
    const auto maximum=host.bounds().maximum;
    if(!relaxed) {
        const auto a=host.origin();
        std::array<float,3> low{minimum[0]+a[0],a[1]+minimum[1],a[2]+minimum[2]};
        const auto b=host.origin();
        std::array<float,3> high{maximum[0]+b[0],b[1]+maximum[1],b[2]+maximum[2]};
        return host.strictOccupancy(low,high);
    }
    (void)host.origin();
    const auto center=host.origin();
    const auto trace=host.relaxedOccupancy(center,minimum,maximum,0x201400bu,8);
    return trace.fraction==1.f && trace.allSolid!=1 && trace.startSolid!=1;
}
