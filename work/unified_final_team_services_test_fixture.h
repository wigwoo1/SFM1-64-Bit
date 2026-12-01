#pragma once
// TEST ONLY shared actual server mapping and host retained-record storage.
RelocatedPrivateServerTestFixture* activeServer=nullptr;
uintptr_t mappedServerAddress(uint32_t address){require(activeServer!=nullptr,"shared actual server mapping");return uintptr_t(activeServer->at(address));}
#include "rebased_team_manager_defaults_test_fixture.h"
#include "source_entity_factory_registry_candidate.h"
#include "source_edict_change_accessor_candidate.h"
#include <set>
#ifndef _WIN64

#endif
std::array<uint8_t,2050*4+64> accessBytes{};
std::vector<uint32_t> entryResults;
std::vector<std::array<uint32_t,2>> accessorTrace,compareTrace;
constexpr std::array<const char*,4> defaultNames{{"Unassigned","Spectator","Red","Blue"}};
constexpr std::array<uint32_t,4> defaultColors{{0,0,0xff,0xff0000}};
const std::array<std::pair<unsigned,float>,12> timerOps{{{0u,3.0f},{3u,.125f},{1u,-.5f},{2u,1.5f},{0u,.25f},{3u,0.0f},{3u,-0.0f},{1u,0.0f},{3u,.75f},{2u,0.0f},{0u,0.0f},{3u,0.0f}}};
#ifndef _WIN64
uint8_t* engineObject=nullptr;uintptr_t recordAllocator=0;
void setupExit(unsigned slot,CONTEXT& c){require(slot==0,"setup registration slot");const auto p=*reinterpret_cast<uint32_t*>(c.Esp+4);require(p==mappedServerAddress(0x10434090)||p==mappedServerAddress(0x10432ea0)||p==mappedServerAddress(0x10432ee0)||p==mappedServerAddress(0x10432f00)||p==mappedServerAddress(0x10433f10)||p==mappedServerAddress(0x10436ff0),"declared real registered destructors");startupCalls.push_back(p);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
uint32_t timerToken(uintptr_t p){for(unsigned i=0;i<4;++i)if(p==uintptr_t(entityAt(i)+0x44))return 0xe900+i;throw std::runtime_error("unknown original event identity");}
void runtimeBoundary(unsigned slot,CONTEXT& c){
 if(slot==0){require(c.Ecx==uintptr_t(engineObject)&&constructing&&actor<4&&*reinterpret_cast<int32_t*>(c.Esp+4)==-1,"real engine interface retained-record request");++recordRequests;PrivateX86BoundaryObserverFixture::returnCdecl(c,uint32_t(uintptr_t(recordAt(indexOrders[order][actor]))));c.Esp+=4;return;}
 if(slot==1){require(c.Eax<4&&c.Eax==entryResults.size(),"actual manager entry returns0..3");entryResults.push_back(c.Eax);require(std::strcmp(reinterpret_cast<const char*>(*reinterpret_cast<uint32_t*>(c.Ebp+8)),defaultNames[c.Eax])==0,"actual per-entry default name");(void)classnameId(reinterpret_cast<const char*>(get<uint32_t>(current,0x5c)));}
 if(slot==2){unsigned id=UINT32_MAX;for(unsigned i=0;i<4;++i)if(c.Ecx==uintptr_t(recordAt(indexOrders[order][i])))id=i;require(id<4&&get<uint32_t>(reinterpret_cast<const uint8_t*>(c.Ecx),0)==0x105,"real network accessor record");accessorTrace.push_back({id,get<uint16_t>(accessBytes.data()+32+4*indexOrders[order][id],2)});}
 if(slot==3){const auto* stack=reinterpret_cast<const uint32_t*>(c.Esp);const auto first=*reinterpret_cast<const uint32_t*>(stack[1]),second=*reinterpret_cast<const uint32_t*>(stack[2]);compareTrace.push_back({timerToken(first),timerToken(second)});}
 c.EFlags|=0x10000; // Actual per-entry return, bridge and comparator resume.
}
#else
struct BufferStorage{void* allocate(size_t n){return ::allocate(n);}void* reallocate(void* p,size_t n){return resize(p,n);}void release(void* p){::release(p);}} buffers;
SourceNetworkTimedQueueCandidate<BufferStorage> timedQueue(buffers);
SourceTeamManagerDefaultsCandidate<BufferStorage> teamManager(buffers);
FactoryHost factoryServices;SourceClassnamePoolCandidate<FactoryHost> pool(factoryServices);
uint32_t timerToken(const SourceNetworkTimedEventCandidate* p){for(unsigned i=0;i<4;++i)if(p==&timedEvents[i]){require(uintptr_t(p)>UINT32_MAX,"owned native-width event identity");return 0xe900+i;}throw std::runtime_error("unknown owned event");}
void compareObserve(SourceNetworkTimedEventCandidate* a,SourceNetworkTimedEventCandidate* b){compareTrace.push_back({timerToken(a),timerToken(b)});}
struct TeamFactory{
 void* create(const char* name){require(made<4,"owned manager ownedTeamFactory quota");actor=made;current=entityAt(actor);const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,uintptr_t(&timedQueue),uintptr_t(current+16),0x10000e107ull};states[actor]=sourceTeamEntityFreshFactoryCandidate(factoryServices,pool,logical,notificationState,binding,0x10000e109ull,uintptr_t(current+12),get<uint32_t>(clockBytes.data(),0x18),name,pending,[](unsigned,const auto&){});(void)classnameId(states[actor].classname);indexedBindings[actor]={&states[actor].base,states[actor].classname,states[actor].base.network.slot08,nullptr,nullptr};timedEvents[actor]={&states[actor].base.network,0,0};return current+12;}
} ownedTeamFactory;
SourceEntityFactoryRegistryCandidate<TeamFactory,FactoryHost> registry(factoryServices);
extern SourceEntityClassnameIndexCandidate classnameIndex;
struct ManagerHost {
 SourceTeamEntityFreshFactoryStateCandidate* createTeam(const char* name){auto* networkable=registry.create(name,[](const char*){});require(networkable==current+12,"real owned registered ownedTeamFactory result");classnameIndex.add(indexedBindings[actor]);return &states[actor];}
 void markChanged(uintptr_t p){unsigned i=UINT32_MAX;for(unsigned j=0;j<4;++j)if(p==uintptr_t(&edicts[indexOrders[order][j]]))i=j;require(i<4,"owned full-width record binding");auto& e=edicts[indexOrders[order][i]];e.flags|=0x101u;accessorTrace.push_back({i,get<uint16_t>(accessBytes.data()+32+4*indexOrders[order][i],2)});sourceEdictChangeAccessorCandidate(reinterpret_cast<SourceEdictChangeAccessorCandidate*>(accessBytes.data()+32),2049,indexOrders[order][i]).word2=0;}
 void schedule(SourceTeamEntityFreshFactoryStateCandidate& e,float interval){const auto i=&e-states.data();require(i>=0&&i<4,"owned state/event mapping");timedQueue.setInterval(timedEvents[size_t(i)],interval,get<float>(clockBytes.data(),0x0c),compareObserve);}
} managerHost;
#endif
#include "rebased_classname_index_inspection_test_fixture.h"

template<class T>void writeVector(std::ofstream& out,const std::vector<T>& values){const uint32_t n=uint32_t(values.size());out.write(reinterpret_cast<const char*>(&n),4);out.write(reinterpret_cast<const char*>(values.data()),std::streamsize(values.size()*sizeof(T)));}
void managerSnapshot(std::ofstream& out,unsigned step,bool indexRetired=false){
 out.write(reinterpret_cast<const char*>(&step),4);snapshot(out,4);indexSnapshot(out,4,indexRetired);
 out.write(reinterpret_cast<const char*>(accessBytes.data()),accessBytes.size());
 uint32_t managerCount,managerCapacity,queueCount,queueCapacity;
 std::vector<uint32_t> managerCells,queueCells;
#ifndef _WIN64
 const auto* m=reinterpret_cast<const uint8_t*>(mappedServerAddress(0x10664438));const auto* q=reinterpret_cast<const uint8_t*>(mappedServerAddress(0x10635d94));managerCount=get<uint32_t>(m,12);managerCapacity=get<uint32_t>(m,4);queueCount=get<uint32_t>(q,12);queueCapacity=get<uint32_t>(q,4);
 for(const auto* h:{m,q}){const auto p=get<uint32_t>(h,0),cap=get<uint32_t>(h,4),count=get<uint32_t>(h,12);require(get<uint32_t>(h,8)==0&&get<uint32_t>(h,16)==p&&count<=cap&&((cap==0)==(p==0)),"original vector controls");if(p)require(live(reinterpret_cast<void*>(p))&&block(reinterpret_cast<void*>(p)).size==size_t(cap)*4,"original vector allocation extent");}
 require(get<uint32_t>(q,20)==mappedServerAddress(0x102495a0),"real queue comparator retained");
 for(unsigned i=0;i<managerCapacity;++i){const auto raw=get<uint32_t>(reinterpret_cast<const uint8_t*>(get<uint32_t>(m,0)),4*i);managerCells.push_back(raw==0xa5a5a5a5?raw:tokenFor(raw));}
 for(unsigned i=0;i<queueCapacity;++i){const auto raw=get<uint32_t>(reinterpret_cast<const uint8_t*>(get<uint32_t>(q,0)),4*i);queueCells.push_back(raw==0xa5a5a5a5?raw:timerToken(raw));}
#else
 managerCount=teamManager.count;managerCapacity=uint32_t(teamManager.capacity);queueCount=timedQueue.count;queueCapacity=uint32_t(timedQueue.capacity);
 if(teamManager.data)require(live(teamManager.data)&&uintptr_t(teamManager.data)>UINT32_MAX&&block(teamManager.data).size==size_t(managerCapacity)*sizeof(void*),"owned full-width manager storage");
 if(timedQueue.data)require(live(timedQueue.data)&&uintptr_t(timedQueue.data)>UINT32_MAX&&block(timedQueue.data).size==size_t(queueCapacity)*sizeof(void*),"owned full-width queue storage");
 for(unsigned i=0;i<managerCapacity;++i){uintptr_t raw;std::memcpy(&raw,teamManager.data+i,sizeof(raw));if(raw==UINT64_C(0xa5a5a5a5a5a5a5a5))managerCells.push_back(0xa5a5a5a5);else{uint32_t token=0;for(unsigned j=0;j<4;++j)if(raw==uintptr_t(&states[j]))token=entityToken(j);require(token,"owned manager pointer");managerCells.push_back(token);}}
 for(unsigned i=0;i<queueCapacity;++i){uintptr_t raw;std::memcpy(&raw,timedQueue.data+i,sizeof(raw));queueCells.push_back(raw==UINT64_C(0xa5a5a5a5a5a5a5a5)?0xa5a5a5a5:timerToken(reinterpret_cast<const SourceNetworkTimedEventCandidate*>(raw)));}
#endif
 const std::array<uint32_t,4> controls{managerCount,managerCapacity,queueCount,queueCapacity};out.write(reinterpret_cast<const char*>(controls.data()),sizeof(controls));writeVector(out,managerCells);writeVector(out,queueCells);writeVector(out,entryResults);writeVector(out,accessorTrace);writeVector(out,compareTrace);checkNotificationInitialization();guards();require(bool(out),"manager snapshot");
}

std::array<uint32_t,3> savedFinalEngineRecords{};
std::ofstream finalTeamWire;
void setupFinalTeams(FinalRulesReferenceFixture& f,NativePrivateWorldImageFixture& image){
 activeServer=&f.server;auto& server=f.server;owner=static_cast<uint8_t*>(server.at(0x1060eeb8));notifications=static_cast<uint8_t*>(server.at(0x105a0208));engineObject=image.base+0x402a1c;recordAllocator=(*reinterpret_cast<uintptr_t**>(engineObject))[0x58/4];
 for(unsigned i=0;i<3;++i)savedFinalEngineRecords[i]=rd<uint32_t>(image.base,0x60d700+4*i);
 wr<uint32_t>(image.base,0x60d700,2049);wr<uint32_t>(image.base,0x60d704,uint32_t(uintptr_t(recordBytes.data()+32)));wr<uint32_t>(image.base,0x60d708,uint32_t(uintptr_t(accessBytes.data()+32)));
 table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);f.crt.bind(0x1043c29c,uint32_t(uintptr_t(&randomService)));
 std::memset(server.at(0x106de6ac),0,12);wr<uint32_t>(server.at(0x1072366c),0,1);wr<uint32_t>(server.at(0x106065dc),0,7);
 stream=order=provided=0;made=randomRequests=entityAllocations=entityReleases=recordRequests=0;for(auto& arena:arenas)arena.fill(0xa5);recordBytes.fill(0xd3);accessBytes.fill(0xd7);for(auto index:indexOrders[order]){auto* r=recordAt(index);wr<uint32_t>(r,0,0x7fffffff);wr<uint32_t>(r,4,0xaabbccdd);wr<uint32_t>(r,8,0x12345678);wr<uint32_t>(r,12,0x11223344);}
 static const char map[]="owned_map";wr<uint32_t>(f.clock.data()+32,0x18,120);wr<uint32_t>(f.clock.data()+32,0x3c,uint32_t(uintptr_t(map)));wr<uint32_t>(f.clock.data()+32,0x58,uint32_t(uintptr_t(recordBytes.data()+32)));f.clockBefore=f.clock;
 PrivateX86BoundaryObserverFixture bp{{uint32_t(mappedServerAddress(0x103ebfce)),0,0,0},setupExit};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(server.at(0x1042dc70))();reinterpret_cast<void(__cdecl*)()>(server.at(0x1041d6d0))();std::memset(owner,0xa5,ownerSpan);for(auto init:{0x1041acc0u,0x1041ad20u,0x1041ad40u,0x1041d0e0u})reinterpret_cast<void(__cdecl*)()>(server.at(init))();bp.configure(false);
}
void checkFinalSubscriptions(void* rules){
 auto* m=reinterpret_cast<uint8_t*>(0x106443c8);require(rd<uint32_t>(m,0x24)==uint32_t(rules!=nullptr),"actual global listener count");
 uintptr_t wrapper=0;if(rules){auto slots=rd<uint32_t>(m,0x18);wrapper=rd<uint32_t>(reinterpret_cast<void*>(slots),0);require(live(reinterpret_cast<void*>(wrapper))&&block(reinterpret_cast<void*>(wrapper)).size==8&&rd<uint32_t>(reinterpret_cast<void*>(wrapper),0)==uintptr_t(rules)+0x45c&&rd<uint32_t>(reinterpret_cast<void*>(wrapper),4)==0,"real server-mode final listener wrapper");}
 require(rd<uint32_t>(m,0x10)==5,"exact five authored descriptors");auto list=rd<uint32_t>(m,4);for(unsigned i=0;i<5;++i){auto* descriptor=reinterpret_cast<void*>(uintptr_t(list)+52*i);require(rd<uint32_t>(descriptor,0x18)==uint32_t(rules!=nullptr),"actual each positive membership count");if(rules){auto array=rd<uint32_t>(descriptor,0xc);require(rd<uint32_t>(reinterpret_cast<void*>(array),0)==wrapper,"same real wrapper in each event");}}
}
void stopFinalTeams(FinalRulesReferenceFixture& f,NativePrivateWorldImageFixture& image,PrivateX86BoundaryObserverFixture& bp){auto& server=f.server;require(made==4&&entityAllocations==4&&recordRequests==4,"four real factory team allocations");require(rd<uint32_t>(server.at(0x10664438),12)==0,"final destructor clears only tracking");
 managerSnapshot(finalTeamWire,1);bp.entries={uint32_t(recordAllocator),uint32_t(mappedServerAddress(0x1032c2e6)),uint32_t(mappedServerAddress(0x10141ff0)),uint32_t(mappedServerAddress(0x102495a0))};bp.observe=runtimeBoundary;
 for(unsigned step=0;step<timerOps.size();++step){auto [which,interval]=timerOps[step];bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,float)>(server.at(0x102189a0))(entityAt(which)+12,interval);bp.configure(false);managerSnapshot(finalTeamWire,step+2);}
 bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,const char*,int32_t)>(server.at(0x10234560))(entityAt(0),defaultNames[0],0);bp.configure(false);managerSnapshot(finalTeamWire,14);
 reinterpret_cast<void(__cdecl*)()>(server.at(0x10433f10))();managerSnapshot(finalTeamWire,15);for(unsigned i:{2u,0u,3u,1u})reinterpret_cast<void(__thiscall*)(void*,void*)>(server.at(0x10110430))(owner,entityAt(i));reinterpret_cast<void(__cdecl*)()>(server.at(0x10432f00))();managerSnapshot(finalTeamWire,16,true);for(actor=0;actor<4;++actor){current=entityAt(actor);reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(server.at(0x10111760))(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(server.at(0x10173400))(current);}
 reinterpret_cast<void(__thiscall*)(void*)>(server.at(0x1038bb10))(server.at(0x10637ed8));reinterpret_cast<void(__thiscall*)(void*)>(server.at(0x1038bbd0))(server.at(0x10637ed8));reinterpret_cast<void(__cdecl*)()>(server.at(0x10436ff0))();for(unsigned i=0;i<3;++i)wr<uint32_t>(image.base,0x60d700+4*i,savedFinalEngineRecords[i]);finalTeamWire.close();indexHistory.close();require(bool(finalTeamWire)&&bool(indexHistory),"team snapshots close");guards();server.verify();image.verify();
}

void finalServiceSnapshot(std::ostream& out,unsigned phase,FinalRulesReferenceFixture& f){
 emit(out,phase);constexpr std::array<uint32_t,3> controlObjects{0x10642220,0x106ccfe8,0x106cd040};constexpr std::array<uint32_t,3> namesAt{0x104c8a18,0x105067e0,0x10506800};constexpr std::array<uint32_t,3> defaultsAt{0x1043f6b0,0x105067fc,0x1050681c};constexpr std::array<uint32_t,3> flagsAt{0x2000,0x2010,0x2010};
 for(unsigned i=0;i<3;++i){auto* c=f.server.at(controlObjects[i]);bool alive=phase<3;auto payload=rd<uint32_t>(c,36);uint32_t cap=i?4u:2u,value=uint32_t(i==0&&phase>0);std::array<uint8_t,88> expected{};
  wr<uint32_t>(expected.data(),0,uint32_t(uintptr_t(f.server.at(alive?0x10529024:0x10528e3c))));wr<uint32_t>(expected.data(),4,uint32_t(uintptr_t(f.server.at(i?controlObjects[i-1]:0x106661f0))));wr<uint32_t>(expected.data(),12,uint32_t(uintptr_t(f.server.at(namesAt[i]))));wr<uint32_t>(expected.data(),16,i?rd<uint32_t>(f.server.at(0x105f728c),0):uint32_t(uintptr_t(f.server.at(0x104c8a28))));wr<uint32_t>(expected.data(),20,flagsAt[i]);wr<uint32_t>(expected.data(),24,uint32_t(uintptr_t(f.server.at(0x10529000))));wr<uint32_t>(expected.data(),28,uint32_t(uintptr_t(c)));wr<uint32_t>(expected.data(),32,uint32_t(uintptr_t(f.server.at(defaultsAt[i]))));wr<uint32_t>(expected.data(),36,payload);wr<uint32_t>(expected.data(),40,cap);wr<float>(expected.data(),44,float(value));wr<uint32_t>(expected.data(),48,value);require(std::memcmp(c,expected.data(),88)==0,"complete extra control bytes through unified lifetime");require((payload!=0)==alive,"unified extra control payload lifetime");std::string textValue=i==1?"RED":i==2?"BLU":value?"1":"0";if(alive){auto* p=reinterpret_cast<void*>(uintptr_t(payload));require(live(p)&&block(p).size==cap&&std::memcmp(p,textValue.c_str(),cap)==0,"extra controls actual full owned default string");}
  emit(out,alive?1u:2u);emit(out,cap);emit(out,value?0x3f800000u:0u);emit(out,value);text(out,alive?textValue:std::string{});
 }
 auto* m=reinterpret_cast<void*>(0x106443c8);const uint32_t cap=phase?8u:0u,count=uint32_t(phase==1||phase==2);auto* list=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(m,4)));auto* dictionary=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(m,0x7c)));uintptr_t wrapper=0;
 const char* eventNames[]={"teamplay_point_captured","teamplay_capture_blocked","teamplay_round_win","teamplay_flag_event","player_escort_score"};
 auto slots=[&](void* vector){require(rd<uint32_t>(vector,4)==cap&&rd<uint32_t>(vector,8)==0&&rd<uint32_t>(vector,12)==count&&rd<uint32_t>(vector,16)==rd<uint32_t>(vector,0),"complete unified membership vector controls");auto* data=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(vector,0)));require((data!=nullptr)==bool(cap),"membership vector storage domain");if(cap){require(live(data)&&block(data).size==32,"actual8slot membership owner");auto first=rd<uint32_t>(data,0);if(!wrapper)wrapper=first;require(first==wrapper,"same actual listener wrapper in all six vectors");for(unsigned j=1;j<8;++j)require(rd<uint32_t>(data,j*4)==0xa5a5a5a5,"all unused membership slots preserve poison");}emit(out,cap);emit(out,count);};
 slots(static_cast<uint8_t*>(m)+0x18);for(unsigned i=0;i<5;++i){auto* d=static_cast<uint8_t*>(list)+52*i;auto id=rd<uint32_t>(d,4);require(id<5,"bounded actual descriptor dictionary ID");auto* name=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(dictionary,id*24+16)));require(std::string(name)==eventNames[i],"actual five event names and descriptor order");text(out,name);slots(d+12);}
 if(wrapper){require(live(reinterpret_cast<void*>(wrapper))==bool(count),"listener wrapper freed at actual final destructor");if(count)require(rd<uint32_t>(reinterpret_cast<void*>(wrapper),0)==uintptr_t(f.rules)+0x45c&&rd<uint32_t>(reinterpret_cast<void*>(wrapper),4)==0,"actual final listener owner and server mode");}guards();require(bool(out),"service wire writes");
}
