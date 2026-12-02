#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
// Independent typed composition of the successful map-memory/cache lifecycle.
// Controls/command-line and OS observations are supplied by their actual owners.
// Default detection profile: successful NT>=5 queries, physical memory >4GiB.
// Other OS/failure/low-memory/retry policies need further original comparisons.
struct SourceMapHeapInputsCandidate {
 uint32_t heapKib=0;bool minimum=false;uint32_t minimumMiB=48,maximumMiB=256;
 bool versionSucceeded=false,memorySucceeded=false;uint32_t platform=0,major=0;
 uint64_t physicalBytes=0;
};
inline uint32_t sourceMapHeapBudgetCandidate(const SourceMapHeapInputsCandidate& input){
 if(input.heapKib)return input.heapKib<<10;
 if(input.minimum)return input.minimumMiB<<20;
 if(!input.versionSucceeded||input.platform<2||input.major<5||!input.memorySucceeded||input.physicalBytes<=UINT32_MAX)
  throw std::invalid_argument("unverified OS memory detection profile");
 const auto low=input.minimumMiB<<20,high=std::max(low,input.maximumMiB<<20);
 return std::min(std::max(UINT32_MAX>>2,low),high);
}
template<class Stack,class Cache>class SourceMapCacheSetupCandidate {
 Stack& memory;Cache& cache;
public:
 SourceMapCacheSetupCandidate(Stack& stack,Cache& resources):memory(stack),cache(resources){}
 void setup(uint32_t total){memory.initialize();const auto used=memory.observation()[0];const uint32_t difference=total-used;
  // The installed setup compares its 32-bit result as signed. Keep that scalar
  // rule while keeping native actual addresses entirely out of the arithmetic.
  cache.setCapacity((difference&0x80000000u)||difference<0x100000u?0x100000u:difference);
 }
 void reset(){memory.reset(true);cache.setCapacity(0);}
};
