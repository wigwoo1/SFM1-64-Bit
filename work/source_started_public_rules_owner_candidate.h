#pragma once
#include "source_final_rules_candidate.h"
// Newly verified construction/retirement profile, not the old pre-start owner.
// Systems/Memory/cache must outlive these services and every registered owner.
template<class Systems>struct SourceStartedFinalRulesServicesCandidate {
 SourceBaseRulesContextCandidate base;Systems& systems;
 SourceRootGameSystemCandidate configRoot;typename Systems::Node configNode;
 SourceSkillConfigExecutionCandidate skill;
 std::array<SourceSkillConfigExecutionCandidate::Setting,4> controls;
 std::array<uint8_t,16> buffer{};uint32_t serviceHeader=0,module=0;bool retired=false;
 std::array<int32_t,32> teamScores{};std::array<std::array<uint8_t,16>,32> teamNames{};
 uint32_t teamCount=0;int32_t maxClients=1;const void* edicts=nullptr;
 unsigned tokenizerCalls=0,playerLookupCalls=0;
 float clock=0;SourceEventSchemaRegistryCandidate eventSchemas;bool preStartNetworkProxyBound=false;
 SourcePendingStringControlCandidate debugControl,restartControl;
 unsigned notificationAttempts=0,deliveredNotifications=0,deliveredEvents=0,eventCreateAttempts=0;
 SourceServerEdictStateCandidate* records=nullptr;size_t recordCount=0;uint32_t tick=120;
 std::string mapName="owned_map";std::array<SourcePendingStringControlCandidate,3> finalControls;
 // Actual installed config Init102468E0=true,PreEntity1002AC90=RET leaves.
 // This does not implement the rest of CGlobalState's save/restore interface.
 static bool initializeConfig(void* context){auto& s=*static_cast<SourceStartedFinalRulesServicesCandidate*>(context);if(s.configRoot.stage!=1)throw std::runtime_error("live config root required");return true;}
 static void preEntityConfig(void* context){auto& s=*static_cast<SourceStartedFinalRulesServicesCandidate*>(context);if(s.configRoot.stage!=1)throw std::runtime_error("live config root required");}
 explicit SourceStartedFinalRulesServicesCandidate(Systems& membership):systems(membership),configNode(configRoot){
  if(systems.started()||systems.count()||systems.count(true)||systems.ordinaryDeferred()||systems.frameDeferredIdentity())throw std::invalid_argument("fresh actual systems required before config construction");
  base.service.header=uintptr_t(&serviceHeader);SourceInheritedRulesServicesCandidate::resetBounds(base);
  module=skill.execution.core.registry.allocateModule();const char* settingNames[]={"skill","servercfgfile","lservercfgfile","nextlevel"};const char* defaults[]={"1","server.cfg","listenserver.cfg",""};
  for(unsigned i=0;i<4;++i){auto& v=controls[i];v.name=settingNames[i];v.owner=module;v.flags=i==0?0x1000080u:i==3?0x104u:0u;v.control.construct(defaults[i]);skill.execution.core.registry.add(v);}skill.setting=&controls[0];
  debugControl.construct("0");restartControl.construct("0");finalControls[0].construct("0");finalControls[1].construct("RED");finalControls[2].construct("BLU");
  static const char name[]="CGlobalState";systems.construct(configNode,uintptr_t(&configRoot),uintptr_t(name),false,this,&initializeConfig,&preEntityConfig);
 }
 SourceStartedFinalRulesServicesCandidate(const SourceStartedFinalRulesServicesCandidate&)=delete;
 SourceStartedFinalRulesServicesCandidate&operator=(const SourceStartedFinalRulesServicesCandidate&)=delete;
 void retire(){
  if(retired||base.currentRules||!systems.started()||systems.count()!=1||systems.count(true)||systems.entry(0)!=configRoot.identity||configRoot.stage!=1)throw std::runtime_error("retire actual rules before config/services");
  for(size_t i=3;i>0;--i)finalControls[i-1].retire();restartControl.retire();debugControl.retire();
  skill.execution.core.registry.unregisterModule(module);for(size_t i=controls.size();i>0;--i)controls[i-1].control.retire();skill.setting=nullptr;skill.entries.clear();systems.retire(configNode);retired=true;
 }
};

// Full final constructor body preserves the frozen leaf sequence; only the
// explicit started root/service policy and its lifetime differ.
template<class Memory,class Memberships,class Teams,class Systems>
struct SourceStartedFinalRulesCandidate {
    using Round=SourceRoundRulesCandidate<Memory>;
    SourceBaseGameRulesCandidate base;typename Systems::Node rootNode;
    SourceVoiceCommandsCandidate<Memory> voices;bool live=false;
    typename Round::Fields round;SourceRoundStateDescriptorCandidate pregame;SourceRulesTimeEventCandidate mapTime;
    uint16_t word24=0,word227=0;uint8_t flag26=0;std::array<uint8_t,512> teamList{};
    static uint32_t floatBits(float value){return Round::floatBits(value);}
    // Late-added roots are registered without automatically invoking Init.
    // Refuse the unverified final Init instead of faking generic bool success.
    static bool initializeOutsideProfile(void*){throw std::logic_error("final Init requires its own original reference gate");}
    static void knownPreEntity(void* context){auto& s=*static_cast<SourceStartedFinalRulesCandidate*>(context);if(!s.live||s.base.root.stage!=1)throw std::runtime_error("live final callback owner required");}

    struct Listener {uint32_t debugId=42;bool registered=false;} listener;
    std::array<int32_t,5> finalIndices{{-1,-1,-1,-1,-1}};
    std::array<std::vector<uintptr_t>,2> finalVectors;
    SourceStartedFinalRulesServicesCandidate<Systems>& finalServices;
    Memberships& memberships;
    Teams& teams;
    bool finalReady=false;
    inline static constexpr const char* eventNames[5]={"teamplay_point_captured","teamplay_capture_blocked","teamplay_round_win","teamplay_flag_event","player_escort_score"};
    SourceStartedFinalRulesCandidate(SourceStartedFinalRulesServicesCandidate<Systems>& s,Memory& m,Memberships& eventMemberships,Teams& manager)
      :rootNode(base.root),voices(m),finalServices(s),memberships(eventMemberships),teams(manager){}
    SourceStartedFinalRulesCandidate(const SourceStartedFinalRulesCandidate&)=delete;
    SourceStartedFinalRulesCandidate& operator=(const SourceStartedFinalRulesCandidate&)=delete;

    void requireProfile()const {
        const auto& s=finalServices;
        if(this->live||this->base.root.stage||s.retired||s.base.currentRules||!s.systems.started()||s.systems.ordinaryDeferred()||s.systems.frameDeferredIdentity()||s.systems.count()!=1||s.systems.count(true)||s.configRoot.stage!=1||s.systems.entry(0)!=s.configRoot.identity||s.clock!=0.0f||!std::isfinite(s.clock)||s.tick!=120||s.mapName!="owned_map"||s.maxClients!=1||!s.records||s.recordCount<=1||s.edicts!=s.records||(s.records[1].flags&2u)==0||s.preStartNetworkProxyBound)
            throw std::runtime_error("final factory requires actual started systems with one live config root and verified fresh zero-clock/free-edict1 data");
        if(s.debugControl.stage!=1||s.restartControl.stage!=1||s.debugControl.bytes!=std::vector<uint8_t>{'0',0}||s.restartControl.bytes!=std::vector<uint8_t>{'0',0})throw std::runtime_error("default round controls required");
        for(unsigned i=0;i<3;++i){const std::string want=i==0?"0":i==1?"RED":"BLU";const auto& c=s.finalControls[i];if(c.stage!=1||std::string(c.bytes.begin(),c.bytes.end())!=want+char(0))throw std::runtime_error("default final controls required");}
        if(&memberships.schemas!=&s.eventSchemas||s.eventSchemas.descriptors.size()!=5||memberships.listeners.count||memberships.listeners.data||memberships.listeners.capacity||teams.count||teams.capacity)
            throw std::runtime_error("fresh typed schema/listener/team services required");
        for(const auto& slots:memberships.events)if(slots.data||slots.capacity||slots.count)throw std::runtime_error("fresh event membership storage required");
        for(unsigned i=0;i<5;++i)if(s.eventSchemas.descriptors[i].name!=eventNames[i])throw std::runtime_error("exact authored five-event schema domain required");
        if(std::any_of(this->teamList.begin(),this->teamList.end(),[](uint8_t v){return v!=0;}))throw std::runtime_error("empty team-name list required");
    }
    void enterPregame(){
        if(pregame.id!=1) throw std::runtime_error("PREGAME state descriptor required");
        const double precise=double(finalServices.clock)+0.1;
        round.deadline23c=float(precise);
    }
    void applyObservedResetFlags(){
        if(round.flag241!=0||round.flag242!=0||round.flag243!=0)
            throw std::runtime_error("constructor reset helper requires three zero flags");
        round.flag241=round.flag242=round.flag243=1;
    }

    static char* nextToken(char*& cursor) {
        if(!cursor) return nullptr;
        while(*cursor==';') ++cursor;
        if(*cursor=='\0') { cursor=nullptr; return nullptr; }
        char* token=cursor;
        while(*cursor && *cursor!=';') ++cursor;
        if(*cursor==';') *cursor++='\0'; else cursor=nullptr;
        return token;
    }

    bool lookupBackedFreePlayer(int index){
        auto& s=finalServices;++s.playerLookupCalls;
        if(index<=0||index>s.maxClients)return false;
        if(!s.records||size_t(index)>=s.recordCount)throw std::runtime_error("backed edict extent required");
        if(s.records[index].flags&2u)return false;
        throw std::runtime_error("live player interface outside verified final factory profile");
    }
    template<class Files,class Host,class Diagnostic>
    static std::unique_ptr<SourceStartedFinalRulesCandidate> create(SourceStartedFinalRulesServicesCandidate<Systems>& s,Memory& m,Memberships& eventMemberships,Teams& manager,Files& files,Host& host,Diagnostic diagnostic){
        auto owner=std::make_unique<SourceStartedFinalRulesCandidate>(s,m,eventMemberships,manager);owner->construct(files,host,diagnostic);return owner;
    }
    template<class Files,class Host,class Diagnostic>
    void construct(Files& files,Host& host,Diagnostic diagnostic){
        requireProfile();auto& s=finalServices;
        // Actual borrowed started membership; unchanged typed config/voice leaves.
        // No old pre-start service or guard is invoked or temporarily bypassed.
        static const char name[]="CGameRules";
        s.systems.construct(rootNode,uintptr_t(this),uintptr_t(name),true,this,&initializeOutsideProfile,&knownPreEntity);s.base.currentRules=uintptr_t(this);
        s.base.service.buffer=uintptr_t(s.buffer.data());s.base.service.limit=1;SourceInheritedRulesServicesCandidate::resetBounds(s.base);this->base.live=this->live=true;
        s.skill.invoke(true,s.mapName);
        auto& cfg=s.controls[2];if(!cfg.registered||cfg.control.stage!=1||(cfg.flags&0x1000))throw std::runtime_error("registered listen config policy required");
        const std::string filename(reinterpret_cast<const char*>(cfg.control.bytes.data()));
        if(!filename.empty()){diagnostic("Executing listen server config file");s.skill.execution.enqueue("exec "+filename+"\n");}
        s.controls[3].control.set("");
        if(!this->voices.load(files,[](SourceVoiceCommandDiagnosticCandidate,const std::string&){throw std::runtime_error("voice input outside verified final profile");}))throw std::runtime_error("final voice file required");
        if(uintptr_t(this)!=uintptr_t(&this->base)||this->base.root.identity!=uintptr_t(this)||s.base.currentRules!=uintptr_t(this))throw std::runtime_error("actual fullwidth final owner must be published");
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
        voices.clear();safetyRetireRoot();finalReady=false;
    }
    void safetyRetireRoot(){finalServices.systems.retire(rootNode);finalServices.base.currentRules=0;base.live=live=false;}
    ~SourceStartedFinalRulesCandidate(){if(this->live)destroy();}
    void emitExtra(std::ostream& out)const {
        std::ostringstream roundStream(std::ios::binary);emitRoundExtra(roundStream);auto wire=roundStream.str();
        auto word=[&](size_t at,uint32_t v){std::memcpy(wire.data()+at-36,&v,4);};
        word(0x45c,2);word(0x460,listener.debugId);wire[0x464-36]=char(listener.registered);
        constexpr size_t offsets[]{0x5b8,0x5bc,0x5c4,0x5c8,0x5cc};for(unsigned i=0;i<5;++i)word(offsets[i],uint32_t(finalIndices[i]));
        out.write(wire.data(),wire.size());
    }
    void emitRoundExtra(std::ostream& out) const {
        // Canonical wire reserved bytes are emitted as zero. This is never a
        // read of native object padding. Known logical fields are serialized
        // explicitly at their authenticated positions in the reference stream.
        std::array<uint8_t,0x90c-36> wire{};
        auto word=[&](size_t originalOffset,uint32_t value){ std::memcpy(wire.data()+originalOffset-36,&value,4); };
        auto byte=[&](size_t originalOffset,uint8_t value){ wire[originalOffset-36]=value; };
        word(0x238,uint32_t(round.opaque238)); word(0x244,uint32_t(round.opaque244));
        word(0x248,uint32_t(round.opaque248)); word(0x250,uint32_t(round.opaque250));
        word(0x22c,1); // Canonical identity token; native descriptor remains fullwidth.
        word(0x23c,floatBits(round.deadline23c)); word(0x304,round.state304);
        for(size_t i=0;i<round.range274.size();++i) word(0x274+4*i,floatBits(round.range274[i]));
        for(size_t i=0;i<round.range320.size();++i) word(0x320+4*i,floatBits(round.range320[i]));
        for(size_t i=0;i<round.flags3a0.size();++i) byte(0x3a0+i,round.flags3a0[i]);
        for(size_t i=0;i<round.range3c4.size();++i) word(0x3c4+4*i,floatBits(round.range3c4[i]));
        word(0x318,floatBits(round.field318));
        word(0x450,floatBits(round.field450)); word(0x454,floatBits(round.field454));
        byte(0x241,round.flag241);byte(0x242,round.flag242);byte(0x243,round.flag243);byte(0x254,round.flag254);
        out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
    }
};
