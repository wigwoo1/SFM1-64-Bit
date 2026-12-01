#pragma once
#include "source_inherited_rules_candidate.h"

// Owned native-width state for the authenticated middle/teamplay profile.
// These are logical data members, not an emulation of the original byte ABI.
struct SourceMiddleRulesServicesCandidate : SourceInheritedRulesServicesCandidate {
    std::array<int32_t,32> teamScores{};
    std::array<std::array<uint8_t,16>,32> teamNames{};
    uint32_t teamCount=0;
    int32_t maxClients=1;
    const void* edicts=nullptr; // Explicit pre-start/null-edict test domain.
    unsigned tokenizerCalls=0;
    unsigned playerLookupCalls=0;
};

template<class Memory>
struct SourceMiddleRulesCandidate : SourceInheritedRulesCandidate<Memory> {
    using Base=SourceInheritedRulesCandidate<Memory>;
    SourceMiddleRulesServicesCandidate& middleServices;

    // Meaningful fields observed in the bounded original constructor profile.
    uint16_t word24=0;
    uint8_t flag26=0;
    std::array<uint8_t,512> teamList{};
    uint16_t word227=0;

    explicit SourceMiddleRulesCandidate(SourceMiddleRulesServicesCandidate& s,Memory& memory)
        :Base(static_cast<SourceInheritedRulesServicesCandidate&>(s),memory),middleServices(s) {}
    SourceMiddleRulesCandidate(const SourceMiddleRulesCandidate&)=delete;
    SourceMiddleRulesCandidate& operator=(const SourceMiddleRulesCandidate&)=delete;

    static char* nextToken(char*& cursor) {
        if(!cursor) return nullptr;
        while(*cursor==';') ++cursor;
        if(*cursor=='\0') { cursor=nullptr; return nullptr; }
        char* token=cursor;
        while(*cursor && *cursor!=';') ++cursor;
        if(*cursor==';') *cursor++='\0'; else cursor=nullptr;
        return token;
    }

    bool lookupPlayer(int index) {
        auto& s=middleServices;
        ++s.playerLookupCalls;
        if(index<=0 || index>s.maxClients) return false;
        if(s.edicts==nullptr) return false;
        throw std::runtime_error("live-edict player lookup outside verified profile");
    }

    void recountEmptyPrestart() {
        auto& s=middleServices;
        if(s.maxClients!=1 || s.edicts!=nullptr)
            throw std::runtime_error("only maxClients=1 with null edicts is verified");
        if(std::any_of(teamList.begin(),teamList.end(),[](uint8_t v){return v!=0;}))
            throw std::runtime_error("nonempty team list requires a separate reference gate");

        s.teamCount=0;
        std::array<char,512> local{};
        std::memcpy(local.data(),teamList.data(),teamList.size());
        char* cursor=local.data();
        ++s.tokenizerCalls;
        const char* token=nextToken(cursor);
        if(token!=nullptr)
            throw std::runtime_error("nonempty team token requires a separate reference gate");
        if(s.teamCount<2) { s.teamCount=0; flag26=0; }
        else throw std::runtime_error("team score assignment requires a separate reference gate");
        s.teamScores.fill(0);

        for(int index=1;index<=s.maxClients;++index) {
            // This exactly applies the bounded original player-index guards.
            if(index<=0 || index>s.maxClients) continue;
            (void)lookupPlayer(index); // Null edict base yields the observed NULL result.
        }
    }

    template<class Files,class Diagnostic>
    static std::unique_ptr<SourceMiddleRulesCandidate> create(
        SourceMiddleRulesServicesCandidate& s,Memory& memory,Files& files,Diagnostic diagnostic) {
        auto owner=std::make_unique<SourceMiddleRulesCandidate>(s,memory);
        owner->construct(files,diagnostic);
        return owner;
    }

    template<class Files,class Diagnostic>
    void construct(Files& files,Diagnostic diagnostic) {
        auto& s=middleServices;
        if(s.maxClients!=1 || s.edicts!=nullptr)
            throw std::runtime_error("only maxClients=1 with null edicts is verified");
        if(std::any_of(teamList.begin(),teamList.end(),[](uint8_t v){return v!=0;}))
            throw std::runtime_error("nonempty team list requires a separate reference gate");

        // The frozen inherited constructor executes on this actual derived
        // factory object. Its published root must identify this full object.
        Base::construct(files,diagnostic);
        if(reinterpret_cast<uintptr_t>(this)!=reinterpret_cast<uintptr_t>(static_cast<Base*>(this)) ||
           s.base.currentRules!=reinterpret_cast<uintptr_t>(this) ||
           this->base.root.identity!=reinterpret_cast<uintptr_t>(this))
            throw std::runtime_error("derived owner identity is not the published rules identity");

        word24=0;flag26=0;teamList.fill(0);word227=0;
        s.teamScores.fill(0);s.teamNames={};s.teamCount=0;
        recountEmptyPrestart();
    }
};
