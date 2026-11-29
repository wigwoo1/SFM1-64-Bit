#pragma once
#include <cstddef>
#include <cstring>

// Success-path entity storage allocation. The owner supplies writable storage
// of at least bytes bytes, or throws on failure. Ownership/release and failure
// policy belong to that owner. size_t is intentional: no x86 size truncation.
template<class Host>
auto sourceEntityZeroStorageCandidate(Host& host,size_t bytes)->decltype(host.allocate(bytes)){
    auto* allocatedStorage=host.allocate(bytes);
    if(bytes)std::memset(allocatedStorage,0,bytes);
    return allocatedStorage;
}
