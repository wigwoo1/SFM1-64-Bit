#pragma once
#include <cstdint>
#include "source_server_network_initialize_candidate.h"

// Logical engine record. Native-width identity fields are not an original32
// edict ABI. The owner controls record allocation, retention and retirement.
struct SourceServerEdictStateCandidate {
    uint32_t flags=0,serial=0;
    uintptr_t networkable=0,unknownOwner=0;
};
// Exact bounded attachment writes: slot0c is the network's edict binding;
// slot08 is its entity owner. The engine service must return retained valid
// storage or throw; original null-allocation failure is not a valid contract.
template<class Host>
void sourceServerNetworkAttachCandidate(SourceServerNetworkInitializationStateCandidate& network,
    SourceServerEdictStateCandidate* supplied,Host& host){
    auto* record=supplied?supplied:host.createEdict(-1);
    network.slot0c=reinterpret_cast<uintptr_t>(record);
    record->unknownOwner=network.slot08;
    record->flags=network.slot08?4u:0u;
}
