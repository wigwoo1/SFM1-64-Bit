// TEST ONLY adapter of accepted team fixture: server identities resolve through the authenticated relocation mapping.
#pragma once
// Full defaults composition fixture; accepted indexed-creation fixture stays frozen.
#include "classname_pool_factory_test_fixture.h"
#include "source_team_entity_fresh_factory_candidate.h"
#include "source_entity_classname_index_candidate.h"
#include "source_team_manager_defaults_candidate.h"
#include "source_entity_list_retirement_candidate.h"
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
#include "base_entity_reference_wire_fixture.h"
constexpr size_t actorCount=5,ownerSpan=0x20038,notificationSpan=0x4018;
constexpr std::array<std::array<uint32_t,actorCount>,2> indexOrders{{{{0,2048,1,1024,17}},{{2048,17,1024,1,0}}}};
constexpr std::array<std::array<const char*,actorCount>,2> names{{{{nullptr,"","info_player_teamspawn","INFO_PLAYER_TEAMSPAWN","custom_spawn"}},{{"custom_spawn","CUSTOM_SPAWN","info_player_teamspawn",nullptr,""}}}};
alignas(16) std::array<std::array<uint8_t,0x500>,actorCount> arenas{};
alignas(16) std::array<uint8_t,2050*16+64> recordBytes{};
std::array<uint8_t,0x80> clockBytes{};
unsigned actor=0,order=0,stream=0,provided=0,namePattern=0,factoryMode=0,randomRequests=0,entityAllocations=0,entityReleases=0,recordRequests=0;
unsigned made=0;
bool constructing=false;uint8_t* current=nullptr;std::map<const char*,uint32_t> classIds;std::vector<uint32_t> startupCalls;
std::vector<std::array<uint32_t,12>> events;
uint8_t* entityAt(size_t i){return arenas[i].data()+64;}
uint8_t* recordAt(uint32_t index){require(index<=2048,"record index");return recordBytes.data()+32+16*index;}
uint32_t entityToken(unsigned i){return 0xe200+i;}
uint32_t recordToken(uint32_t index){return 0xe300+index;}
uint32_t classnameId(const char* p){if(!p)return 0;require(live(p),"classname retained pool storage");auto found=classIds.find(p);if(found!=classIds.end())return found->second;const auto id=uint32_t(classIds.size()+1);classIds.emplace(p,id);return id;}
int __cdecl randomService(int low,int high){require(low==0&&high==32767,"actual serial request");const unsigned i=randomRequests++;return int(stream==0?0:stream==1?32767:(i*17+123)&32767);}
#ifndef _WIN64
uint8_t* owner=nullptr;uint8_t* notifications=nullptr;
std::array<uintptr_t,24> engineTable{};Allocator engine{engineTable.data()};
void* __fastcall factoryAllocate(void* self,void*,uint32_t size){require(self==&allocator,"storage service owner");if(constructing&&size==0x42c){require(made<4,"distinct manager entity storage requests");actor=made++;current=entityAt(actor);++entityAllocations;return current;}return allocate(size);}
void __fastcall factoryRelease(void* self,void*,void* p){require(self==&allocator,"release service owner");for(size_t i=0;i<actorCount;++i)if(p==entityAt(i)){++entityReleases;return;}release(p);}
void* __fastcall createRecord(void* self,void*,int32_t index){require(self==&engine&&index==(provided?int32_t(indexOrders[order][actor]):-1)&&constructing,"actual engine record request");++recordRequests;return recordAt(indexOrders[order][actor]);}
void startup(unsigned slot,CONTEXT& c){require(slot==0,"startup observer slot");const auto address=*reinterpret_cast<uint32_t*>(c.Esp+4);require(address==mappedServerAddress(0x10434090)||address==mappedServerAddress(0x10432ea0)||address==mappedServerAddress(0x10432ee0),"declared destructor registration");startupCalls.push_back(address);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
uint32_t indexOf(uint32_t p){if(!p)return UINT32_MAX;const uintptr_t begin=uintptr_t(owner)+4;require(p>=begin&&p<begin+8192*16&&(p-begin)%16==0,"native node pointer range");return uint32_t((p-begin)/16);}
uint32_t tokenFor(uint32_t p){if(!p)return 0;for(unsigned i=0;i<actorCount;++i)if(p==uintptr_t(entityAt(i)))return entityToken(i);throw std::runtime_error("unknown native actor identity");}
void factoryObserver(unsigned stage,CONTEXT& c){require(c.Ecx==uintptr_t(current)+(stage==1?12:0),"actual factory receiver");if(stage==2)require(*reinterpret_cast<uint32_t*>(c.Esp+4)==0,"actual notification false argument");
 const auto* cls=reinterpret_cast<const char*>(get<uint32_t>(current,0x5c));const auto record=get<uint32_t>(current,0x18);const auto pending=*reinterpret_cast<uint32_t*>(mappedServerAddress(0x106065d4));require(!pending||pending==uintptr_t(recordAt(indexOrders[order][actor])),"raw pending record identity");
 uint32_t networkable=0;if(record){require(record==uintptr_t(recordAt(indexOrders[order][actor]))&&get<uint32_t>(reinterpret_cast<const uint8_t*>(record),8)==uintptr_t(current+12),"raw record networkable identity");networkable=actor+1;}
 events.push_back({stage,actor,indexOrders[order][actor],get<uint32_t>(current,0x354),get<uint32_t>(current,0x11c),pending?indexOrders[order][actor]+1:0,networkable,classnameId(cls),*reinterpret_cast<uint16_t*>(mappedServerAddress(0x10637eea)),get<uint32_t>(owner,0x20018),get<uint32_t>(owner,0x2001c),get<uint32_t>(owner,0x20014)});c.EFlags|=0x10000;
}
#else
SourceEntityListInitialStateCandidate logical;SourceFreshEntityNotificationCandidate notificationState;
std::array<SourceServerEdictStateCandidate,2050> edicts{};
std::array<SourceTeamEntityFreshFactoryStateCandidate,actorCount> states;
std::array<SourceEntityClassnameIndexBindingCandidate,actorCount> indexedBindings{};
std::array<SourceNetworkTimedEventCandidate,actorCount> timedEvents{};
SourceServerEdictStateCandidate* pending=nullptr;size_t poolSize=0;
struct FactoryHost{
 char* allocateString(size_t n){return reinterpret_cast<char*>(::allocate(n));}void releaseString(char* p){release(p);}
 uint8_t* allocate(size_t n){require(constructing&&n==0x42c&&made<4,"owned distinct entity allocation");actor=made++;current=entityAt(actor);++entityAllocations;return current;}
 SourceServerEdictStateCandidate* createSpecifiedEdict(int32_t index){require(provided&&index==int32_t(indexOrders[order][actor]),"owned explicit record request");++recordRequests;return &edicts[uint32_t(index)];}
 SourceServerEdictStateCandidate* createEdict(int32_t index){require(index==-1&&!provided,"owned record allocation request");++recordRequests;return &edicts[indexOrders[order][actor]];}
 uint32_t edictIndex(SourceServerEdictStateCandidate* record){const auto i=record-edicts.data();require(i>=0&&i<=2048,"owned record ordinal");return uint32_t(i);}
};
void ownedObserve(unsigned stage,const SourceTeamEntityFreshFactoryStateCandidate& e,size_t size){const auto index=indexOrders[order][actor];uint32_t networkable=0;if(e.base.network.slot0c){require(e.base.network.slot0c==uintptr_t(&edicts[index])&&edicts[index].networkable==uintptr_t(current+12),"native64 networkable record identity");networkable=actor+1;}
 events.push_back({stage,actor,index,e.base.references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot354)],e.base.entityFlags,pending?index+1:0,networkable,classnameId(e.classname),uint32_t(size),logical.globalWords[1],logical.globalWords[2],logical.globalWords[0]});
}
#endif
std::array<uint8_t,ownerSpan> ownerWire(){std::array<uint8_t,ownerSpan> wire{};
#ifndef _WIN64
 require(get<uint32_t>(owner,0)==mappedServerAddress(0x1047d4d0),"actual global owner class");std::memcpy(wire.data(),owner,wire.size());for(unsigned i=0;i<8192;++i){const size_t at=4+16*i;put(wire.data(),at,tokenFor(get<uint32_t>(owner,at)));put(wire.data(),at+8,indexOf(get<uint32_t>(owner,at+8)));put(wire.data(),at+12,indexOf(get<uint32_t>(owner,at+12)));}for(size_t at=0x20004;at<=0x20010;at+=4)put(wire.data(),at,indexOf(get<uint32_t>(owner,at)));
#else
 wire.fill(0xa5);for(unsigned i=0;i<8192;++i){const auto& s=logical.slots[i];uint32_t token=0;if(s.entity){bool found=false;for(unsigned j=0;j<actorCount;++j)if(s.entity==uintptr_t(entityAt(j))){token=entityToken(j);found=true;break;}require(found,"native64 owner identity");}const size_t at=4+16*i;put(wire.data(),at,token);put(wire.data(),at+4,s.serial);put(wire.data(),at+8,uint32_t(s.previous));put(wire.data(),at+12,uint32_t(s.next));}
 put(wire.data(),0x20004,uint32_t(logical.activeHead));put(wire.data(),0x20008,uint32_t(logical.activeTail));put(wire.data(),0x2000c,uint32_t(logical.freeHead));put(wire.data(),0x20010,uint32_t(logical.freeTail));constexpr std::array<unsigned,8> offsets{0x20014,0x20018,0x2001c,0x20024,0x20028,0x2002c,0x20030,0x20034};for(size_t i=0;i<8;++i)put(wire.data(),offsets[i],logical.globalWords[i]);wire[0x20020]=logical.globalFlag;
#endif
 put<uint32_t>(wire.data(),0,0xe102);return wire;}
void checkNotificationInitialization(){
#ifndef _WIN64
 require(get<uint32_t>(notifications,0)==mappedServerAddress(0x1047d4ec),"static notification interface");for(unsigned i=0;i<8192;++i)require(get<uint16_t>(notifications,4+2*i)==0xffff,"actual notification invalid position initialization");for(size_t at=0x4004;at<notificationSpan;at+=4)require(get<uint32_t>(notifications,at)==0,"actual notification storage initially empty");
#else
 for(auto p:notificationState.positions)require(p==0xffff,"owned invalid notification position");
#endif
}
void snapshot(std::ofstream& out,unsigned done){const auto wire=ownerWire();out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
 for(unsigned i=0;i<done;++i){auto canonical=arenas[i];auto* e=canonical.data()+64;uint32_t classId;const char* actualClassname=nullptr;
#ifndef _WIN64
  const auto* raw=entityAt(i);require(get<uint32_t>(raw,0)==mappedServerAddress(0x1051291c)&&get<uint32_t>(raw,12)==mappedServerAddress(0x104cff8c)&&get<uint32_t>(raw,16)==mappedServerAddress(0x104cff84)&&get<uint32_t>(raw,0x14)==uintptr_t(raw)&&get<uint32_t>(raw,0x18)==uintptr_t(recordAt(indexOrders[order][i]))&&get<uint32_t>(raw,0x44)==mappedServerAddress(0x10635d94)&&get<uint32_t>(raw,0x50)==uintptr_t(raw+16)&&get<uint32_t>(raw,0x164)==mappedServerAddress(0x1046349c)&&get<uint32_t>(raw,0x168)==uintptr_t(raw),"native complete factory identities");actualClassname=reinterpret_cast<const char*>(get<uint32_t>(raw,0x5c));classId=classnameId(actualClassname);
#else
  const auto& s=states[i];require(s.base.network.slot08==uintptr_t(entityAt(i))&&s.base.network.slot0c==uintptr_t(&edicts[indexOrders[order][i]])&&s.base.collisionOwner==uintptr_t(entityAt(i)),"owned complete factory native-width identities");auto copy=s.base;copy.primaryInterface=0xe109;copy.network.primaryInterface=0xe102;copy.network.secondaryInterface=0xe103;copy.network.slot08=entityToken(i);copy.network.slot0c=recordToken(indexOrders[order][i]);copy.network.deferredList=0xe105;copy.network.deferredReceiver=0xe106;copy.collisionInterface=0xe107;copy.collisionOwner=0xe108;encodeReferenceWire(e,copy);actualClassname=s.classname;classId=classnameId(actualClassname);for(const auto& v:s.vectors)require(!v.data&&!v.cache&&!v.capacity&&!v.grow&&!v.count,"fresh team vectors");std::memcpy(e+0x3d4,s.name.data(),32);for(const auto& field:std::array<std::pair<size_t,uint32_t>,9>{{{0x3f4,s.slot3f4},{0x3f8,s.slot3f8},{0x3fc,s.slot3fc},{0x400,s.slot400},{0x404,uint32_t(s.index)},{0x408,s.color},{0x420,s.slot420},{0x424,s.slot424},{0x428,s.reference428}}})put(e,field.first,field.second);put<float>(e,0x48,timedEvents[i].dueTime);put<float>(e,0x4c,timedEvents[i].interval);
#endif
  uint32_t groupWire=UINT32_MAX,previousWire=0,nextWire=0;
#ifndef _WIN64
  const auto rawGroup=get<uint32_t>(entityAt(i),0x370);if(rawGroup!=UINT32_MAX)groupWire=0xe600+classId;previousWire=tokenFor(get<uint32_t>(entityAt(i),0x374));nextWire=tokenFor(get<uint32_t>(entityAt(i),0x378));
#else
  const auto& indexed=indexedBindings[i];const auto rawGroup=s.base.references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot370)];if(rawGroup!=UINT32_MAX){require(rawGroup+1==classId,"owned group ordinal");groupWire=0xe600+classId;}
  for(unsigned j=0;j<actorCount;++j){if(indexed.previous==&indexedBindings[j])previousWire=entityToken(j);if(indexed.next==&indexedBindings[j])nextWire=entityToken(j);}require(!indexed.previous||previousWire,"owned previous identity");require(!indexed.next||nextWire,"owned next identity");
#endif
  put<uint32_t>(e,0x370,groupWire);put<uint32_t>(e,0x374,previousWire);put<uint32_t>(e,0x378,nextWire);
  for(const auto& field:std::array<std::pair<unsigned,uint32_t>,10>{{{0,0xe109},{12,0xe102},{16,0xe103},{0x14,entityToken(i)},{0x18,recordToken(indexOrders[order][i])},{0x44,0xe105},{0x50,0xe106},{0x164,0xe107},{0x168,0xe108},{0x5c,classId?0xe400+classId:0}}})put(e,field.first,field.second);
  out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());const uint32_t length=actualClassname?uint32_t(std::strlen(actualClassname)):UINT32_MAX;out.write(reinterpret_cast<const char*>(&length),4);if(actualClassname)out.write(actualClassname,length);
 }
 auto records=recordBytes;
 for(unsigned i=0;i<done;++i){auto* r=records.data()+32+16*indexOrders[order][i];
#ifndef _WIN64
  require(get<uint32_t>(r,8)==uintptr_t(entityAt(i)+12)&&get<uint32_t>(r,12)==uintptr_t(entityAt(i)),"raw complete record bindings");
#else
  const auto& rState=edicts[indexOrders[order][i]];require(rState.networkable==uintptr_t(entityAt(i)+12)&&rState.unknownOwner==uintptr_t(entityAt(i)),"native64 record bindings");put(r,0,rState.flags);put(r,4,rState.serial);
#endif
  put<uint32_t>(r,8,0xe500+i);put<uint32_t>(r,12,entityToken(i));
 }
 out.write(reinterpret_cast<const char*>(records.data()),records.size());checkNotificationInitialization();require(bool(out),"snapshot output");
}
