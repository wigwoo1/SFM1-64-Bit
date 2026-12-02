#pragma once
#include "level_map_observation_test_fixture.h"
// TEST ONLY: actual map methods/code remain untouched. The test-owned guarded
// allocator entries below observe and delegate their existing backed services.
struct LevelMapReferenceObservation {
 FinalRulesReferenceFixture& f;StartedPublicRulesReferenceCache& cache;
 LevelMapEvidence evidence;std::vector<std::array<uint32_t,5>> trace;unsigned kind=2;
 inline static LevelMapReferenceObservation* current=nullptr;
 using Allocate=void*(__fastcall*)(void*,void*,uint32_t);
 using Release=void(__fastcall*)(void*,void*,void*);
 Allocate originalAllocate=nullptr;Release originalRelease=nullptr;
 LevelMapReferenceObservation(FinalRulesReferenceFixture& fixtureOwner,StartedPublicRulesReferenceCache& c):f(fixtureOwner),cache(c){trace.reserve(56);require(!current,"exclusive map observation");}
 static void* __fastcall allocation(void* self,void* unused,uint32_t size){auto& a=*current;auto* p=a.originalAllocate(self,unused,size);require(live(p)&&block(p).size==size,"actual backed original allocation");a.evidence.allocated(p,size);return p;}
 static void __fastcall retirement(void* self,void* unused,void* p){auto& a=*current;require(live(p),"live map before actual free");a.evidence.released(p);a.originalRelease(self,unused,p);require(!live(p),"actual guarded map retirement");}
 const char* name()const{return reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(f.server.at(0x10638a38),0)));}
 void snapshot(std::ostream& out,unsigned phase){
  evidence.snapshot(out,phase,name(),rd<uint8_t>(f.server.at(0x10638418),0x44),[](const auto& record){require(block(record.pointer).size==record.size,"original map extent retained");return live(record.pointer);},[&](unsigned i){auto* part=cache.parts[i];for(unsigned slot=0;slot<32;++slot)require(rd<uint32_t>(part,0xc+4*slot)==0,"all original map scopes retired");return std::make_pair(0u,rd<uint32_t>(part,0xd4));});f.check();cache.verify();
 }
 static void observe(unsigned slot,CONTEXT& c){
  auto& a=*current;require(slot<4&&a.trace.size()<56,"bounded real level callback entries");unsigned id=0;
  if(slot<2){for(unsigned i=0;i<3;++i)if(c.Ecx==uintptr_t(a.cache.parts[i]))id=i+1;require(id,"real section receiver");}
  else{
   if(c.Ecx==uintptr_t(a.f.server.at(0x10638418)))id=1;if(c.Ecx==uintptr_t(a.f.rules))id=2;
   require(id&&a.name()&&live(a.name()),"real callback after map publication");a.evidence.identity(a.name());
   const auto expected=(slot==3?(a.kind==3?0x1015c930u:0x1015c940u):0x1002ac90u);
   require(c.Eip==uintptr_t(a.f.server.at(expected))&&(slot!=3||id==1),"actual installed shutdown flag/RET callback");
  }
  std::array<uint32_t,5> row{{slot<2?slot:a.kind,id,0,0,0}};
  for(unsigned i=0;i<3;++i){auto frame=rd<uint32_t>(a.cache.parts[i],0xc+a.cache.thread*4);row[2+i]=frame?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),0):0;if(frame)require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),4)==0,"no invented model records");}
  a.trace.push_back(row);c.EFlags|=0x10000;
 }
 void run(PrivateX86BoundaryObserverFixture& observer,std::ostream& states,std::ostream& calls){
  require(!name()&&rd<uint8_t>(f.server.at(0x10638418),0x44)==0,"genuine initial map/config state");
  require(!constructing&&table[1]==uintptr_t(&factoryAllocate)&&table[5]==uintptr_t(&factoryRelease)&&rd<uint32_t>(f.server.at(0x1043c254),0)==uintptr_t(&allocatorOwner),"actual existing server allocator import and factory-backed storage service");
  originalAllocate=reinterpret_cast<Allocate>(table[1]);originalRelease=reinterpret_cast<Release>(table[5]);const auto entries=observer.entries;const auto handler=observer.observe;
  observer.configure(false);current=this;table[1]=uintptr_t(&allocation);table[5]=uintptr_t(&retirement);
  observer.entries={uint32_t(uintptr_t(cache.module)+0x1f10),uint32_t(uintptr_t(cache.module)+0x2080),uint32_t(uintptr_t(f.server.at(0x1002ac90))),0};observer.observe=&observe;observer.configure(true);
  snapshot(states,0);reinterpret_cast<void(__cdecl*)(const char*)>(f.server.at(0x101634a0))(evidence.caller(0));snapshot(states,1);
  evidence.caller(0)[0]='X';snapshot(states,2);
  reinterpret_cast<void(__cdecl*)(const char*)>(f.server.at(0x101634a0))(evidence.caller(1));snapshot(states,3);evidence.caller(1)[0]='Y';snapshot(states,4);
  observer.configure(false);kind=3;observer.entries[3]=uint32_t(uintptr_t(f.server.at(0x1015c930)));observer.configure(true);
  reinterpret_cast<void(__cdecl*)()>(f.server.at(0x10163500))();snapshot(states,5);
  observer.configure(false);kind=4;observer.entries[3]=uint32_t(uintptr_t(f.server.at(0x1015c940)));observer.configure(true);
  reinterpret_cast<void(__cdecl*)()>(f.server.at(0x10163510))();snapshot(states,6);
  observer.configure(false);observer.entries=entries;observer.observe=handler;table[1]=uintptr_t(originalAllocate);table[5]=uintptr_t(originalRelease);current=nullptr;observer.configure(true);
  require(trace.size()==56&&evidence.records.size()==2&&evidence.events.size()==4&&!name(),"actual whole map lifecycle completed");for(const auto& row:trace)for(auto v:row)emit(calls,v);require(bool(calls),"original level callback wire");
 }
};
