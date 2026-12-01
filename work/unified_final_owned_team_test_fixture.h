// TEST ONLY promoted accepted native team support; original functions unchanged.
#include "team_manager_defaults_test_fixture.h"
#include "source_entity_factory_registry_candidate.h"
#include "source_edict_change_accessor_candidate.h"
#include <set>
#ifndef _WIN64
#include "relocated_engine_accessor_test_fixture.h"
#endif
std::array<uint8_t,2050*4+64> accessBytes{};
std::vector<uint32_t> entryResults;
std::vector<std::array<uint32_t,2>> accessorTrace,compareTrace;
constexpr std::array<const char*,4> defaultNames{{"Unassigned","Spectator","Red","Blue"}};
constexpr std::array<uint32_t,4> defaultColors{{0,0,0xff,0xff0000}};
const std::array<std::pair<unsigned,float>,12> timerOps{{{0u,3.0f},{3u,.125f},{1u,-.5f},{2u,1.5f},{0u,.25f},{3u,0.0f},{3u,-0.0f},{1u,0.0f},{3u,.75f},{2u,0.0f},{0u,0.0f},{3u,0.0f}}};
#ifndef _WIN64
uint8_t* engineObject=nullptr;uintptr_t recordAllocator=0;
void setupExit(unsigned slot,CONTEXT& c){require(slot==0,"setup registration slot");const auto p=*reinterpret_cast<uint32_t*>(c.Esp+4);require(p==0x10434090||p==0x10432ea0||p==0x10432ee0||p==0x10432f00||p==0x10433f10||p==0x10436ff0,"declared real registered destructors");startupCalls.push_back(p);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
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
#include "classname_index_inspection_test_fixture.h"

template<class T>void writeVector(std::ofstream& out,const std::vector<T>& values){const uint32_t n=uint32_t(values.size());out.write(reinterpret_cast<const char*>(&n),4);out.write(reinterpret_cast<const char*>(values.data()),std::streamsize(values.size()*sizeof(T)));}
void managerSnapshot(std::ofstream& out,unsigned step,bool indexRetired=false){
 out.write(reinterpret_cast<const char*>(&step),4);snapshot(out,4);indexSnapshot(out,4,indexRetired);
 out.write(reinterpret_cast<const char*>(accessBytes.data()),accessBytes.size());
 uint32_t managerCount,managerCapacity,queueCount,queueCapacity;
 std::vector<uint32_t> managerCells,queueCells;
#ifndef _WIN64
 const auto* m=reinterpret_cast<const uint8_t*>(0x10664438);const auto* q=reinterpret_cast<const uint8_t*>(0x10635d94);managerCount=get<uint32_t>(m,12);managerCapacity=get<uint32_t>(m,4);queueCount=get<uint32_t>(q,12);queueCapacity=get<uint32_t>(q,4);
 for(const auto* h:{m,q}){const auto p=get<uint32_t>(h,0),cap=get<uint32_t>(h,4),count=get<uint32_t>(h,12);require(get<uint32_t>(h,8)==0&&get<uint32_t>(h,16)==p&&count<=cap&&((cap==0)==(p==0)),"original vector controls");if(p)require(live(reinterpret_cast<void*>(p))&&block(reinterpret_cast<void*>(p)).size==size_t(cap)*4,"original vector allocation extent");}
 require(get<uint32_t>(q,20)==0x102495a0,"real queue comparator retained");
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
