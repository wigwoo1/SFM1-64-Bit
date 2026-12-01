#pragma once
#include "source_middle_rules_candidate.h"
#include "source_event_schema_registry_candidate.h"
#include "source_event_listener_registry_candidate.h"
#include "source_game_event_dispatch_candidate.h"
#include "source_rules_time_event_candidate.h"
#include "source_pending_string_control_candidate.h"
#include <cmath>
#include <cstring>

// Logical state for the checked, pre-start round-constructor profile. These
// fields describe behavior; they do not reproduce the original x86 ABI.
struct SourceRoundStateDescriptorCandidate { uint32_t id=1; };
struct SourceRoundRulesServicesCandidate : SourceMiddleRulesServicesCandidate {
    float clock=0.0f;
    SourceEventSchemaRegistryCandidate eventSchemas;
    bool preStartNetworkProxyBound=false;
    SourcePendingStringControlCandidate debugControl;
    SourcePendingStringControlCandidate restartControl;
    unsigned notificationAttempts=0, deliveredNotifications=0, deliveredEvents=0, eventCreateAttempts=0;
    SourceRoundRulesServicesCandidate(){ debugControl.construct("0"); restartControl.construct("0"); }
    void retire(){
        if(debugControl.stage==1) restartControl.retire();
        if(debugControl.stage==1) debugControl.retire();
        SourceMiddleRulesServicesCandidate::retire();
    }
};

struct SourceRoundEmptyEventStorageCandidate {
    SourceEventListenerWrapperCandidate& wrapper(uintptr_t){ throw std::runtime_error("empty-event profile allocated no wrappers"); }
    uintptr_t newWrapper(uintptr_t,bool){ throw std::runtime_error("empty-event profile allocated no wrappers"); }
    void* allocate(size_t){ throw std::runtime_error("empty-event profile allocated no storage"); }
    void* reallocate(void*,size_t){ throw std::runtime_error("empty-event profile allocated no storage"); }
    void release(void*){ throw std::runtime_error("empty-event profile allocated no storage"); }
    void retireWrapper(uintptr_t){ throw std::runtime_error("empty-event profile allocated no wrappers"); }
};
template<class Dispatch> struct SourceRoundCountedEventDispatchCandidate {
    Dispatch& dispatch; unsigned& attempts;
    auto create(const char* name,bool force,int32_t split){ ++attempts; return dispatch.create(name,force,split); }
    template<class... Args> auto fire(Args&&... args){ return dispatch.fire(std::forward<Args>(args)...); }
};

template<class Memory>
struct SourceRoundRulesCandidate : SourceMiddleRulesCandidate<Memory> {
    using Base=SourceMiddleRulesCandidate<Memory>;
    struct Fields {
        int32_t opaque238=-1, opaque244=-1, opaque248=-1, opaque250=-1;
        std::array<float,32> range274{};
        std::array<float,32> range320{};
        std::array<uint8_t,32> flags3a0{};
        std::array<float,32> range3c4{};
        float field318=-1.0f, field450=-1.0f, field454=-1.0f;
        uint8_t flag241=0,flag242=0,flag243=0,flag254=0;
        uint32_t state304=0;
        uint8_t state315=0;
        float deadline23c=0.0f;
    } round;
    SourceRoundRulesServicesCandidate& roundServices;
    SourceRoundStateDescriptorCandidate pregame;
    SourceRulesTimeEventCandidate mapTime;
    static uint32_t floatBits(float value){ uint32_t bits=0;std::memcpy(&bits,&value,4);return bits; }

    explicit SourceRoundRulesCandidate(SourceRoundRulesServicesCandidate& s,Memory& memory)
      :Base(static_cast<SourceMiddleRulesServicesCandidate&>(s),memory),roundServices(s){}
    SourceRoundRulesCandidate(const SourceRoundRulesCandidate&)=delete;
    SourceRoundRulesCandidate& operator=(const SourceRoundRulesCandidate&)=delete;

    void enterPregame(){
        if(pregame.id!=1) throw std::runtime_error("PREGAME state descriptor required");
        const double precise=double(roundServices.clock)+0.1;
        round.deadline23c=float(precise);
    }
    void applyObservedResetFlags(){
        if(round.flag241!=0||round.flag242!=0||round.flag243!=0)
            throw std::runtime_error("constructor reset helper requires three zero flags");
        round.flag241=round.flag242=round.flag243=1;
    }

    template<class Files,class Diagnostic>
    static std::unique_ptr<SourceRoundRulesCandidate> create(SourceRoundRulesServicesCandidate& s,Memory& memory,Files& files,Diagnostic diagnostic){
        auto owner=std::make_unique<SourceRoundRulesCandidate>(s,memory);
        owner->construct(files,diagnostic);
        return owner;
    }

    template<class Files,class Diagnostic>
    void construct(Files& files,Diagnostic diagnostic){
        auto& s=roundServices;
        if(s.clock!=0.0f || !std::isfinite(s.clock) || !s.eventSchemas.descriptors.empty() ||
           s.preStartNetworkProxyBound || s.debugControl.stage!=1 || s.restartControl.stage!=1 ||
           s.debugControl.bytes!=std::vector<uint8_t>{'0',0} || s.restartControl.bytes!=std::vector<uint8_t>{'0',0})
            throw std::runtime_error("round profile requires zero clock, default controls, empty schema, null proxy");
        Base::construct(files,diagnostic);
        // The genuine pre-start network callback observes a null proxy here.
        if(!s.preStartNetworkProxyBound) ++s.notificationAttempts; // authentic pre-start check, null proxy means no delivery.
        round.opaque238=round.opaque244=round.opaque248=round.opaque250=-1;
        round.range274.fill(-1.0f); round.range320.fill(0.0f); round.flags3a0.fill(0);
        round.range3c4.fill(-1.0f); round.field318=-1.0f;
        round.flag241=round.flag242=round.flag243=0;
        round.state304=1; // Typed lookup selects the actual PREGAME identity.
        if(pregame.id!=1 || uintptr_t(&pregame)<=UINT32_MAX) throw std::runtime_error("fullwidth PREGAME descriptor required");
        enterPregame();
        if(floatBits(round.deadline23c)!=0x3dcccccd) throw std::runtime_error("PREGAME deadline rounding mismatch");

        SourceRoundEmptyEventStorageCandidate eventStorage;
        SourceEventListenerRegistryCandidate<SourceRoundEmptyEventStorageCandidate> listeners(s.eventSchemas,eventStorage);
        SourceGameEventDispatchCandidate<SourceRoundEmptyEventStorageCandidate> events(listeners);
        SourceRoundCountedEventDispatchCandidate<decltype(events)> counted{events,s.eventCreateAttempts};
        mapTime.start=0.0f;
        mapTime.update(0,s.clock,0,counted,[&]{++s.notificationAttempts;},[](uintptr_t){return uint32_t(0);},[&](uintptr_t,const SourceGameEventCandidate&){++s.deliveredEvents;});
        if(mapTime.start!=s.clock || s.eventCreateAttempts!=1 || listeners.listeners.count!=0 || !listeners.events.empty() || !s.eventSchemas.descriptors.empty() || s.deliveredEvents!=0)
            throw std::runtime_error("empty real event service changed state");
        // The observed reset helper receives three zero constructor flags and
        // returns with all three set. Repeated/live transition paths are out of scope.
        applyObservedResetFlags();
        round.flag254=1; round.field450=-1.0f; round.field454=-1.0f;
        round.state315=0;
    }

    void emitExtra(std::ostream& out) const {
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
