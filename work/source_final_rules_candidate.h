#pragma once
#include "source_round_rules_candidate.h"
#include "source_server_network_attach_candidate.h"
#include <sstream>
#include <type_traits>

// Newly verified combined input domain. Frozen null-edict/map-empty components
// retain their preconditions; this owner reuses their typed leaf state/services.
struct SourceFinalRulesServicesCandidate : SourceRoundRulesServicesCandidate {
    SourceServerEdictStateCandidate* records=nullptr;
    size_t recordCount=0;
    uint32_t tick=120;
    std::string mapName="owned_map";
    std::array<SourcePendingStringControlCandidate,3> finalControls;
    SourceFinalRulesServicesCandidate(){finalControls[0].construct("0");finalControls[1].construct("RED");finalControls[2].construct("BLU");}
    void retire(){if(retired||base.currentRules)throw std::runtime_error("retire final owner before services");for(size_t i=3;i>0;--i)finalControls[i-1].retire();SourceRoundRulesServicesCandidate::retire();}
};

template<class Memory,class Memberships,class Teams>
struct SourceFinalRulesCandidate : SourceRoundRulesCandidate<Memory> {
    using Round=SourceRoundRulesCandidate<Memory>;
    using Inherited=SourceInheritedRulesCandidate<Memory>;
    struct Listener {uint32_t debugId=42;bool registered=false;} listener;
    std::array<int32_t,5> finalIndices{{-1,-1,-1,-1,-1}};
    std::array<std::vector<uintptr_t>,2> finalVectors;
    SourceFinalRulesServicesCandidate& finalServices;
    Memberships& memberships;
    Teams& teams;
    bool finalReady=false;
    inline static constexpr const char* eventNames[5]={"teamplay_point_captured","teamplay_capture_blocked","teamplay_round_win","teamplay_flag_event","player_escort_score"};
    SourceFinalRulesCandidate(SourceFinalRulesServicesCandidate& s,Memory& m,Memberships& eventMemberships,Teams& manager)
      :Round(s,m),finalServices(s),memberships(eventMemberships),teams(manager){}
    SourceFinalRulesCandidate(const SourceFinalRulesCandidate&)=delete;
    SourceFinalRulesCandidate& operator=(const SourceFinalRulesCandidate&)=delete;

    void requireProfile()const {
        const auto& s=finalServices;
        if(this->live||this->base.root.stage||s.retired||s.base.currentRules||s.systems.started||s.clock!=0.0f||!std::isfinite(s.clock)||s.tick!=120||s.mapName!="owned_map"||s.maxClients!=1||!s.records||s.recordCount<=1||s.edicts!=s.records||(s.records[1].flags&2u)==0||s.preStartNetworkProxyBound)
            throw std::runtime_error("final factory requires the verified fresh zero-clock/free-edict1 pre-start profile");
        if(s.debugControl.stage!=1||s.restartControl.stage!=1||s.debugControl.bytes!=std::vector<uint8_t>{'0',0}||s.restartControl.bytes!=std::vector<uint8_t>{'0',0})throw std::runtime_error("default round controls required");
        for(unsigned i=0;i<3;++i){const std::string want=i==0?"0":i==1?"RED":"BLU";const auto& c=s.finalControls[i];if(c.stage!=1||std::string(c.bytes.begin(),c.bytes.end())!=want+char(0))throw std::runtime_error("default final controls required");}
        if(&memberships.schemas!=&s.eventSchemas||s.eventSchemas.descriptors.size()!=5||memberships.listeners.count||memberships.listeners.data||memberships.listeners.capacity||teams.count||teams.capacity)
            throw std::runtime_error("fresh typed schema/listener/team services required");
        for(const auto& slots:memberships.events)if(slots.data||slots.capacity||slots.count)throw std::runtime_error("fresh event membership storage required");
        for(unsigned i=0;i<5;++i)if(s.eventSchemas.descriptors[i].name!=eventNames[i])throw std::runtime_error("exact authored five-event schema domain required");
        if(std::any_of(this->teamList.begin(),this->teamList.end(),[](uint8_t v){return v!=0;}))throw std::runtime_error("empty team-name list required");
    }
    bool lookupBackedFreePlayer(int index){
        auto& s=finalServices;++s.playerLookupCalls;
        if(index<=0||index>s.maxClients)return false;
        if(!s.records||size_t(index)>=s.recordCount)throw std::runtime_error("backed edict extent required");
        if(s.records[index].flags&2u)return false;
        throw std::runtime_error("live player interface outside verified final factory profile");
    }
    template<class Files,class Host,class Diagnostic>
    static std::unique_ptr<SourceFinalRulesCandidate> create(SourceFinalRulesServicesCandidate& s,Memory& m,Memberships& eventMemberships,Teams& manager,Files& files,Host& host,Diagnostic diagnostic){
        auto owner=std::make_unique<SourceFinalRulesCandidate>(s,m,eventMemberships,manager);owner->construct(files,host,diagnostic);return owner;
    }
    template<class Files,class Host,class Diagnostic>
    void construct(Files& files,Host& host,Diagnostic diagnostic){
        requireProfile();auto& s=finalServices;
        // Same accepted pre-start root/config/voice leaves, now with the actual
        // nonempty map argument. Do not pass false/null inputs to frozen gates.
        static const char name[]="CGameRules";
        s.systems.construct(this->base.root,uintptr_t(this),uintptr_t(name));s.base.currentRules=uintptr_t(this);
        s.base.service.buffer=uintptr_t(s.buffer.data());s.base.service.limit=1;SourceInheritedRulesServicesCandidate::resetBounds(s.base);this->base.live=this->live=true;
        s.skill.invoke(true,s.mapName);
        auto& cfg=s.controls[2];if(!cfg.registered||cfg.control.stage!=1||(cfg.flags&0x1000))throw std::runtime_error("registered listen config policy required");
        const std::string filename(reinterpret_cast<const char*>(cfg.control.bytes.data()));
        if(!filename.empty()){diagnostic("Executing listen server config file");s.skill.execution.enqueue("exec "+filename+"\n");}
        s.controls[3].control.set("");
        if(!this->voices.load(files,[](SourceVoiceCommandDiagnosticCandidate,const std::string&){throw std::runtime_error("voice input outside verified final profile");}))throw std::runtime_error("final voice file required");
        if(uintptr_t(this)!=uintptr_t(static_cast<Inherited*>(this))||this->base.root.identity!=uintptr_t(this)||s.base.currentRules!=uintptr_t(this))throw std::runtime_error("actual fullwidth final owner must be published");
        this->word24=0;this->flag26=0;this->teamList.fill(0);this->word227=0;s.teamScores.fill(0);s.teamNames={};s.teamCount=0;
        std::array<char,512> local{};std::memcpy(local.data(),this->teamList.data(),local.size());char* cursor=local.data();++s.tokenizerCalls;
        if(this->nextToken(cursor)!=nullptr)throw std::runtime_error("empty tokenizer input required");
        (void)lookupBackedFreePlayer(1);
        auto& r=this->round;r.opaque238=r.opaque244=r.opaque248=r.opaque250=-1;r.range274.fill(-1);r.range320.fill(0);r.flags3a0.fill(0);r.range3c4.fill(-1);r.field318=-1;r.state304=1;
        this->enterPregame();if(Round::floatBits(r.deadline23c)!=0x3dcccccd)throw std::runtime_error("double-add PREGAME deadline required");
        using EventStorage=std::remove_reference_t<decltype(memberships.storage)>;
        SourceGameEventDispatchCandidate<EventStorage> dispatch(memberships);SourceRoundCountedEventDispatchCandidate<decltype(dispatch)> counted{dispatch,s.eventCreateAttempts};
        auto noDebug=[](uintptr_t)->uint32_t{throw std::runtime_error("event dispatch outside final constructor profile");};
        auto noReceive=[](uintptr_t,const SourceGameEventCandidate&){throw std::runtime_error("event delivery outside final constructor profile");};
        this->mapTime.start=0;this->mapTime.update(0,s.clock,0,counted,[&]{++s.notificationAttempts;},noDebug,noReceive);
        this->applyObservedResetFlags();r.flag254=1;r.field450=r.field454=-1;r.state315=0;
        if(!teams.loadDefaults(host,[&](int32_t result){host.observeTeamResult(result);}))throw std::runtime_error("verified four-team creation profile required");
        this->mapTime.update(0,s.clock,0,counted,[&]{++s.notificationAttempts;},noDebug,noReceive);
        r.deadline23c=0;
        if(uintptr_t(&listener)<=UINT32_MAX||uintptr_t(&this->pregame)<=UINT32_MAX)throw std::runtime_error("native fullwidth listener and descriptor required");
        listener.registered=true;for(const auto* event:eventNames)(void)memberships.add(uintptr_t(&listener),event,true);
        s.skill.execution.enqueue("exec "+s.mapName+".cfg\n");
        s.finalControls[0].set("1");s.finalControls[1].set("RED");s.finalControls[2].set("BLU");finalReady=true;
    }
    void destroy(){
        if(!this->live)throw std::runtime_error("live final owner required");
        teams.clear();for(auto& v:finalVectors)v.clear();if(listener.registered){memberships.remove(uintptr_t(&listener));listener.registered=false;}
        Inherited::destroy();finalReady=false;
    }
    ~SourceFinalRulesCandidate(){if(this->live)destroy();}
    void emitExtra(std::ostream& out)const {
        std::ostringstream roundStream(std::ios::binary);Round::emitExtra(roundStream);auto wire=roundStream.str();
        auto word=[&](size_t at,uint32_t v){std::memcpy(wire.data()+at-36,&v,4);};
        word(0x45c,2);word(0x460,listener.debugId);wire[0x464-36]=char(listener.registered);
        constexpr size_t offsets[]{0x5b8,0x5bc,0x5c4,0x5c8,0x5cc};for(unsigned i=0;i<5;++i)word(offsets[i],uint32_t(finalIndices[i]));
        out.write(wire.data(),wire.size());
    }
};
