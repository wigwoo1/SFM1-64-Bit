#pragma once
#include <array>
#include <cstdint>
#include <cstring>

// Occupancy request preparation only; collision/filter/entity services belong
// to the host. Preserve native single-precision operation order and sign bits.
template<class Host,class Entity>
bool sourceSpawnOccupancyCandidate(Host& host,Entity player,
 const std::array<float,3>& low,const std::array<float,3>& high) {
    std::array<float,3> center{},extent{},negative{};
    for(unsigned i=0;i<3;++i){
        extent[i]=(high[i]-low[i])*0.5f;
        center[i]=low[i]+extent[i];
        uint32_t raw;std::memcpy(&raw,&extent[i],4);raw^=0x80000000u;
        std::memcpy(&negative[i],&raw,4);
    }
    const auto mask=player?host.mask(player):0x200400bu;
    const auto trace=host.trace(center,center,negative,extent,mask,player,0);
    return trace.fraction==1.f && trace.allSolid!=1 && trace.startSolid!=1;
}
