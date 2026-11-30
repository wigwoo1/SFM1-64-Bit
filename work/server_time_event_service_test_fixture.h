#pragma once
#include "source_game_event_dispatch_candidate.h"
extern std::ostringstream timeEvidence;
#ifndef _WIN64
void finishServerTime(std::ostream&);
#else
void finishServerTime(std::ostream&,Registry&);
#endif
std::ostringstream eventEvidence(std::ios::binary);
struct Delivery {uint32_t id;std::string name;int32_t seconds,split;};
std::vector<Delivery> deliveries;
void receiveEvent(uint32_t id,void* event){
#ifndef _WIN64
 auto* vt=*reinterpret_cast<uintptr_t**>(event);
 auto* n=reinterpret_cast<const char*(__thiscall*)(void*)>(vt[1])(event);
 auto getInt=reinterpret_cast<int32_t(__thiscall*)(void*,const char*,int32_t)>(vt[7]);
 require(rd<uint32_t>(manager,0x9c)==GetCurrentThreadId()&&rd<uint32_t>(manager,0xa0)==1,"callback under actual dispatch lock");
 deliveries.push_back({id,n,getInt(event,"seconds",-777),getInt(event,"splitscreenplayer",-777)});
#else
 auto& e=*static_cast<SourceGameEventCandidate*>(event);
 auto getInt=[&](const char* key){auto* f=sourceMaterialPatchFindCandidate(e.payload,key,false);require(f&&f->kind==2,"typed callback integer");return int32_t(f->bits);};
 deliveries.push_back({id,e.payload.key,getInt("seconds"),getInt("splitscreenplayer")});
#endif
}
#ifndef _WIN64
std::array<uint32_t,4> actualEventCalls{};
void observeEvent(unsigned slot,CONTEXT& c){require(slot<4,"event observation slot");if(slot==0)require(c.Ecx==managerAddress,"actual dispatcher receiver");else if(slot==3)require(c.Ecx==0x103ffaa0,"actual split-screen receiver");else require(live(reinterpret_cast<void*>(uintptr_t(c.Ecx)))&&block(reinterpret_cast<void*>(uintptr_t(c.Ecx))).size==12,"actual event constructor/destructor receiver");++actualEventCalls[slot];c.EFlags|=0x10000;}
std::array<uint32_t,3> extraExits{};unsigned extraExitCount=0;
uint32_t splitTLSIndex=UINT32_MAX;void* splitPayload=nullptr;HMODULE splitProvider=nullptr;
void extraRegistration(unsigned slot,CONTEXT& c){require(slot==0&&extraExitCount<3,"extra actual registrations");extraExits[extraExitCount++]=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void bindExtraServices(NativePrivateWorldImageFixture& image,Providers& providers){
 splitProvider=providers.tier;
 for(const auto& entry:std::array<std::pair<uint32_t,const char*>,5>{{
  {0x1031a670,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"},
  {0x1031a674,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"},
  {0x1031a678,"??0CThreadLocalBase@GenericThreadLocals@@QAE@XZ"},
  {0x1031a67c,"??1CThreadLocalBase@GenericThreadLocals@@QAE@XZ"},
  {0x1031a4d0,"CommandLine"}}}){
  auto f=GetProcAddress(providers.tier,entry.second);require(f!=nullptr,"actual TLS/command-line provider export");wr<uint32_t>(reinterpret_cast<void*>(entry.first),0,uint32_t(uintptr_t(f)));
 }
 // These are additional authenticated data-import bindings, not code patches.
 // Runtime baseline was captured earlier: applyEventFinal accounts for them.
 (void)image;
 PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},extraRegistration};observer.configure(true);
 reinterpret_cast<void(__cdecl*)()>(0x10307560)();reinterpret_cast<void(__cdecl*)()>(0x1030d560)();reinterpret_cast<void(__cdecl*)()>(0x1030d4d0)();observer.configure(false);
 require(extraExitCount==3&&extraExits[0]==0x10314d90&&extraExits[1]==0x103175c0&&extraExits[2]==0x10317520,"real TLS/logger registered lifetimes");
 splitTLSIndex=rd<uint32_t>(reinterpret_cast<void*>(0x103ffab8),0);require(splitTLSIndex!=UINT32_MAX,"real TLS constructor index");
 require(reinterpret_cast<int(__thiscall*)(void*)>(0x1025ca20)(reinterpret_cast<void*>(0x10644574))==0,"actual initialized log sink disabled");
}
void retireSplitScreenTLS(){
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(splitProvider,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));
 auto put=reinterpret_cast<void(__thiscall*)(void*,void*)>(GetProcAddress(splitProvider,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"));
 require(get(reinterpret_cast<void*>(0x103ffab8))==splitPayload&&splitPayload&&live(splitPayload),"exclusive actual TLS payload before retained-storage retirement");
 put(reinterpret_cast<void*>(0x103ffab8),nullptr);release(splitPayload);reinterpret_cast<void(__cdecl*)()>(0x10314d90)();reinterpret_cast<void(__cdecl*)()>(0x103175c0)();
}
void applyEventFinal(std::vector<uint8_t>& expected){
 for(size_t at:{0x31a670u,0x31a674u,0x31a678u,0x31a67cu,0x31a4d0u})wr<uint32_t>(expected.data(),at,rd<uint32_t>(reinterpret_cast<void*>(0x10000000+at),0));
 // Actual provider destructor calls TlsFree and invalidates the index to -1.
 wr<uint32_t>(expected.data(),0x3ffab8,UINT32_MAX);
 require(rd<uint32_t>(reinterpret_cast<void*>(0x103ffab8),0)==UINT32_MAX,"actual provider destructor invalidates TLS index");
 wr<uint32_t>(expected.data(),0x6a7630,0x10644498);
 std::array<uint8_t,88> control{};for(const auto& p:std::array<std::pair<size_t,uint32_t>,7>{{{0,0x103b6cac},{12,0x103556a8},{16,0x1031c308},{20,0x4000},{24,0x103b6ed8},{28,0x10644498},{32,0x1031ebfc}}})wr<uint32_t>(control.data(),p.first,p.second);wr<uint32_t>(control.data(),40,2);std::memcpy(expected.data()+0x644498,control.data(),control.size());
 std::memcpy(expected.data()+0x6390b8,"hl2",4);require(std::string(reinterpret_cast<const char*>(0x106390b8))=="hl2","actual no-argument provider game-directory default");
}
void exerciseEvents(std::ostream& out,NativePrivateWorldImageFixture& image,Providers& providers){
 bindExtraServices(image,providers);{PrivateX86BoundaryObserverFixture eventObserver{{0x101731c0,0x10172b50,0x10172bb0,0x10083550},observeEvent};eventObserver.configure(true);
 auto create=reinterpret_cast<void*(__thiscall*)(void*,const char*,bool,uint32_t*)>(0x10174cc0);
 auto destroy=reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10172d90);
 auto fire=reinterpret_cast<bool(__thiscall*)(void*,void*,bool)>(0x10174310);
 auto client=reinterpret_cast<bool(__thiscall*)(void*,void*)>(0x10174360);
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(providers.tier,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));
 auto* e=create(manager,"teamplay_map_time_remaining",false,nullptr);require(e,"genuine positive event creation");
 splitPayload=get(reinterpret_cast<void*>(0x103ffab8));require(splitPayload&&live(splitPayload)&&block(splitPayload).size==4&&rd<int16_t>(splitPayload,0)==0,"real lazy per-thread split-screen value");destroy(manager,e);
 const auto baseline=liveCount();emit(out,uint32_t(16));
 for(const char* invalid:{static_cast<const char*>(nullptr),"","intro_finish"}){auto* refused=create(manager,invalid,false,nullptr);require(!refused,"null/empty/unlistened creation refusal");emit(out,uint32_t(refused!=nullptr));}
 require(!fire(manager,nullptr,false)&&!client(manager,nullptr),"null fire false");emit(out,uint32_t(0));emit(out,uint32_t(0));destroy(manager,nullptr);
 auto* forced=create(manager,"intro_finish",true,nullptr);require(forced&&live(forced)&&block(forced).size==12,"force creates unlistened event");emit(out,uint32_t(1));std::vector<const void*> forcedAllocations;writeNode(out,extract(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(forced,8))),forcedAllocations));require(liveCount()==baseline+forcedAllocations.size()+1,"exclusive forced payload allocations");destroy(manager,forced);require(!live(forced)&&liveCount()==baseline,"explicit free retires unlistened event");
 for(unsigned i=0;i<16;++i){
  const int16_t split=std::array<int16_t,4>{-1,0,1,32767}[i/4];wr<int16_t>(splitPayload,0,split);
  const int32_t value=std::array<int32_t,4>{0,-1,INT32_MIN,INT32_MAX}[i%4];
  deliveries.clear();e=create(manager,"teamplay_map_time_remaining",false,nullptr);require(e&&block(e).size==12&&rd<uint32_t>(e,0)==0x1035505c,"complete actual game-event allocation/vtable");
  auto* vt=*reinterpret_cast<uintptr_t**>(e);reinterpret_cast<void(__thiscall*)(void*,const char*,int32_t)>(vt[12])(e,"seconds",value);
  std::vector<const void*> allocations;auto payload=extract(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(e,8))),allocations);require(liveCount()==baseline+allocations.size()+1,"exclusive event and payload allocations");
  emit(out,i);writeNode(out,payload);bool result=i%2?client(manager,e):fire(manager,e,i%4==2);emit(out,uint32_t(result));require(!live(e)&&liveCount()==baseline,"fire consumes entire event/payload ownership");
  emit(out,uint32_t(deliveries.size()));for(const auto& d:deliveries){emit(out,d.id);text(out,d.name);emit(out,d.seconds);emit(out,d.split);}guards();listenerGuards();
 }
 eventObserver.configure(false);}require(actualEventCalls==std::array<uint32_t,4>{18,18,18,18},"actual dispatch/construct/destruct/split getter counts");
 finishServerTime(timeEvidence);
 auto* cv=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x69414c)));auto* cvt=*reinterpret_cast<uintptr_t**>(cv);reinterpret_cast<void(__thiscall*)(void*,void*)>(cvt[10])(cv,reinterpret_cast<void*>(0x10644498));reinterpret_cast<void(__cdecl*)()>(0x10317520)();
}
#else
void exerciseEvents(std::ostream& out,Registry& memberships){
 SourceGameEventDispatchCandidate<Storage> dispatcher(memberships);emit(out,uint32_t(16));
 for(const char* invalid:{static_cast<const char*>(nullptr),"","intro_finish"}){auto refused=dispatcher.create(invalid,false,0);require(!refused,"typed null/empty/unlistened refusal");emit(out,uint32_t(0));}
 for(unsigned i=0;i<2;++i){require(!dispatcher.fire({},false,i!=0,[](uintptr_t){return 42;},[](uintptr_t,SourceGameEventCandidate&){throw std::runtime_error("null dispatch callback");}),"typed null fire false");emit(out,uint32_t(0));}
 auto forced=dispatcher.create("intro_finish",true,0);require(bool(forced),"typed forced unlistened event");emit(out,uint32_t(1));writeNode(out,forced->payload);forced.reset();
 for(unsigned i=0;i<16;++i){const auto split=std::array<int32_t,4>{-1,0,1,32767}[i/4];const auto value=std::array<int32_t,4>{0,-1,INT32_MIN,INT32_MAX}[i%4];deliveries.clear();auto event=dispatcher.create("teamplay_map_time_remaining",false,split);require(event&&uintptr_t(event.get())>UINT32_MAX,"native-width owned game event");event->setInt("seconds",value);emit(out,i);writeNode(out,event->payload);bool result=dispatcher.fire(std::move(event),i%4==2,i%2!=0,[](uintptr_t p){return reinterpret_cast<Listener*>(p)->debugId();},[](uintptr_t p,SourceGameEventCandidate& e){reinterpret_cast<Listener*>(p)->receive(&e);});emit(out,uint32_t(result));require(!event,"typed fire consumes owner");emit(out,uint32_t(deliveries.size()));for(const auto& d:deliveries){emit(out,d.id);text(out,d.name);emit(out,d.seconds);emit(out,d.split);}guards();listenerGuards();}
 finishServerTime(timeEvidence,memberships);
}
#endif
