#pragma once

// Stable entity-list traversal only. Host supplies original-style next lookup,
// rule eligibility and a current origin; entity lifetime remains with the host.
template<class Host, class Entity>
bool sourceTeamSpawnTraversalCandidate(Host& host, Entity& selected) {
    selected=host.next(selected);
    if(!selected) selected=host.next(Entity{});
    const auto first=selected;
    bool relaxed=false;
    for(;;) {
        if(selected && host.eligible(selected,relaxed)) {
            const auto origin=host.origin(selected);
            if(origin[0]!=0.f || origin[1]!=0.f || origin[2]!=0.f) return true;
            selected=host.next(selected);
        } else {
            selected=host.next(selected);
            if(selected!=first) continue;
            if(!relaxed) {
                relaxed=true;
                selected=host.next(selected);
            }
        }
        if(selected==first) return false;
    }
}
