#pragma once
#include <algorithm>
#include <cstdint>

// Shared rules skill service. The original setter clamps first and notifies
// only on a change; the constructed base's change callback has no effects.
struct SourceRulesSkillCandidate {
    int32_t value=0;
    int32_t get() const {return value;}
    template<class Changed>void set(int32_t requested,Changed changed) {
        const auto next=std::max(1,std::min(requested,3));
        const auto previous=value;value=next;
        if(next!=previous)changed(next);
    }
};
