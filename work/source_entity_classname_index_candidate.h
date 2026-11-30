#pragma once
#include <cstdint>
#include <map>
#include <stdexcept>
#include <vector>
#include "source_base_entity_zero_construction_candidate.h"

// Borrowed stable pool identity and entity bindings. Exact pointer equality,
// not text equality, defines a group. No original pointer hash/table is copied.
// Native-width links and logical group IDs replace process-local x86 bucket IDs;
// neither ID representation is a project-file format or a callable engine ABI.
struct SourceEntityClassnameIndexBindingCandidate {
    SourceBaseEntityInitialStateCandidate* base=nullptr;
    const char* classname=nullptr;
    uintptr_t identity=0;
    SourceEntityClassnameIndexBindingCandidate* previous=nullptr;
    SourceEntityClassnameIndexBindingCandidate* next=nullptr;
};
class SourceEntityClassnameIndexCandidate {
public:
    struct Group {const char* name;SourceEntityClassnameIndexBindingCandidate* head;};
private:
    std::map<const char*,uint32_t> positions;
    std::vector<Group> values;
    static constexpr size_t handleSlot=size_t(SourceBaseEntityInitialReferenceCandidate::Slot370);
public:
    // Fresh, nonempty interned names, successful allocations, no entity-list
    // listeners. Owner must remove all entities BEFORE clearing index or pool.
    void add(SourceEntityClassnameIndexBindingCandidate& entity){
        if(!entity.base||!entity.identity||entity.base->network.slot08!=entity.identity||
           !entity.classname||!*entity.classname||entity.previous||entity.next||
           entity.base->references[handleSlot]!=UINT32_MAX)
            throw std::invalid_argument("fresh interned classname binding required");
        auto found=positions.find(entity.classname);uint32_t id;
        if(found==positions.end()){
            if(values.size()>=UINT32_MAX)throw std::length_error("classname groups exhausted");
            id=uint32_t(values.size());values.push_back({entity.classname,nullptr});positions.emplace(entity.classname,id);
        }else id=found->second;
        auto& group=values[id];entity.base->references[handleSlot]=id;
        if(group.head){group.head->previous=&entity;entity.next=group.head;}
        group.head=&entity;
    }
    void remove(SourceEntityClassnameIndexBindingCandidate* entity){
        if(!entity)return;
        if(!entity->base)throw std::invalid_argument("live entity binding required");
        auto& id=entity->base->references[handleSlot];if(id==UINT32_MAX)return;
        if(id>=values.size()||values[id].name!=entity->classname)
            throw std::invalid_argument("classname group identity mismatch");
        auto& group=values[id];if(group.head==entity)group.head=entity->next;
        if(entity->next)entity->next->previous=entity->previous;
        if(entity->previous)entity->previous->next=entity->next;
        entity->previous=entity->next=nullptr;id=UINT32_MAX;
        // Empty group/key remains present until index clear, matching removal.
    }
    const std::vector<Group>& groups()const{return values;}
    void clear(){
        for(const auto& group:values)if(group.head)
            throw std::invalid_argument("remove entities before clearing classname index");
        positions.clear();values.clear();
    }
};
