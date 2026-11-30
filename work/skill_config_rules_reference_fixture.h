#pragma once
// Test-only genuine pre-system-start rules construction. No original code arrays.
#include "relocated_private_server_test_fixture.h"
#include "rebased_server_crt_test_fixture.h"
struct SkillConfigRulesReferenceFixture {
 RelocatedPrivateServerTestFixture server;RebasedServerCRTTestFixture crt;
 std::vector<uintptr_t> cleanups;std::array<uint8_t,128> clock{},clockBefore{};
 std::array<uint8_t,0x90c> rulesBefore{};std::array<uint8_t,88> skillBefore{};bool skillRegistered=false;
 std::array<uint8_t,0x90c+64> arena{};void* rules=nullptr;void* console=nullptr;
 inline static SkillConfigRulesReferenceFixture* current=nullptr;
 static void capture(unsigned slot,CONTEXT& c){auto& f=*current;require(slot==0&&f.cleanups.size()<2,"two real server cleanup registrations");auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(p==uintptr_t(f.server.at(f.cleanups.empty()?0x104341d0:0x10433fc0)),"global table/skill cleanup identities");f.cleanups.push_back(p);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
 SkillConfigRulesReferenceFixture(const char* path,Providers& providers):server(path),crt(server){
  require(!current,"exclusive skill rules fixture");current=this;
  crt.bind(0x1043c234,uint32_t(uintptr_t(GetProcAddress(providers.tier,"Warning"))));
  require(rd<uint8_t>(server.at(0x10638a34),0)==0,"real pre-system-start domain");
  {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(server.at(0x103ebfce))),0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(server.at(0x1041da60))();reinterpret_cast<void(__cdecl*)()>(server.at(0x1041d5d0))();observer.configure(false);}
  clock.fill(0xaf);std::fill(clock.begin()+32,clock.begin()+96,uint8_t(0));wr<uint32_t>(clock.data()+32,0x14,1);wr<uint32_t>(clock.data()+32,0x3c,uint32_t(uintptr_t(server.at(0x1043f620))));clockBefore=clock;
  crt.bind(0x10635ca0,uint32_t(uintptr_t(clock.data()+32)));crt.bind(0x10635ca8,0x10402a1c);
  arena.fill(0xaf);std::fill(arena.begin()+32,arena.begin()+32+0x90c,uint8_t(0xa5));rules=arena.data()+32;
  require(reinterpret_cast<void*(__thiscall*)(void*)>(server.at(0x10150b60))(rules)==rules,"genuine complete base rules constructor");
  require(rd<uint32_t>(rules,0)==uintptr_t(server.at(0x1049683c))&&rd<uint32_t>(server.at(0x10636664),0)==uintptr_t(rules),"real rules vtable/publication");
  std::memcpy(rulesBefore.data(),rules,rulesBefore.size());
 }
 void registerSkill(void* c){console=c;crt.bind(0x106de1b4,uint32_t(uintptr_t(c)));auto* vt=*reinterpret_cast<uintptr_t**>(c);
  reinterpret_cast<void(__thiscall*)(void*,void*)>(vt[9])(c,server.at(0x106367a0));
  require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(vt[15])(c,"skill")==server.at(0x106367a0)&&rd<int>(server.at(0x106367a0),0x30)==1,"genuine registered skill variable default1");
  std::memcpy(skillBefore.data(),server.at(0x106367a0),skillBefore.size());skillRegistered=true;
 }
 void check(){require(clock==clockBefore,"borrowed clock/map pointer unchanged");require(std::memcmp(rules,rulesBefore.data(),rulesBefore.size())==0,"all rules bytes preserved");if(skillRegistered)require(std::memcmp(server.at(0x106367a0),skillBefore.data(),skillBefore.size())==0,"all registered skill control bytes preserved");for(size_t i=0;i<arena.size();++i)if(i<32||i>=32+0x90c)require(arena[i]==0xaf,"rules redzones");crt.checkThread();server.verify();}
 void checkProcessed(){require(lookup()==0&&rd<uint32_t>(server.at(0x1063846c),0)==1,"one genuine processed record");auto* rows=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(server.at(0x10638460),0)));auto resolve=reinterpret_cast<const char*(__thiscall*)(void*,uint16_t)>(server.at(0x1038a600));require(std::string(resolve(server.at(0x10638424),rd<uint16_t>(rows,0)))=="skill.cfg"&&std::string(resolve(server.at(0x10638424),rd<uint16_t>(rows,2))).empty()&&rd<int>(rows,4)==1,"actual processed key/map/state semantics");}
 int lookup(){return reinterpret_cast<int(__cdecl*)(const char*)>(server.at(0x1015c500))("skill.cfg");}
 void invoke(bool force){reinterpret_cast<void(__thiscall*)(void*,bool)>(server.at(0x10150790))(rules,force);check();}
 void stop(){auto* vt=*reinterpret_cast<uintptr_t**>(console);reinterpret_cast<void(__thiscall*)(void*,void*)>(vt[10])(console,server.at(0x106367a0));require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(vt[15])(console,"skill"),"real public skill unregistration");
  skillRegistered=false;reinterpret_cast<void(__thiscall*)(void*)>(server.at(0x101508f0))(rules);require(rd<uint32_t>(server.at(0x10636664),0)==0,"real base rules retirement");wr<uint32_t>(rulesBefore.data(),0,uint32_t(uintptr_t(server.at(0x1044644c))));
  reinterpret_cast<void(__cdecl*)()>(cleanups[1])();reinterpret_cast<void(__cdecl*)()>(cleanups[0])();check();crt.stop();current=nullptr;
 }
};
