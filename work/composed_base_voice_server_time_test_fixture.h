#pragma once
#include "source_rules_time_event_candidate.h"
#include "rebased_server_crt_test_fixture.h"
std::ostringstream timeEvidence(std::ios::binary);
size_t serverTimeLive=0;uint32_t timeNotifications=0,timeCallbacks=0,timeHelpers=0;
std::array<uint8_t,0x400+64> rulesTimeArena;
std::array<uint8_t,0x100> timeClock;
constexpr std::array<int32_t,8> requestedMinutes{0,1,30,-1,INT32_MAX,INT32_MIN,35791395,16777217};
constexpr std::array<float,4> timeClocks{-0.0f,120.25f,16777216.0f,2147483648.0f};
#ifndef _WIN64
std::unique_ptr<RelocatedPrivateServerTestFixture> timeServer;
std::unique_ptr<RebasedServerCRTTestFixture> timeCRT;
std::array<uint8_t,532> serverThreadBefore{};std::vector<uint8_t> timeServerMap;std::array<uint32_t,3> timeServerMetadata{};
uint32_t timeCleanup=0;uintptr_t callbackStorage=0;
void observeControl(unsigned slot,CONTEXT& c){
 if(slot==0){++timeCallbacks;require(c.Eip==uintptr_t(timeServer->at(0x101793e0)),"actual time-limit clamp callback");}
 else if(slot==1)++timeHelpers;else if(slot==2)++timeNotifications;
 else{require(slot==3,"control cleanup observation");timeCleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
 c.EFlags|=0x10000;
}
std::array<uint8_t,88> timeControlExpected(bool retired,int32_t value,float number,uint32_t capacity,uintptr_t payload){
 auto& s=*timeServer;std::array<uint8_t,88> a{};
 for(const auto& p:std::array<std::pair<size_t,uint32_t>,7>{{{0,retired?0x10528e3cu:0x10529024u},{12,0x104ab870},{16,0x104ab880},{24,0x10529000},{28,0x1063ac78},{32,0x1043f6b0},{4,0}}})if(p.first!=4)wr<uint32_t>(a.data(),p.first,uint32_t(uintptr_t(s.at(p.second))));
 wr<uint32_t>(a.data(),20,0x2100);wr<uint32_t>(a.data(),36,retired?0:uint32_t(payload));wr<uint32_t>(a.data(),40,capacity);wr<float>(a.data(),44,number);wr<int32_t>(a.data(),48,value);
 if(!retired){wr<uint32_t>(a.data(),68,uint32_t(callbackStorage));wr<uint32_t>(a.data(),72,8);wr<uint32_t>(a.data(),80,1);wr<uint32_t>(a.data(),84,uint32_t(callbackStorage));}return a;
}
void writeTimeControl(std::ostream& out,const SourceMapTimeLimitCandidate& expected){
 auto& s=*timeServer;auto* object=s.at(0x1063ac78);auto payload=rd<uint32_t>(object,36);auto want=timeControlExpected(expected.retired,expected.value,expected.number,expected.capacity,payload);
 require(std::memcmp(object,want.data(),want.size())==0,"whole88real control/caches/parents/vector");
 if(!expected.retired){require(live(reinterpret_cast<void*>(uintptr_t(payload)))&&block(reinterpret_cast<void*>(uintptr_t(payload))).size==expected.capacity&&std::memcmp(reinterpret_cast<void*>(uintptr_t(payload)),expected.bytes.data(),expected.capacity)==0,"whole real control string capacity/tails");require(live(reinterpret_cast<void*>(callbackStorage))&&block(reinterpret_cast<void*>(callbackStorage)).size==32,"one real callback vector storage");for(unsigned i=0;i<8;++i)require(rd<uint32_t>(reinterpret_cast<void*>(callbackStorage),4*i)==(i?0xa5a5a5a5u:uint32_t(uintptr_t(s.at(0x101793e0)))),"all callback vector cells/tails");}
 auto wire=want;wr<uint32_t>(wire.data(),0,expected.retired?2:1);for(const auto& p:std::array<std::pair<size_t,uint32_t>,5>{{{12,0xe101},{16,0xe102},{24,0xe201},{28,0xe301},{32,0xe401}}})wr<uint32_t>(wire.data(),p.first,p.second);wr<uint32_t>(wire.data(),36,expected.retired?0:0xe501);wr<uint32_t>(wire.data(),68,expected.retired?0:0xe601);wr<uint32_t>(wire.data(),84,expected.retired?0:0xe601);out.write(reinterpret_cast<const char*>(wire.data()),wire.size());if(!expected.retired)out.write(reinterpret_cast<const char*>(expected.bytes.data()),expected.bytes.size());
}
#include "config_string_controls_execution_test_fixture.h"
#include "server_voice_file_execution_test_fixture.h"
#include "composed_base_voice_execution_test_fixture.h"
SourceMapTimeLimitCandidate predictedControl;
void beginServerTime(std::ostream& out,const char* path){
 timeServer=std::make_unique<RelocatedPrivateServerTestFixture>(path);timeServerMap.assign(timeServer->base,timeServer->base+timeServer->size);timeServerMetadata={uint32_t(uintptr_t(timeServer->base)),uint32_t(timeServer->size),timeServer->relocations};timeCRT=std::make_unique<RebasedServerCRTTestFixture>(*timeServer);std::memcpy(serverThreadBefore.data(),timeCRT->thread,532);
 auto& s=*timeServer;PrivateX86BoundaryObserverFixture observer{{0,0,0,uint32_t(uintptr_t(s.at(0x103ebfce)))},observeControl};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(s.at(0x1041ef00))();observer.configure(false);
 require(timeCleanup==uintptr_t(s.at(0x10434950))&&rd<uint32_t>(s.at(0x10702408),0)==uintptr_t(s.at(0x1063ac78))&&rd<uint32_t>(s.at(0x1070240c),0)==0,"real pending control,registered flag remains untouched");callbackStorage=rd<uint32_t>(s.at(0x1063ac78),68);timeCRT->checkThread();writeTimeControl(out,predictedControl);serverTimeLive=3;
 timeClock.fill(0xe7);wr<float>(timeClock.data(),12,120.25f);rulesTimeArena.fill(0xe3);wr<float>(rulesTimeArena.data()+32,0x31c,-1);wr<uint32_t>(s.at(0x10635ca0),0,uint32_t(uintptr_t(timeClock.data())));wr<uint32_t>(s.at(0x10635cd4),0,0x106443c8);
 observer.entries={uint32_t(uintptr_t(s.at(0x101793e0))),uint32_t(uintptr_t(s.at(0x102446c0))),uint32_t(uintptr_t(s.at(0x10150b30))),0};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(s.at(0x102446c0))(rulesTimeArena.data()+32);observer.configure(false);
 require(timeHelpers==1&&timeNotifications==1&&rd<float>(rulesTimeArena.data()+32,0x31c)==120.25f,"complete no-subscriber time-event refusal updates real clock");emit(out,uint32_t(1));emit(out,uint32_t(0x42f08000));emit(out,uint32_t(0));s.verify();
}
void finishServerTime(std::ostream& out){
 auto& s=*timeServer;{PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(s.at(0x101793e0))),uint32_t(uintptr_t(s.at(0x102446c0))),uint32_t(uintptr_t(s.at(0x10150b30))),0},observeControl};
 emit(out,uint32_t(32));unsigned row=0;for(auto requested:requestedMinutes)for(float now:timeClocks){
  predictedControl.set(requested);deliveries.clear();wr<float>(timeClock.data(),12,now);rulesTimeArena.fill(0xe3);const float start=row%2?now:-1.0f;wr<float>(rulesTimeArena.data()+32,0x31c,start);auto expectedRules=rulesTimeArena;wr<float>(expectedRules.data()+32,0x31c,now);
  observer.configure(true);reinterpret_cast<void(__thiscall*)(void*,int32_t)>(s.at(0x103865a0))(s.at(0x1063ac78),requested);reinterpret_cast<void(__thiscall*)(void*)>(s.at(0x102446c0))(rulesTimeArena.data()+32);observer.configure(false);
  require(rulesTimeArena==expectedRules,"whole guarded time object/clock field");timeCRT->checkThread();writeTimeControl(out,predictedControl);emit(out,row++);emit(out,timeCallbacks);emit(out,timeNotifications);emit(out,uint32_t(deliveries.size()));for(const auto& d:deliveries){emit(out,d.id);text(out,d.name);emit(out,d.seconds);emit(out,d.split);}guards();s.verify();
 }
 require(timeCallbacks==predictedControl.callbacks&&timeHelpers==33&&timeNotifications==17,"actual callback/helper/notification history");}
 auto retiredPayload=rd<uint32_t>(s.at(0x1063ac78),36);reinterpret_cast<void(__cdecl*)()>(s.at(0x10434950))();require(!live(reinterpret_cast<void*>(uintptr_t(retiredPayload)))&&!live(reinterpret_cast<void*>(callbackStorage)),"real control string and callback allocations retired");predictedControl.retire();writeTimeControl(out,predictedControl);exerciseConfigControls(s);exerciseVoiceFiles(s);exerciseVoiceCommands(s);auto expected=timeCRT->stop();auto control=timeControlExpected(true,predictedControl.value,predictedControl.number,predictedControl.capacity,0);std::memcpy(expected.data()+0x63ac78,control.data(),control.size());wr<uint32_t>(expected.data(),0x702408,uint32_t(uintptr_t(s.at(0x1063ac78))));wr<uint32_t>(expected.data(),0x635ca0,uint32_t(uintptr_t(timeClock.data())));wr<uint32_t>(expected.data(),0x635cd4,0x106443c8);
 applyConfigFinal(expected,s);applyVoiceFileFinal(expected,s);applyVoiceCommandFinal(expected);applyBaseVoiceFinal(expected,s);if(std::memcmp(s.base,expected.data(),s.size)!=0){size_t count=0;for(size_t i=0;i<s.size;++i)if(s.base[i]!=expected[i])++count;std::cerr<<"BASE_VOICE_FINAL_DIFF bytes="<<count<<" first=";unsigned shown=0;for(size_t i=0;i<s.size&&shown<80;++i)if(s.base[i]!=expected[i]){std::cerr<<std::hex<<i<<":"<<unsigned(expected[i])<<"/"<<unsigned(s.base[i])<<" ";++shown;}std::cerr<<std::dec<<"\n";throw std::runtime_error("whole final server CRT/control/config/base-voice data image");}timeCRT.reset();timeServer.reset();serverTimeLive=0;
}
#else
#include "config_string_controls_execution_test_fixture.h"
#include "server_voice_file_execution_test_fixture.h"
#include "composed_base_voice_execution_test_fixture.h"
SourceMapTimeLimitCandidate timeControl;
void writeTimeControl(std::ostream& out,const SourceMapTimeLimitCandidate& c){std::array<uint8_t,88> wire{};wr<uint32_t>(wire.data(),0,c.retired?2:1);for(const auto& p:std::array<std::pair<size_t,uint32_t>,6>{{{12,0xe101},{16,0xe102},{20,0x2100},{24,0xe201},{28,0xe301},{32,0xe401}}})wr<uint32_t>(wire.data(),p.first,p.second);wr<uint32_t>(wire.data(),36,c.retired?0:0xe501);wr<uint32_t>(wire.data(),40,c.capacity);wr<float>(wire.data(),44,c.number);wr<int32_t>(wire.data(),48,c.value);if(!c.retired){wr<uint32_t>(wire.data(),68,0xe601);wr<uint32_t>(wire.data(),72,8);wr<uint32_t>(wire.data(),80,1);wr<uint32_t>(wire.data(),84,0xe601);}out.write(reinterpret_cast<const char*>(wire.data()),wire.size());if(!c.retired)out.write(reinterpret_cast<const char*>(c.bytes.data()),c.bytes.size());}
auto timeDebug=[](uintptr_t p){return reinterpret_cast<Listener*>(p)->debugId();};
auto timeReceive=[](uintptr_t p,SourceGameEventCandidate& e){reinterpret_cast<Listener*>(p)->receive(&e);};
void beginServerTime(std::ostream& out,Registry& memberships){writeTimeControl(out,timeControl);SourceGameEventDispatchCandidate<Storage> events(memberships);SourceRulesTimeEventCandidate rules;rules.start=-1;deliveries.clear();rules.update(0,120.25f,32767,events,[]{++timeNotifications;},timeDebug,timeReceive);require(deliveries.empty(),"typed no-subscriber refusal");emit(out,timeNotifications);emit(out,uint32_t(0x42f08000));emit(out,uint32_t(0));}
void finishServerTime(std::ostream& out,Registry& memberships){require(uintptr_t(&timeControl)>UINT32_MAX,"native-width owned control state");SourceGameEventDispatchCandidate<Storage> events(memberships);emit(out,uint32_t(32));unsigned row=0;for(auto requested:requestedMinutes)for(float now:timeClocks){timeControl.set(requested);deliveries.clear();SourceRulesTimeEventCandidate rules;rules.start=row%2?now:-1.0f;rules.update(timeControl.value,now,32767,events,[]{++timeNotifications;},timeDebug,timeReceive);writeTimeControl(out,timeControl);emit(out,row++);emit(out,timeControl.callbacks);emit(out,timeNotifications);emit(out,uint32_t(deliveries.size()));for(const auto& d:deliveries){emit(out,d.id);text(out,d.name);emit(out,d.seconds);emit(out,d.split);}}timeControl.retire();writeTimeControl(out,timeControl);exerciseConfigControls();exerciseVoiceFiles();exerciseVoiceCommands();}
#endif
