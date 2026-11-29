#include "classname_pool_factory_test_fixture.h"
#include "source_team_spawn_fresh_factory_candidate.h"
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
bool constructing=false;uint8_t* current=nullptr;std::map<const char*,uint32_t> classIds;std::vector<uint32_t> startupCalls;
std::vector<std::array<uint32_t,12>> events;
uint8_t* entityAt(size_t i){return arenas[i].data()+64;}
uint8_t* recordAt(uint32_t index){require(index<=2048,"record index");return recordBytes.data()+32+16*index;}
uint32_t entityToken(unsigned i){return 0xe200+i;}
uint32_t recordToken(uint32_t index){return 0xe300+index;}
uint32_t classnameId(const char* p){if(!p)return 0;require(live(p),"classname retained pool storage");auto found=classIds.find(p);if(found!=classIds.end())return found->second;const auto id=uint32_t(classIds.size()+1);classIds.emplace(p,id);return id;}
int __cdecl randomService(int low,int high){require(low==0&&high==32767,"actual serial request");const unsigned i=randomRequests++;return int(stream==0?0:stream==1?32767:(i*17+123)&32767);}
#ifndef _WIN64
uint8_t* owner=reinterpret_cast<uint8_t*>(0x1060eeb8);uint8_t* notifications=reinterpret_cast<uint8_t*>(0x105a0208);
std::array<uintptr_t,24> engineTable{};Allocator engine{engineTable.data()};
void* __fastcall factoryAllocate(void* self,void*,uint32_t size){require(self==&allocator,"storage service owner");if(constructing&&size==0x3c8){++entityAllocations;return current;}return allocate(size);}
void __fastcall factoryRelease(void* self,void*,void* p){require(self==&allocator,"release service owner");for(size_t i=0;i<actorCount;++i)if(p==entityAt(i)){++entityReleases;return;}release(p);}
void* __fastcall createRecord(void* self,void*,int32_t index){require(self==&engine&&index==-1&&constructing&&!provided,"actual engine record request");++recordRequests;return recordAt(indexOrders[order][actor]);}
void startup(unsigned slot,CONTEXT& c){require(slot==0,"startup observer slot");const auto address=*reinterpret_cast<uint32_t*>(c.Esp+4);require(address==0x10434090||address==0x10432ea0||address==0x10432ee0,"declared destructor registration");startupCalls.push_back(address);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
uint32_t indexOf(uint32_t p){if(!p)return UINT32_MAX;const uintptr_t begin=uintptr_t(owner)+4;require(p>=begin&&p<begin+8192*16&&(p-begin)%16==0,"native node pointer range");return uint32_t((p-begin)/16);}
uint32_t tokenFor(uint32_t p){if(!p)return 0;for(unsigned i=0;i<actorCount;++i)if(p==uintptr_t(entityAt(i)))return entityToken(i);throw std::runtime_error("unknown native actor identity");}
void factoryObserver(unsigned stage,CONTEXT& c){require(c.Ecx==uintptr_t(current)+(stage==1?12:0),"actual factory receiver");if(stage==2)require(*reinterpret_cast<uint32_t*>(c.Esp+4)==0,"actual notification false argument");
 const auto* cls=reinterpret_cast<const char*>(get<uint32_t>(current,0x5c));const auto record=get<uint32_t>(current,0x18);const auto pending=*reinterpret_cast<uint32_t*>(0x106065d4);require(!pending||pending==uintptr_t(recordAt(indexOrders[order][actor])),"raw pending record identity");
 uint32_t networkable=0;if(record){require(record==uintptr_t(recordAt(indexOrders[order][actor]))&&get<uint32_t>(reinterpret_cast<const uint8_t*>(record),8)==uintptr_t(current+12),"raw record networkable identity");networkable=actor+1;}
 events.push_back({stage,actor,indexOrders[order][actor],get<uint32_t>(current,0x354),get<uint32_t>(current,0x11c),pending?indexOrders[order][actor]+1:0,networkable,classnameId(cls),*reinterpret_cast<uint16_t*>(0x10637eea),get<uint32_t>(owner,0x20018),get<uint32_t>(owner,0x2001c),get<uint32_t>(owner,0x20014)});c.EFlags|=0x10000;
}
#else
SourceEntityListInitialStateCandidate logical;SourceFreshEntityNotificationCandidate notificationState;
std::array<SourceServerEdictStateCandidate,2050> edicts{};
std::array<SourceTeamSpawnFreshStateCandidate,actorCount> states;
SourceServerEdictStateCandidate* pending=nullptr;size_t poolSize=0;
struct FactoryHost{
 char* allocateString(size_t n){return reinterpret_cast<char*>(::allocate(n));}void releaseString(char* p){release(p);}
 uint8_t* allocate(size_t n){require(constructing&&n==0x3c8,"owned entity allocation");++entityAllocations;return current;}
 SourceServerEdictStateCandidate* createEdict(int32_t index){require(index==-1&&!provided,"owned record allocation request");++recordRequests;return &edicts[indexOrders[order][actor]];}
 uint32_t edictIndex(SourceServerEdictStateCandidate* record){const auto i=record-edicts.data();require(i>=0&&i<=2048,"owned record ordinal");return uint32_t(i);}
};
void ownedObserve(unsigned stage,const SourceTeamSpawnFreshStateCandidate& e,size_t size){const auto index=indexOrders[order][actor];uint32_t networkable=0;if(e.base.network.slot0c){require(e.base.network.slot0c==uintptr_t(&edicts[index])&&edicts[index].networkable==uintptr_t(current+12),"native64 networkable record identity");networkable=actor+1;}
 events.push_back({stage,actor,index,e.base.references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot354)],e.base.entityFlags,pending?index+1:0,networkable,classnameId(e.classname),uint32_t(size),logical.globalWords[1],logical.globalWords[2],logical.globalWords[0]});
}
#endif
std::array<uint8_t,ownerSpan> ownerWire(){std::array<uint8_t,ownerSpan> wire{};
#ifndef _WIN64
 require(get<uint32_t>(owner,0)==0x1047d4d0,"actual global owner class");std::memcpy(wire.data(),owner,wire.size());for(unsigned i=0;i<8192;++i){const size_t at=4+16*i;put(wire.data(),at,tokenFor(get<uint32_t>(owner,at)));put(wire.data(),at+8,indexOf(get<uint32_t>(owner,at+8)));put(wire.data(),at+12,indexOf(get<uint32_t>(owner,at+12)));}for(size_t at=0x20004;at<=0x20010;at+=4)put(wire.data(),at,indexOf(get<uint32_t>(owner,at)));
#else
 wire.fill(0xa5);for(unsigned i=0;i<8192;++i){const auto& s=logical.slots[i];uint32_t token=0;if(s.entity){bool found=false;for(unsigned j=0;j<actorCount;++j)if(s.entity==uintptr_t(entityAt(j))){token=entityToken(j);found=true;break;}require(found,"native64 owner identity");}const size_t at=4+16*i;put(wire.data(),at,token);put(wire.data(),at+4,s.serial);put(wire.data(),at+8,uint32_t(s.previous));put(wire.data(),at+12,uint32_t(s.next));}
 put(wire.data(),0x20004,uint32_t(logical.activeHead));put(wire.data(),0x20008,uint32_t(logical.activeTail));put(wire.data(),0x2000c,uint32_t(logical.freeHead));put(wire.data(),0x20010,uint32_t(logical.freeTail));constexpr std::array<unsigned,8> offsets{0x20014,0x20018,0x2001c,0x20024,0x20028,0x2002c,0x20030,0x20034};for(size_t i=0;i<8;++i)put(wire.data(),offsets[i],logical.globalWords[i]);wire[0x20020]=logical.globalFlag;
#endif
 put<uint32_t>(wire.data(),0,0xe102);return wire;}
void checkNotificationInitialization(){
#ifndef _WIN64
 require(get<uint32_t>(notifications,0)==0x1047d4ec,"static notification interface");for(unsigned i=0;i<8192;++i)require(get<uint16_t>(notifications,4+2*i)==0xffff,"actual notification invalid position initialization");for(size_t at=0x4004;at<notificationSpan;at+=4)require(get<uint32_t>(notifications,at)==0,"actual notification storage initially empty");
#else
 for(auto p:notificationState.positions)require(p==0xffff,"owned invalid notification position");
#endif
}
void snapshot(std::ofstream& out,unsigned done){const auto wire=ownerWire();out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
 for(unsigned i=0;i<done;++i){auto canonical=arenas[i];auto* e=canonical.data()+64;uint32_t classId;const char* actualClassname=nullptr;
#ifndef _WIN64
  const auto* raw=entityAt(i);require(get<uint32_t>(raw,0)==0x10500354&&get<uint32_t>(raw,12)==0x104cff8c&&get<uint32_t>(raw,16)==0x104cff84&&get<uint32_t>(raw,0x14)==uintptr_t(raw)&&get<uint32_t>(raw,0x18)==uintptr_t(recordAt(indexOrders[order][i]))&&get<uint32_t>(raw,0x44)==0x10635d94&&get<uint32_t>(raw,0x50)==uintptr_t(raw+16)&&get<uint32_t>(raw,0x164)==0x1046349c&&get<uint32_t>(raw,0x168)==uintptr_t(raw),"native complete factory identities");actualClassname=reinterpret_cast<const char*>(get<uint32_t>(raw,0x5c));classId=classnameId(actualClassname);
#else
  const auto& s=states[i];require(s.base.network.slot08==uintptr_t(entityAt(i))&&s.base.network.slot0c==uintptr_t(&edicts[indexOrders[order][i]])&&s.base.collisionOwner==uintptr_t(entityAt(i)),"owned complete factory native-width identities");auto copy=s.base;copy.primaryInterface=0xe109;copy.network.primaryInterface=0xe102;copy.network.secondaryInterface=0xe103;copy.network.slot08=entityToken(i);copy.network.slot0c=recordToken(indexOrders[order][i]);copy.network.deferredList=0xe105;copy.network.deferredReceiver=0xe106;copy.collisionInterface=0xe107;copy.collisionOwner=0xe108;encodeReferenceWire(e,copy);actualClassname=s.classname;classId=classnameId(actualClassname);for(unsigned j=0;j<3;++j)put<uint32_t>(e,0x3bc+j*4,s.derivedReferences[j]);e[0x3ac]=s.disabled?1:0;
#endif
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
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);engineTable[0x58/4]=uintptr_t(&createRecord);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockBytes.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},startup};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041d6d0)();bp.configure(false);require(startupCalls==std::vector<uint32_t>{0x10434090},"actual registered pool startup");
#else
 FactoryHost host;SourceClassnamePoolCandidate<FactoryHost> pool(host);require(uintptr_t(entityAt(0))>UINT32_MAX&&uintptr_t(edicts.data())>UINT32_MAX,"actual native64 entity/record bindings");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0,factories=0,totalEvents=0;
 for(factoryMode=0;factoryMode<2;++factoryMode)for(stream=0;stream<3;++stream)for(provided=0;provided<2;++provided)for(order=0;order<2;++order)for(namePattern=0;namePattern<2;++namePattern){
  events.clear();classIds.clear();randomRequests=entityAllocations=entityReleases=recordRequests=0;clockBytes.fill(0xe7);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);for(auto& a:arenas)a.fill(0xa5);
  for(unsigned i=0;i<actorCount;++i){auto* r=recordAt(indexOrders[order][i]);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);
#ifdef _WIN64
   edicts[indexOrders[order][i]]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};
#endif
  }
#ifndef _WIN64
  put<uint32_t>(clockBytes.data(),0x58,uint32_t(uintptr_t(recordBytes.data()+32)));bp.entries={0x103ebfce,0,0,0};bp.observe=startup;bp.configure(true);const size_t priorStartupCount=startupCalls.size();std::memset(owner,0xa5,ownerSpan);reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();reinterpret_cast<void(__cdecl*)()>(0x1041ad20)();bp.configure(false);require(startupCalls.size()==priorStartupCount+2&&startupCalls[priorStartupCount]==0x10432ea0&&startupCalls[priorStartupCount+1]==0x10432ee0,"actual owner and notification registered initialization");
#else
  sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);
#endif
  checkNotificationInitialization();require(randomRequests==8192,"owner actual randomized slots");const auto beforeClock=clockBytes;const std::array<uint32_t,5> header{factoryMode,stream,provided,order,namePattern};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
  std::vector<std::pair<const char*,std::string>> retained;
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);const char* text=names[namePattern][actor];std::vector<char> caller;if(text){caller.assign(text,text+std::strlen(text)+1);text=caller.data();}constructing=true;const size_t eventStart=events.size();
#ifndef _WIN64
   *reinterpret_cast<uint32_t*>(0x106065d4)=provided?uint32_t(uintptr_t(recordAt(indexOrders[order][actor]))):0;const auto beforeArenas=arenas;const std::vector<uint8_t> before(image.base,image.base+image.size);std::array<uint8_t,notificationSpan> beforeNotifications{};std::memcpy(beforeNotifications.data(),notifications,notificationSpan);
   bp.entries={0x100b7ed0,0x10218a70,0x100cd1a0,0x100cd200};bp.observe=factoryObserver;bp.configure(true);
   if(factoryMode==0)require(reinterpret_cast<void*(__cdecl*)(uint32_t,const char*)>(0x102e9fb0)(0,text)==current,"complete actual derived factory result");
   else {uint32_t unusedFactory=0;require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x102ea5a0)(&unusedFactory,text)==current+12,"complete actual networkable factory wrapper result");}bp.configure(false);
   auto expectedImage=before;const uint32_t oldGuard=get<uint32_t>(before.data(),0x637ed0),newGuard=*reinterpret_cast<uint32_t*>(0x10637ed0);if(oldGuard!=newGuard){require(oldGuard==0&&newGuard==1&&get<uint32_t>(reinterpret_cast<const uint8_t*>(0x10637ec8),0)==UINT32_MAX&&get<uint32_t>(reinterpret_cast<const uint8_t*>(0x10637ec8),4)==0x1ffff,"authenticated lazy empty-node marker");put<uint32_t>(expectedImage.data(),0x637ec8,UINT32_MAX);put<uint32_t>(expectedImage.data(),0x637ecc,0x1ffff);put<uint32_t>(expectedImage.data(),0x637ed0,1);}for(const auto& allowed:std::array<std::pair<uint32_t,size_t>,3>{{{0x1060eeb8,ownerSpan},{0x10637ed8,0x20},{0x106065d4,4}}})std::memcpy(expectedImage.data()+allowed.first-0x10000000,reinterpret_cast<const void*>(allowed.first),allowed.second);if(std::memcmp(image.base,expectedImage.data(),image.size)!=0){unsigned shown=0;for(size_t j=0;j<image.size&&shown<16;++j)if(image.base[j]!=expectedImage[j]){std::cerr<<"UNDECLARED_IMAGE_WRITE va="<<std::hex<<(0x10000000+j)<<" before="<<unsigned(expectedImage[j])<<" after="<<unsigned(image.base[j])<<std::dec<<" actor="<<actor<<" mode="<<factoryMode<<"\n";++shown;}throw std::runtime_error("factory changed undeclared image state");}require(std::memcmp(beforeNotifications.data(),notifications,notificationSpan)==0,"fresh real notification state changed");for(unsigned i=0;i<actorCount;++i)for(size_t j=0;j<arenas[i].size();++j)if(i!=actor||j<64||j>=64+0x3c8)require(arenas[i][j]==beforeArenas[i][j],"factory changed other entity/neighbor bytes");
   const auto* cls=reinterpret_cast<const char*>(get<uint32_t>(current,0x5c));require(*reinterpret_cast<uint32_t*>(0x106065d4)==0,"actual pending record consumed and cleared");
#else
   pending=provided?&edicts[indexOrders[order][actor]]:nullptr;const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};states[actor]=sourceTeamSpawnFreshFactoryCandidate(host,pool,logical,notificationState,binding,0x10000e109ull,uintptr_t(current+12),120,text,pending,[&](unsigned stage,const auto& state){ownedObserve(stage,state,pool.size());});const auto* cls=states[actor].classname;require(!pending,"owned pending record consumed");
#endif
   constructing=false;require(events.size()==eventStart+4,"all complete factory notification entries observed");if(cls){require(cls!=text&&live(cls),"factory classname owns separate stable storage");retained.push_back({cls,cls});}std::fill(caller.begin(),caller.end(),'!');for(const auto& old:retained)require(live(old.first)&&std::strcmp(old.first,old.second.c_str())==0,"factory caller mutation changed owned classname");require(clockBytes==beforeClock,"factory changed clock");guards();
   out.write(reinterpret_cast<const char*>(events.data()+eventStart),4*sizeof(events[0]));snapshot(out,actor+1);++factories;
  }
  require(entityAllocations==actorCount&&recordRequests==(provided?0:actorCount),"actual storage/record service counts");
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   require(sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){}),"owned retirement before storage release");++entityReleases;
#endif
  }
  require(entityReleases==entityAllocations,"entity provider storage balanced after real retirement");
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(liveCount()==1,"only native pool tree retained between epochs");
#else
  pool.clear();require(liveCount()==0,"owned pool string cleanup");
#endif
  for(const auto& old:retained)require(!live(old.first),"retired factory classname not released");guards();totalEvents+=unsigned(events.size());++cases;
 }
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x1038bbd0)(reinterpret_cast<void*>(0x10637ed8));image.verify();
#else
 pool.clear();
#endif
 require(liveCount()==0,"pool/provider allocation cleanup");guards();out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"factories\":"<<factories<<",\"observations\":"<<totalEvents<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
