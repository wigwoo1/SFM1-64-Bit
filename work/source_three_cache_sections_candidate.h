#pragma once
#include <array>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <utility>

// Equivalent of the installed MDLCache three-section frame forwarding ONLY.
// BORROWS actual native cache/sections; does not implement model-specific client
// creation or loading. Installed C4/C8 targets are authenticated RET bodies.
template<class Cache>class SourceThreeCacheSectionsCandidate {
 Cache& cache;std::array<typename Cache::Section*,3> sections;
 void validate()const{
  for(unsigned i=0;i<3;++i){if(!sections[i])throw std::invalid_argument("three backed sections required");cache.actualUsage(sections[i]);for(unsigned j=0;j<i;++j)if(sections[j]==sections[i])throw std::invalid_argument("three distinct section owners required");}
 }
public:
 SourceThreeCacheSectionsCandidate(Cache& owner,std::array<typename Cache::Section*,3> receivers):cache(owner),sections(receivers){validate();}
 void begin(){
  validate();for(auto* section:sections){auto* frame=section->frame(cache.selectedThreadSlot());if(frame?frame->depth==UINT32_MAX:!section->freeCount())throw std::invalid_argument("all three frame entries must be admissible");}
  for(auto* section:sections)cache.begin(*section);
 }
 void end(){validate();for(auto* section:sections)if(!section->frame(cache.selectedThreadSlot()))throw std::invalid_argument("all three active frames required");for(auto* section:sections)cache.end(*section);}
 template<class Action>decltype(auto) withFrames(Action&& action){
  begin();struct Leave {SourceThreeCacheSectionsCandidate& scope;~Leave()noexcept{try{scope.end();}catch(...){std::terminate();}}} leave{*this};return std::forward<Action>(action)();
 }
};
