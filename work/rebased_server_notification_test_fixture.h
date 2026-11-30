#pragma once
#include "source_team_entity_initialization_candidate.h"
#include "source_edict_change_accessor_candidate.h"
#include "relocated_private_server_test_fixture.h"
std::ostringstream crossModuleEvidence(std::ios::binary);
std::array<uint8_t,192> proxyArena;
std::array<uint8_t,2050*16+64> crossRecords;
std::array<uint8_t,2050*4+64> crossAccessors;
std::vector<uint8_t> originalRebasedImage;
std::array<uint32_t,3> relocationMetadata{};
uint32_t crossIndex=0;unsigned crossCase=0;
std::array<uint32_t,4> crossCalls{};
#ifndef _WIN64
uint32_t crossServerBase=0;
void crossObservation(unsigned slot,CONTEXT& c){
 require(slot<4,"cross module observer slot");++crossCalls[slot];
 if(slot==1)require(c.Ecx==uintptr_t(crossRecords.data()+32+16*crossIndex),"actual rebased bridge record receiver");
 if(slot==2)require(c.Ecx==0x10402a1c&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==uintptr_t(crossRecords.data()+32+16*crossIndex),"original engine object and record through genuine interface");
 c.EFlags|=0x10000;
}
void exerciseCrossModule(std::ostream& out,NativePrivateWorldImageFixture& engine,const char* serverPath){
 RelocatedPrivateServerTestFixture server(serverPath);crossServerBase=uint32_t(uintptr_t(server.base));
 originalRebasedImage.assign(server.base,server.base+server.size);relocationMetadata={crossServerBase,uint32_t(server.size),server.relocations};
 require(reinterpret_cast<void*(__cdecl*)()>(server.at(0x1032bba0))()==server.at(0x105eec7c),"actual rebased getter returns correctly relocated global");
 require(rd<uint32_t>(server.at(0x10636660),0)==0&&rd<uint32_t>(server.at(0x10635ca8),0)==0,"untouched server proxy/engine service globals before explicit bindings");
 wr<uint32_t>(server.at(0x10635ca8),0,0x10402a1c);
 std::array<uint32_t,3> beforeEngine{};for(unsigned i=0;i<3;++i)beforeEngine[i]=rd<uint32_t>(engine.base,0x60d700+4*i);
 wr<uint32_t>(engine.base,0x60d700,2049);wr<uint32_t>(engine.base,0x60d704,uint32_t(uintptr_t(crossRecords.data()+32)));wr<uint32_t>(engine.base,0x60d708,uint32_t(uintptr_t(crossAccessors.data()+32)));
 PrivateX86BoundaryObserverFixture observer{{crossServerBase+0x150b30,crossServerBase+0x141ff0,0x1012ada0,0x101b17c0},crossObservation};
#else
void exerciseCrossModule(std::ostream& out){
#endif
 emit(out,uint32_t(72));
 for(uint32_t index:{0u,1024u,2048u})for(unsigned mode=0;mode<6;++mode)for(unsigned seed=0;seed<4;++seed){crossIndex=index;
  proxyArena.fill(0xe7);std::fill(proxyArena.begin(),proxyArena.begin()+32,uint8_t(0xd1));std::fill(proxyArena.end()-32,proxyArena.end(),uint8_t(0xd1));
  crossRecords.fill(0xd3);crossAccessors.fill(0xd7);auto* proxy=proxyArena.data()+32;auto* record=crossRecords.data()+32+16*crossIndex;
  const bool hasRecord=mode>=3;const uint8_t scheduled=mode==2||mode==3?1:mode==5?2:0;
  const uint8_t flags=std::array<uint8_t,4>{0,1,0x80,0xe6}[seed];const uint32_t recordFlags=std::array<uint32_t,4>{0,4,0x100,0x80000000}[seed];
  wr<uint8_t>(proxy,0x54,scheduled);wr<uint8_t>(proxy,0x58,flags);
  wr<uint32_t>(record,0,recordFlags);wr<uint32_t>(record,4,0xaabbccdd);wr<uint32_t>(record,8,0x12345678);wr<uint32_t>(record,12,0x11223344);
  wr<uint16_t>(crossAccessors.data(),32+4*crossIndex,uint16_t(0x1234+seed));wr<uint16_t>(crossAccessors.data(),34+4*crossIndex,std::array<uint16_t,4>{0,0xffff,0xa5a5,0x8000}[seed]);
#ifndef _WIN64
  wr<uint32_t>(proxy,0x18,hasRecord?uint32_t(uintptr_t(record)):0);wr<uint32_t>(server.at(0x10636660),0,mode?uint32_t(uintptr_t(proxy)):0);
  auto expected=server.expected;wr<uint32_t>(expected.data(),0x635ca8,0x10402a1c);wr<uint32_t>(expected.data(),0x636660,mode?uint32_t(uintptr_t(proxy)):0);
  observer.configure(true);reinterpret_cast<void(__cdecl*)()>(server.at(0x10150b30))();observer.configure(false);
  require(std::memcmp(server.base,expected.data(),server.size)==0,"whole rebased server data unchanged outside explicit bindings");server.verify();engine.verify();
  auto normalized=proxyArena;wr<uint32_t>(normalized.data(),32+0x18,hasRecord?0xe401:0);
#else
  SourceTeamEntityInitialStateCandidate state;state.base.network.deferredScheduled=scheduled;state.base.network.flags4c=flags;state.base.network.slot0c=hasRecord?uintptr_t(record):0;
  struct NotificationHost{void markChanged(uintptr_t p){require(p==uintptr_t(crossRecords.data()+32+16*crossIndex)&&p>UINT32_MAX,"owned full-width record identity");auto* r=reinterpret_cast<void*>(p);wr<uint32_t>(r,0,rd<uint32_t>(r,0)|0x101u);sourceEdictChangeAccessorCandidate(reinterpret_cast<SourceEdictChangeAccessorCandidate*>(crossAccessors.data()+32),2049,crossIndex).word2=0;for(unsigned i=1;i<4;++i)++crossCalls[i];}} host;
  ++crossCalls[0];if(mode)sourceTeamEntityNotifyCandidate(state,host);
  require(uintptr_t(&state)>UINT32_MAX&&uintptr_t(record)>UINT32_MAX,"owned notification state above4GiB");
  auto normalized=proxyArena;wr<uint32_t>(normalized.data(),32+0x18,hasRecord?0xe401:0);wr<uint8_t>(normalized.data(),32+0x58,state.base.network.flags4c);
#endif
  emit(out,crossCase++);out.write(reinterpret_cast<const char*>(normalized.data()),normalized.size());out.write(reinterpret_cast<const char*>(crossRecords.data()),crossRecords.size());out.write(reinterpret_cast<const char*>(crossAccessors.data()),crossAccessors.size());
 }
 require(crossCalls==std::array<uint32_t,4>{72,12,12,12},"72 complete notifications and12 real-or-owned accessor paths");for(auto n:crossCalls)emit(out,n);
#ifndef _WIN64
 for(unsigned i=0;i<3;++i)wr<uint32_t>(engine.base,0x60d700+4*i,beforeEngine[i]);server.verify();engine.verify();
#endif
}
