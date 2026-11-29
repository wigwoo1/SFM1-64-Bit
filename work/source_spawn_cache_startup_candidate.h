#pragma once
#include <array>
#include <cstdint>

// Installed server CRT initializer establishes four invalid recent-spawn
// handles. Storage and later entity/cache lifetime remain with the caller.
inline void sourceSpawnCacheStartupCandidate(std::array<uint32_t,4>& handles) {
    handles.fill(UINT32_MAX);
}
