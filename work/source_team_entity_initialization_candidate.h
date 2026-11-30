#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include "source_base_entity_zero_construction_candidate.h"

// Logical CTFTeam construction/Init state, not a callable original ABI object.
// Entity factory, classname index, manager membership and entity destruction
// have separate owners. The three vectors remain empty in this bounded domain.
struct SourceTeamEntityEmptyVectorCandidate {
    uintptr_t data=0,cache=0;
    int32_t capacity=0,grow=0,count=0;
};
struct SourceTeamEntityInitialStateCandidate {
    SourceBaseEntityInitialStateCandidate base;
    std::array<SourceTeamEntityEmptyVectorCandidate,3> vectors{};
    std::array<char,32> name{};
    uint32_t slot3f4=0,slot3f8=0,slot3fc=0,slot400=0;
    int32_t index=0;
    uint32_t color=0,slot420=0,slot424=0,reference428=UINT32_MAX;
};
template<class Observe>
SourceTeamEntityInitialStateCandidate sourceTeamEntityZeroConstructCandidate(
    const SourceBaseEntityConstructionBindingsCandidate& bindings,
    uintptr_t teamInterface,uint32_t tick,Observe observe){
    SourceTeamEntityInitialStateCandidate state;
    state.base=sourceBaseEntityZeroConstructCandidate(bindings,tick,false,observe);
    state.base.primaryInterface=teamInterface;
    return state;
}
template<class Host>
void sourceTeamEntityNotifyCandidate(SourceTeamEntityInitialStateCandidate& state,Host& host){
    auto& network=state.base.network;
    if(network.deferredScheduled)network.flags4c|=1u;
    else if(network.slot0c)host.markChanged(network.slot0c);
}
// Valid borrowed C string, empty vectors and successful retained network storage.
// Init resets slot400, calls the class's empty second virtual, clears slot3f4
// conditionally, ALWAYS notifies the inline name, pads/truncates to 31 bytes,
// and conditionally notifies the team index. No general team/world API claim.
template<class Host,class Observe>
void sourceTeamEntityInitializeCandidate(SourceTeamEntityInitialStateCandidate& state,
    const char* name,int32_t index,Host& host,Observe observe){
    if(!name)throw std::invalid_argument("team name requires a valid string");
    for(const auto& v:state.vectors)
        if(v.data||v.cache||v.capacity||v.grow||v.count)
            throw std::invalid_argument("nonempty team vectors are unverified");
    observe(10u);state.slot400=0;observe(11u);
    if(state.slot3f4){sourceTeamEntityNotifyCandidate(state,host);state.slot3f4=0;}
    sourceTeamEntityNotifyCandidate(state,host);observe(13u);
    bool ended=false;
    for(size_t i=0;i<state.name.size();++i){
        if(!ended){state.name[i]=name[i];ended=name[i]=='\0';}
        else state.name[i]='\0';
    }
    state.name.back()='\0';
    if(state.index!=index){sourceTeamEntityNotifyCandidate(state,host);state.index=index;}
}
