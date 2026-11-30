#pragma once
#include "source_game_system_growth_candidate.h"

// Shared host-owned data; borrowed identities retain native pointer width.
// Opaque reset words are data, not a copied original object/vtable ABI.
struct SourceBaseRulesContextCandidate {
    uintptr_t currentRules=0;
    struct BufferService { uintptr_t header=0;uint32_t reserved=0;uintptr_t buffer=0;int32_t limit=0; } service;
    std::array<uint32_t,21> bounds{};
};
struct SourceBaseGameRulesCandidate {
    SourceRootGameSystemCandidate root{};
    bool live=false;
    template<class Membership,class Observe>
    void construct(Membership& systems,SourceBaseRulesContextCandidate& context,
                   uintptr_t identity,uintptr_t name,uintptr_t buffer,int32_t clients,
                   const std::array<uint32_t,3>& origin,Observe observe) {
        if(live||root.stage||!systems.started||!identity||!name||!buffer)
            throw std::invalid_argument("fresh base rules in started systems required");
        systems.construct(root,identity,name);
        context.currentRules=identity;
        observe(0u); // getter entry: publication precedes both leaf services
        observe(1u); // buffer initialization entry
        context.service.buffer=buffer;context.service.limit=std::min(clients,33);
        observe(2u); // bounds reset entry
        for(unsigned i=0;i<9;++i)context.bounds[i]=origin[i%3];
        for(unsigned i:{9u,10u,11u,18u,20u})context.bounds[i]=UINT32_MAX;
        for(unsigned i:{12u,13u,15u,16u,19u})context.bounds[i]=0;
        context.bounds[14]=0x7f7fffffu;
        // bounds[17] is untouched, as in the complete original reset.
        live=true;
    }
    template<class Membership>
    void destroy(Membership& systems,SourceBaseRulesContextCandidate& context) {
        if(!live)throw std::invalid_argument("live base rules required");
        context.currentRules=0;
        systems.retire(root);live=false;
    }
};
