#pragma once
#include <cstdint>

// Logical state of the bounded CServerNetworkProperty constructor. Identity
// tokens represent host-owned interfaces/bindings, never callable x86 vtables.
// Opaque fields retain recovered slot names until their consumers are proven.
// This is not a C++ ABI layout, entity constructor or entity-list owner.
struct SourceServerNetworkInitializationStateCandidate {
    uintptr_t primaryInterface=0,secondaryInterface=0,slot08=0,slot0c=0;
    uint16_t slot12=0;
    uint32_t slot30=0,referenceHandle=0;
    uintptr_t deferredList=0,deferredReceiver=0;
    uint8_t deferredScheduled=0,flags4c=0;
};
inline void sourceServerNetworkInitializeCandidate(SourceServerNetworkInitializationStateCandidate& state,
    uintptr_t primary,uintptr_t secondary,uintptr_t deferredList,uintptr_t secondaryReceiver){
    state.primaryInterface=primary;state.secondaryInterface=secondary;
    state.referenceHandle=UINT32_MAX;
    state.deferredScheduled=0;
    state.flags4c&=uint8_t(0xfe);
    state.slot0c=state.slot08=state.slot30=0;state.slot12=0;
    state.deferredList=deferredList;state.deferredReceiver=secondaryReceiver;
}
