#pragma once
#include "source_pending_string_control_candidate.h"
std::ostringstream configEvidence(std::ios::binary);
constexpr std::array<uint32_t,3> configAddresses{0x106356a8,0x10635700,0x1063aee0};
constexpr std::array<uint32_t,3> configNames{0x10494098,0x104940b4,0x104abac0};
constexpr std::array<uint32_t,3> configDefaults{0x104940a8,0x104940c4,0x1043f620};
constexpr std::array<uint32_t,3> configHelps{0x1043f620,0x1043f620,0x104abad0};
const std::array<std::string,3> configDefaultText{"server.cfg","listenserver.cfg",""};
std::array<SourcePendingStringControlCandidate,3> configControls;
std::vector<std::string> configRequests(unsigned i){return {"",configDefaultText[i],configDefaultText[i],"cp_test","cp_test","workshop/maps/this_is_a_long_owned_test_name_that_only_lives_in_disposable_memory","x","0","-0","12.5","-3.75","2147483647","-2147483648","1 2 3","1 2 3 4","0x10 020 3 4","256 2 3","-1 2 3","1 2","1 2 3 4 5","0 0 0 255",""};}
#ifndef _WIN64
std::array<uint32_t,3> configExits{};unsigned configExitCount=0;std::array<uint32_t,4> configCalls{};
void configRegistration(unsigned slot,CONTEXT& c){require(slot==0&&configExitCount<3,"config registration slot");configExits[configExitCount++]=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void configObserve(unsigned slot,CONTEXT& c){require(slot<4,"config operation slot");++configCalls[slot];c.EFlags|=0x10000;}
std::array<uint8_t,88> configPhysical(RelocatedPrivateServerTestFixture& s,unsigned i){
 auto& c=configControls[i];std::array<uint8_t,88> a{};if(!c.stage)return a;
 for(auto p:std::array<std::pair<size_t,uint32_t>,7>{{{0,c.stage==2?0x10528e3cu:0x10529024u},{4,i?configAddresses[i-1]:0x1063ac78},{12,configNames[i]},{16,configHelps[i]},{24,0x10529000},{28,configAddresses[i]},{32,configDefaults[i]}}})wr<uint32_t>(a.data(),p.first,uint32_t(uintptr_t(s.at(p.second))));
 wr<uint32_t>(a.data(),20,i==2?0x104u:0u);auto payload=c.stage==1?rd<uint32_t>(s.at(configAddresses[i]),36):0;wr<uint32_t>(a.data(),36,payload);wr<uint32_t>(a.data(),40,c.capacity);wr<float>(a.data(),44,c.number);wr<int32_t>(a.data(),48,c.integer);return a;
}
void applyConfigFinal(std::vector<uint8_t>& expected,RelocatedPrivateServerTestFixture& s){for(unsigned i=0;i<3;++i){auto a=configPhysical(s,i);std::memcpy(expected.data()+configAddresses[i]-0x10000000,a.data(),a.size());}wr<uint32_t>(expected.data(),0x702408,uint32_t(uintptr_t(s.at(configAddresses[2]))));}
#endif
void configSnapshot(unsigned step){emit(configEvidence,step);for(unsigned i=0;i<3;++i){auto& c=configControls[i];std::array<uint8_t,88> wire{};
#ifdef _WIN64
 if(c.stage==1)require(uintptr_t(c.bytes.data())>UINT32_MAX,"native-width owned string storage");
#endif
#ifndef _WIN64
 auto& s=*timeServer;auto want=configPhysical(s,i);auto* p=s.at(configAddresses[i]);require(std::memcmp(p,want.data(),88)==0,"all88 config control fields/parents/caches/pending/callback vectors");if(c.stage==1){auto payload=rd<uint32_t>(p,36);require(live(reinterpret_cast<void*>(uintptr_t(payload)))&&block(reinterpret_cast<void*>(uintptr_t(payload))).size==c.capacity&&std::memcmp(reinterpret_cast<void*>(uintptr_t(payload)),c.bytes.data(),c.capacity)==0,"whole live config string capacity and tails");}timeCRT->checkThread();
#endif
 if(c.stage){wr<uint32_t>(wire.data(),0,c.stage);wr<uint32_t>(wire.data(),4,i?i:0xe301u);wr<uint32_t>(wire.data(),12,0xf100u+i);wr<uint32_t>(wire.data(),16,i==2?0xf202u:0xf200u);wr<uint32_t>(wire.data(),20,i==2?0x104u:0u);wr<uint32_t>(wire.data(),24,0xe201u);wr<uint32_t>(wire.data(),28,i+1);wr<uint32_t>(wire.data(),32,0xf300u+i);wr<uint32_t>(wire.data(),36,c.stage==1?0xf400u+i:0u);wr<uint32_t>(wire.data(),40,c.capacity);wr<float>(wire.data(),44,c.number);wr<int32_t>(wire.data(),48,c.integer);}configEvidence.write(reinterpret_cast<const char*>(wire.data()),88);if(c.stage==1)configEvidence.write(reinterpret_cast<const char*>(c.bytes.data()),c.capacity);}
 guards();}
#ifndef _WIN64
void exerciseConfigControls(RelocatedPrivateServerTestFixture& s){
 const uint32_t inits[]={0x1041cd60,0x1041cd90,0x1041f060};unsigned step=0;
 require(rd<uint32_t>(s.at(0x106de1b4),0)==0&&rd<uint32_t>(s.at(0x10702408),0)==uintptr_t(s.at(0x1063ac78)),"genuine no-cvar-service pending list");
 {PrivateX86BoundaryObserverFixture registration{{uint32_t(uintptr_t(s.at(0x103ebfce))),0,0,0},configRegistration};for(unsigned i=0;i<3;++i){registration.configure(true);reinterpret_cast<void(__cdecl*)()>(s.at(inits[i]))();registration.configure(false);configControls[i].construct(configDefaultText[i]);require(configExits[i]==uintptr_t(s.at(std::array<uint32_t,3>{0x10433cb0,0x10433cc0,0x104349c0}[i]))&&rd<uint32_t>(s.at(0x10702408),0)==uintptr_t(s.at(configAddresses[i])),"real config cleanup registration/pending head");configSnapshot(step++);}}
 {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(s.at(0x10386310))),uint32_t(uintptr_t(s.at(0x103866d0))),uint32_t(uintptr_t(s.at(0x10386240))),uint32_t(uintptr_t(s.at(0x103ed7cb)))},configObserve};observer.configure(true);for(unsigned i=0;i<3;++i){unsigned row=0;for(const auto& requested:configRequests(i)){std::vector<char> supplied(requested.begin(),requested.end());supplied.push_back(0);auto before=supplied;auto* p=static_cast<uint8_t*>(s.at(configAddresses[i]));if(row++%2)reinterpret_cast<void(__thiscall*)(void*,const char*)>(s.at(0x103866d0))(p+24,supplied.data());else reinterpret_cast<void(__thiscall*)(void*,const char*)>(s.at(0x10386310))(p,supplied.data());require(supplied==before,"supplied input unchanged by setter");std::fill(supplied.begin(),supplied.end(),char('!'));configControls[i].set(requested);configSnapshot(step++);}}observer.configure(false);}
 emit(configEvidence,uint32_t(configCalls[0]));emit(configEvidence,uint32_t(configCalls[1]));emit(configEvidence,uint32_t(configCalls[2]));emit(configEvidence,uint32_t(configCalls[3]));
 for(unsigned k=3;k>0;--k){auto i=k-1;auto payload=rd<uint32_t>(s.at(configAddresses[i]),36);reinterpret_cast<void(__cdecl*)()>(configExits[i])();require(!live(reinterpret_cast<void*>(uintptr_t(payload))),"real config owned string retired");configControls[i].retire();configSnapshot(step++);}
 require(step==72&&configExitCount==3,"complete config history");s.verify();
}
#else
void exerciseConfigControls(){unsigned step=0;for(unsigned i=0;i<3;++i){require(uintptr_t(&configControls[i])>UINT32_MAX,"native-width owned config state");configControls[i].construct(configDefaultText[i]);configSnapshot(step++);}for(unsigned i=0;i<3;++i)for(const auto& text:configRequests(i)){configControls[i].set(text);configSnapshot(step++);}for(auto n:{66u,33u,66u,51u})emit(configEvidence,n);for(unsigned k=3;k>0;--k){configControls[k-1].retire();configSnapshot(step++);}require(step==72,"typed config history");}
#endif
