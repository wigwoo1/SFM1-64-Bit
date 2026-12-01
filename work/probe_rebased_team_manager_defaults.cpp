#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "relocated_private_server_test_fixture.h"
#include "rebased_server_crt_test_fixture.h"
RelocatedPrivateServerTestFixture* activeServer=nullptr;
LONG CALLBACK traceRebasedFault(EXCEPTION_POINTERS* p){if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){auto& c=*p->ContextRecord;std::cerr<<"REBASED_FAULT ip="<<std::hex<<c.Eip<<" ecx="<<c.Ecx<<" eax="<<c.Eax<<" edx="<<c.Edx<<" esp="<<c.Esp<<" hostbase="<<uintptr_t(GetModuleHandleA(nullptr))<<"\n";auto* stack=reinterpret_cast<uint32_t*>(c.Esp);for(unsigned i=0;i<12;++i)std::cerr<<"stack["<<i<<"]="<<stack[i]<<"\n";}return EXCEPTION_CONTINUE_SEARCH;}
uintptr_t mappedServerAddress(uint32_t address){require(activeServer!=nullptr,"live relocated server identity mapping");return uintptr_t(activeServer->at(address));}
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
int main(int argc,char** argv){try{
 require(argc==4,"server or -, engine or -, output required");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);AddVectoredExceptionHandler(1,traceRebasedFault);NativePrivateWorldImageFixture engineImage(argv[2]);engineImage.seal();EngineCRTReferenceFixture engineCRT(engineImage);RelocatedPrivateServerTestFixture image(argv[1]);activeServer=&image;RebasedServerCRTTestFixture serverCRT(image);owner=static_cast<uint8_t*>(image.at(0x1060eeb8));notifications=static_cast<uint8_t*>(image.at(0x105a0208));engineObject=engineImage.base+0x402a1c;recordAllocator=(*reinterpret_cast<uintptr_t**>(engineObject))[0x58/4];const std::array<uint32_t,3> originalEngineBindings{rd<uint32_t>(engineImage.base,0x60d700),rd<uint32_t>(engineImage.base,0x60d704),rd<uint32_t>(engineImage.base,0x60d708)};require(recordAllocator>=uintptr_t(engineImage.base)&&recordAllocator<uintptr_t(engineImage.base+engineImage.size),"real record allocator method");wr<uint32_t>(engineImage.base,0x60d700,2049);wr<uint32_t>(engineImage.base,0x60d704,uint32_t(uintptr_t(recordBytes.data()+32)));wr<uint32_t>(engineImage.base,0x60d708,uint32_t(uintptr_t(accessBytes.data()+32)));
 table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);serverCRT.bind(0x1043c254,uint32_t(uintptr_t(&allocatorOwner)));*reinterpret_cast<uint32_t*>(mappedServerAddress(0x10635ca0))=uint32_t(uintptr_t(clockBytes.data()));*reinterpret_cast<uint32_t*>(mappedServerAddress(0x10635ca8))=uint32_t(uintptr_t(engineObject));serverCRT.bind(0x1043c29c,uint32_t(uintptr_t(&randomService)));std::memset(reinterpret_cast<void*>(mappedServerAddress(0x106de6ac)),0,12);*reinterpret_cast<uint32_t*>(mappedServerAddress(0x1072366c))=1;*reinterpret_cast<uint32_t*>(mappedServerAddress(0x106065dc))=7;
 indexHistory.open(std::string(argv[3])+".index.local.bin",std::ios::binary);PrivateX86BoundaryObserverFixture bp{{mappedServerAddress(0x103ebfce),0,0,0},setupExit};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1042dc70))();reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1041d6d0))();bp.configure(false);
#else
 registry.install(ownedTeamFactory,"tf_team");
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output");unsigned cases=0,caseSnapshots=0;
 for(stream=0;stream<3;++stream)for(order=0;order<2;++order)for(unsigned profile=0;profile<4;++profile){
  const float now=std::array<float,4>{{-4,0,120.25f,16777216.0f}}[profile];clockBytes.fill(0xe7);put<float>(clockBytes.data(),0x0c,now);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);accessBytes.fill(0xd7);for(auto& a:arenas)a.fill(0xa5);classIds.clear();entryResults.clear();accessorTrace.clear();compareTrace.clear();events.clear();made=randomRequests=entityAllocations=entityReleases=recordRequests=0;provided=0;
  for(unsigned i=0;i<actorCount;++i){auto* r=recordAt(indexOrders[order][i]);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);
#ifdef _WIN64
   edicts[indexOrders[order][i]]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};
#endif
  }
#ifndef _WIN64
  put<uint32_t>(clockBytes.data(),0x58,uint32_t(uintptr_t(recordBytes.data()+32)));bp.entries={mappedServerAddress(0x103ebfce),0,0,0};bp.observe=setupExit;bp.configure(true);std::memset(owner,0xa5,ownerSpan);reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1041acc0))();reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1041ad20))();reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1041ad40))();reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x1041d0e0))();bp.configure(false);const std::vector<uint8_t> before(image.base,image.base+image.size);bp.entries={uint32_t(recordAllocator),mappedServerAddress(0x1032c2e6),mappedServerAddress(0x10141ff0),mappedServerAddress(0x102495a0)};bp.observe=runtimeBoundary;
#else
  sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);indexedBindings={};timedEvents={};pending=nullptr;require(teamManager.count==0&&timedQueue.count==0&&classnameIndex.groups().empty(),"fresh composed owners");
#endif
  const auto beforeClock=clockBytes;constructing=true;
#ifndef _WIN64
  bp.configure(true);require(reinterpret_cast<uint8_t(__thiscall*)(void*)>(mappedServerAddress(0x1032c6e0))(reinterpret_cast<void*>(mappedServerAddress(0x105eec7c)))==1,"complete actual default load");bp.configure(false);
#else
  require(teamManager.loadDefaults(managerHost,[](int32_t i){require(i>=0,"owned manager return");entryResults.push_back(uint32_t(i));}),"complete owned default load");
#endif
  constructing=false;require(made==4&&entityAllocations==4&&recordRequests==4&&randomRequests==8192&&entryResults==std::vector<uint32_t>({0,1,2,3})&&accessorTrace.size()==7&&clockBytes==beforeClock,"real four-entity creation/returns/accessors/clock");const std::array<uint32_t,3> header{stream,order,profile};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));managerSnapshot(out,0);++caseSnapshots;
#ifdef _WIN64
  require(uintptr_t(&timedQueue)>UINT32_MAX&&uintptr_t(states.data())>UINT32_MAX,"native-width timer owner and states");const auto beforeDue=timedEvents[0].dueTime,beforeInterval=timedEvents[0].interval;const auto beforeFlag=timedEvents[0].network->deferredScheduled;const auto beforeComparisons=compareTrace.size();std::vector<uint8_t> cellsBefore(reinterpret_cast<const uint8_t*>(timedQueue.data),reinterpret_cast<const uint8_t*>(timedQueue.data)+size_t(timedQueue.capacity)*sizeof(void*));bool refused=false;try{timedQueue.clear();}catch(const std::invalid_argument&){refused=true;}require(refused,"active queue clear rejected");refused=false;try{timedQueue.setInterval(timedEvents[0],std::numeric_limits<float>::quiet_NaN(),now,compareObserve);}catch(const std::invalid_argument&){refused=true;}require(refused&&timedQueue.count==4&&timedEvents[0].dueTime==beforeDue&&timedEvents[0].interval==beforeInterval&&timedEvents[0].network->deferredScheduled==beforeFlag&&compareTrace.size()==beforeComparisons&&std::memcmp(timedQueue.data,cellsBefore.data(),cellsBefore.size())==0,"refusal preserves timer state/queue/comparisons");
#endif
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(mappedServerAddress(0x1032c010))(reinterpret_cast<void*>(mappedServerAddress(0x105eec7c)));
#else
  teamManager.clear();
#endif
  managerSnapshot(out,1);++caseSnapshots;
  for(unsigned step=0;step<timerOps.size();++step){const auto [which,interval]=timerOps[step];
#ifndef _WIN64
   bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,float)>(mappedServerAddress(0x102189a0))(entityAt(which)+12,interval);bp.configure(false);
#else
   managerHost.schedule(states[which],interval);
#endif
   managerSnapshot(out,step+2);++caseSnapshots;
  }
  // All events detached, but byte54 remains1. Actual repeated Init uses this
  // historical flag and sets dirty bit instead of calling the engine accessor.
#ifndef _WIN64
  bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,const char*,int32_t)>(mappedServerAddress(0x10234560))(entityAt(0),defaultNames[0],0);bp.configure(false);
#else
  sourceTeamEntityInitializeCandidate(states[0],defaultNames[0],0,managerHost,[](unsigned){});
#endif
  require(accessorTrace.size()==7,"removed event flag still controls local notification");managerSnapshot(out,14);++caseSnapshots;
#ifndef _WIN64
  require(*reinterpret_cast<uint32_t*>(mappedServerAddress(0x10635da0))==0,"queue empty before storage retirement");reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x10433f10))();
#else
  timedQueue.clear();
#endif
  managerSnapshot(out,15);++caseSnapshots;
  for(unsigned i:{2u,0u,3u,1u}){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,void*)>(mappedServerAddress(0x10110430))(owner,entityAt(i));
#else
   classnameIndex.remove(&indexedBindings[i]);
#endif
  }
#ifndef _WIN64
  reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x10432f00))();
#else
  classnameIndex.clear();
#endif
  managerSnapshot(out,16,true);++caseSnapshots;
  for(actor=0;actor<4;++actor){current=entityAt(actor);
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(mappedServerAddress(0x10111760))(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(mappedServerAddress(0x10173400))(current);
#else
   require(sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){}),"owned slot retirement");++entityReleases;
#endif
  }
  require(entityReleases==4,"all distinct retained entity storage released");
#ifndef _WIN64
  require(get<uint32_t>(owner,0x20004)==0&&get<uint32_t>(owner,0x20008)==0&&get<uint32_t>(owner,0x20018)==0&&get<uint32_t>(owner,0x2001c)==0,"real owner empty after removal");for(unsigned i=0;i<4;++i)require(get<uint32_t>(entityAt(i),0x354)==UINT32_MAX&&get<uint32_t>(entityAt(i),0x370)==UINT32_MAX,"real entity handles invalidated before raw release");
#else
  require(logical.activeHead==-1&&logical.activeTail==-1&&logical.globalWords[1]==0&&logical.globalWords[2]==0,"owned owner empty after removal");
#endif
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(mappedServerAddress(0x1038bb10))(reinterpret_cast<void*>(mappedServerAddress(0x10637ed8)));auto expected=before;for(const auto& span:std::array<std::pair<uint32_t,size_t>,4>{{{mappedServerAddress(0x1060eeb8),ownerSpan},{mappedServerAddress(0x10637ed8),0x20},{mappedServerAddress(0x10637ec8),12},{mappedServerAddress(0x1060ee9c),28}}})std::memcpy(expected.data()+span.first-mappedServerAddress(0x10000000),reinterpret_cast<const void*>(uintptr_t(span.first)),span.second);require(std::memcmp(image.base,expected.data(),image.size)==0,"whole server state outside checked owners preserved");image.verify();engineImage.verify();
#else
  pool.clear();
#endif
  guards();++cases;
 }
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(mappedServerAddress(0x1038bbd0))(reinterpret_cast<void*>(mappedServerAddress(0x10637ed8)));reinterpret_cast<void(__cdecl*)()>(mappedServerAddress(0x10436ff0))();indexHistory.close();require(bool(indexHistory),"index metadata close");require(startupCalls.size()==98&&startupCalls[0]==mappedServerAddress(0x10436ff0)&&startupCalls[1]==mappedServerAddress(0x10434090),"registry/pool constructor registrations");for(size_t i=2;i<98;i+=4)require(startupCalls[i]==mappedServerAddress(0x10432ea0)&&startupCalls[i+1]==mappedServerAddress(0x10432ee0)&&startupCalls[i+2]==mappedServerAddress(0x10432f00)&&startupCalls[i+3]==mappedServerAddress(0x10433f10),"composed owner/index/timer registration order");image.verify();engineImage.verify();
#else
 registry.clear();pool.clear();
#endif
 {std::ofstream metadata(std::string(argv[3])+".relocation.local.json");metadata<<"{\"engine_base\":"<<uintptr_t(engineImage.base)<<",\"server_base\":"<<uintptr_t(image.base)<<",\"server_relocations\":"<<image.relocations<<",\"live_before_crt_retirement\":"<<liveCount()<<"}\n";metadata.close();require(bool(metadata),"relocation metadata closed");}require(liveCount()==2,"only separate engine/server CRT owners remain");serverCRT.stop();for(unsigned i=0;i<3;++i)wr<uint32_t>(engineImage.base,0x60d700+4*i,originalEngineBindings[i]);auto finalEngine=engineCRT.stop();require(std::memcmp(finalEngine.data(),engineImage.base,engineImage.size)==0,"whole engine image only accepted CRT changes");require(liveCount()==0,"all retained composed allocations released");guards();out.close();require(bool(out),"output close");std::cout<<"{\"cases\":"<<cases<<",\"snapshots\":"<<caseSnapshots<<",\"teams\":"<<cases*4<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
