#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include "source_server_network_initialize_candidate.h"

// Logical fresh-zero CBaseEntity construction result. This is NOT a native
// C++ engine ABI object or ownership provider. Slot-labelled reference words
// remain opaque32bit values; they must not be treated as pointer addresses.
// Pointer/interface bindings retain native width and are supplied by the owner.
enum class SourceBaseEntityInitialReferenceCandidate {
    DamageFilter,Slot134,Slot138,Slot13c,Slot148,Parent,MoveParent,MoveChild,MovePeer,
    Owner,Effect,Ground,Blocker,Slot2bc,Slot2d4,Slot2ec,Slot304,Slot31c,Slot354,Slot368,Slot370,Slot38c,Count
};
struct SourceBaseEntityConstructionBindingsCandidate {
    uintptr_t entity=0,primaryInterface=0,networkPrimary=0,networkSecondary=0,
        deferredList=0,secondaryReceiver=0,collisionInterface=0;
};
struct SourceBaseEntityInitialStateCandidate {
    uintptr_t primaryInterface=0,collisionInterface=0,collisionOwner=0;
    SourceServerNetworkInitializationStateCandidate network;
    std::array<uint32_t,std::size_t(SourceBaseEntityInitialReferenceCandidate::Count)> references{};
    uint16_t collisionSlot28=0;
    uint32_t currentTick=0,simulationTick=0,entityFlags=0,renderColor=0;
    int32_t initialTeam=0,activeTeam=0;
    std::array<float,12> coordinateFrame{};
    float friction=0,elasticity=0;
    uint32_t slot328=0,slot32c=0;
    std::array<uint32_t,3> quantizedSlots{};
};
// Bounded to fresh zero storage, no edict, empty script-variable collection and
// declared zero shared origin. Real list/string/slot lifetime and later entity
// lifecycle are separate. Observer reports actual logical construction stages.
template<class Observe>
SourceBaseEntityInitialStateCandidate sourceBaseEntityZeroConstructCandidate(
    const SourceBaseEntityConstructionBindingsCandidate& binding,uint32_t tick,bool constructorFlag,Observe observe){
    SourceBaseEntityInitialStateCandidate state;
    state.primaryInterface=binding.primaryInterface;
    observe(1u,0u);
    sourceServerNetworkInitializeCandidate(state.network,binding.networkPrimary,binding.networkSecondary,binding.deferredList,binding.secondaryReceiver);
    state.references.fill(UINT32_MAX);
    observe(2u,0u);
    state.collisionSlot28=0xffff;
    state.collisionOwner=0;observe(3u,0u);
    state.collisionInterface=binding.collisionInterface;
    state.slot328=32;state.slot32c=5;
    // Actual constructor invokes quantization with zero inputs and divisor32:
    // trunc(0)/32 + 16384/32. Nonzero quantization remains a separate policy.
    state.quantizedSlots.fill(512);
    state.collisionOwner=binding.entity;observe(3u,1u);
    state.network.slot08=binding.entity;
    state.elasticity=1.0f;
    state.entityFlags=0xc40000u;
    state.renderColor=UINT32_MAX;
    state.currentTick=tick;state.simulationTick=UINT32_MAX;
    state.coordinateFrame[0]=state.coordinateFrame[5]=state.coordinateFrame[10]=1.0f;
    state.friction=1.0f;
    if(constructorFlag)state.entityFlags|=0x200u;
    return state;
}
