// TEST ONLY observe completed rules deletion BEFORE config/service cleanup.
// TEST ONLY public entry adaptation; all remaining accepted checks preserved.
#pragma once
#include "relocated_private_server_test_fixture.h"
#include "middle_rules_crt_test_fixture.h"
// Whole original intermediate constructor/destructor on explicitly supplied
// cleared final-factory-sized storage. No intermediate factory exists/claimed.
std::vector<uint8_t> roundExtraExpected;
struct FinalRulesReferenceFixture;
void observeStartedRulesRetired(FinalRulesReferenceFixture&);
void invokePublicRulesCreation(FinalRulesReferenceFixture&);
struct FinalRulesReferenceFixture {
 RelocatedPrivateServerTestFixture server;MiddleRulesCRTTestFixture crt;
 static constexpr std::array<uint32_t,10> init{0x1041da60,0x1041d5d0,0x1041cd60,0x1041cd90,0x1041f060,0x10423b70,0x10423940,0x104216b0,0x1042bf30,0x1042bf60};
 static constexpr std::array<uint32_t,10> exits{0x104341d0,0x10433fc0,0x10433cb0,0x10433cc0,0x104349c0,0x104368b0,0x10436820,0x10435a00,0x10439c20,0x10439c30};
 static constexpr std::array<uint32_t,4> controls{0x106367a0,0x106356a8,0x10635700,0x1063aee0};
 std::vector<uintptr_t> cleanups;std::array<uint8_t,160> clock{},clockBefore{};void* rules=nullptr;void* console=nullptr;
 std::array<uint8_t,0x90c> expected{};
 inline static FinalRulesReferenceFixture* current=nullptr;
 static void capture(unsigned slot,CONTEXT& c){auto& f=*current;require(slot==0&&f.cleanups.size()<exits.size(),"bounded real initializer cleanup capture");auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(p==uintptr_t(f.server.at(exits[f.cleanups.size()])),"actual inherited-service cleanup identity");f.cleanups.push_back(p);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
 FinalRulesReferenceFixture(const char* path,Providers& providers,void* filesystem):server(path),crt(server){
  require(!current,"exclusive inherited fixture");current=this;
  for(auto entry:std::array<std::pair<uint32_t,const char*>,2>{{{0x1043c234,"Warning"},{0x1043c244,"Msg"}}}){auto f=GetProcAddress(providers.tier,entry.second);require(f,"real diagnostic export");crt.bind(entry.first,uint32_t(uintptr_t(f)));}
  require(rd<uint8_t>(server.at(0x10638a34),0)==0,"genuine pre-system-start context");
  {PrivateX86BoundaryObserverFixture captureObserver{{uint32_t(uintptr_t(server.at(0x103ebfce))),0,0,0},capture};captureObserver.configure(true);for(auto p:init)reinterpret_cast<void(__cdecl*)()>(server.at(p))();captureObserver.configure(false);}
  clock.fill(0xaf);std::fill(clock.begin()+32,clock.begin()+128,uint8_t(0));wr<uint32_t>(clock.data()+32,0x14,1);wr<uint32_t>(clock.data()+32,0x3c,uint32_t(uintptr_t(server.at(0x1043f620))));clockBefore=clock;
  crt.bind(0x10635ca0,uint32_t(uintptr_t(clock.data()+32)));crt.bind(0x10635ca8,0x10402a1c);crt.bind(0x10635cb0,uint32_t(uintptr_t(filesystem)));
  // Existing verified allocation observer delegates all symbol operations to
  // the genuine normally loaded KeyValuesSystem; no parser success stub.
  kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);
  crt.bind(0x1043c298,uint32_t(uintptr_t(&keyValuesSystem)));reinterpret_cast<void(__cdecl*)()>(server.at(0x10430210))();
 }
 void registerControls(void* c){console=c;crt.bind(0x106de1b4,uint32_t(uintptr_t(c)));auto* vt=*reinterpret_cast<uintptr_t**>(c);const char* names[]={"skill","servercfgfile","lservercfgfile","nextlevel"};
  for(unsigned i=0;i<controls.size();++i){reinterpret_cast<void(__thiscall*)(void*,void*)>(vt[9])(c,server.at(controls[i]));require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(vt[15])(c,names[i])==server.at(controls[i]),"genuine registered control lookup identity");}
 }
 void construct(){require(!rules,"fresh factory owner");require(rd<uint32_t>(server.at(0x10636660),0)==0,"genuine null pre-start network proxy");
  invokePublicRulesCreation(*this);require(rules&&live(rules)&&block(rules).size==0x90c,"actual complete final factory owner");
  require(rd<uint32_t>(rules,0)==uintptr_t(server.at(0x10506404))&&rd<uint32_t>(server.at(0x10636664),0)==uintptr_t(rules),"actual round vtable/publication");
  require(rd<uint32_t>(rules,4)==0&&rd<uint32_t>(rules,8)==uintptr_t(server.at(0x10496a70))&&rd<uint32_t>(rules,12)==0,"actual factory root/reserved fields");
  auto outer=rd<uint32_t>(rules,16);require(outer&&live(reinterpret_cast<void*>(uintptr_t(outer)))&&block(reinterpret_cast<void*>(uintptr_t(outer))).size==40,"two-slot owned voice menu vector");
  require(rd<uint32_t>(rules,20)==2&&rd<uint32_t>(rules,24)==0&&rd<uint32_t>(rules,28)==1&&rd<uint32_t>(rules,32)==outer,"complete outer vector controls");
  auto* menu=reinterpret_cast<void*>(uintptr_t(outer));auto inner=rd<uint32_t>(menu,0);require(inner&&live(reinterpret_cast<void*>(uintptr_t(inner)))&&block(reinterpret_cast<void*>(uintptr_t(inner))).size==72,"one actual nested voice item owner");
  require(rd<uint32_t>(menu,4)==1&&rd<uint32_t>(menu,8)==0&&rd<uint32_t>(menu,12)==1&&rd<uint32_t>(menu,16)==inner,"complete inner voice vector controls");
  auto* item=reinterpret_cast<void*>(uintptr_t(inner));require(rd<int>(item,0)==0&&rd<uint8_t>(item,4)==1&&rd<uint8_t>(item,5)==0&&std::string(static_cast<const char*>(item)+6)=="owned_activity","actual parsed voice concept/subtitles/activity");
  for(size_t i=6+15;i<70;++i)require(rd<uint8_t>(item,i)==0,"activity copy zero fills remainder");
  for(size_t i=20;i<40;++i)require(rd<uint8_t>(menu,i)==0xa5,"unused outer vector bytes unchanged");
  require(rd<uint32_t>(server.at(0x1063846c),0)==1&&rd<int>(server.at(0x106383bc),0)==1,"real skill helper ran");
  auto* next=server.at(0x1063aee0);auto str=rd<uint32_t>(next,36);require(str&&rd<uint8_t>(reinterpret_cast<void*>(uintptr_t(str)),0)==0,"nextlevel cleared by actual secondary setter");
  require(roundExtraExpected.size()==0x90c-36,"independent entire extra owner prediction");auto extra=roundExtraExpected;wr<uint32_t>(extra.data(),0x22c-36,uint32_t(uintptr_t(server.at(0x105dd730))));wr<uint32_t>(extra.data(),0x45c-36,uint32_t(uintptr_t(server.at(0x105063f4))));require(std::memcmp(static_cast<uint8_t*>(rules)+36,extra.data(),extra.size())==0,"all round fields and untouched supplied padding match independent prediction");
  std::memcpy(expected.data(),rules,expected.size());check();
 }
 void check(){require(clock==clockBefore,"clock/map borrowed data unchanged");require(rules&&live(rules)&&std::memcmp(expected.data(),rules,expected.size())==0,"all constructed owner bytes stable");crt.checkThread();guards();server.verify();}
 void stop(){check();auto* vt=*reinterpret_cast<uintptr_t**>(rules);require(vt[0x30/4]==uintptr_t(server.at(0x102ffe00)),"actual round scalar deleting destructor slot");auto* owner=rules;reinterpret_cast<void*(__thiscall*)(void*,unsigned)>(vt[0x30/4])(rules,1);rules=nullptr;require(!live(owner)&&rd<uint32_t>(server.at(0x10636664),0)==0,"actual nested/base/owner retirement");observeStartedRulesRetired(*this);
  auto* cv=*reinterpret_cast<uintptr_t**>(console);for(auto p:controls)reinterpret_cast<void(__thiscall*)(void*,void*)>(cv[10])(console,server.at(p));for(size_t i=cleanups.size();i>0;--i)reinterpret_cast<void(__cdecl*)()>(cleanups[i-1])();crt.checkThread();guards();server.verify();current=nullptr;
 }
};
