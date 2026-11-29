#include "team_spawn_change_accessor_test_fixture.h"
#include "source_edict_change_accessor_candidate.h"
#include "source_entity_change_team_candidate.h"
#ifndef _WIN64
#include "relocated_engine_accessor_test_fixture.h"
#endif
constexpr std::array<int32_t,10> teamRequests{0,2,2,0,-1,32767,INT32_MIN,INT32_MAX,0,0};
alignas(16) std::array<uint8_t,2050*4+64> accessBytes{};
unsigned transition=0;int32_t requestedTeam=0;
std::vector<std::array<uint32_t,8>> changeEvents;
uint8_t* accessorAt(uint32_t index){return accessBytes.data()+32+4*index;}
void changeEvent(unsigned stage){const auto index=indexOrders[order][actor];
#ifndef _WIN64
 const auto oldTeam=get<uint32_t>(current,0x1ec),flags=get<uint32_t>(recordAt(index),0);
#else
 const auto oldTeam=uint32_t(states[actor].base.activeTeam),flags=edicts[index].flags;
#endif
 changeEvents.push_back({stage,actor,index,oldTeam,uint32_t(requestedTeam),flags,get<uint16_t>(accessorAt(index),0),get<uint16_t>(accessorAt(index),2)});
}
#ifndef _WIN64
uint8_t* engineBase=nullptr;
void changeObserver(unsigned stage,CONTEXT& c){const auto record=uintptr_t(recordAt(indexOrders[order][actor]));
 if(stage==0)require(c.Ecx==record,"actual server accessor receiver");
 else {require(*reinterpret_cast<uint32_t*>(c.Esp+4)==record,"actual engine/index record argument");if(stage==1)require(c.Ecx==uintptr_t(engineBase+0x402a1c),"actual engine accessor interface receiver");}
 changeEvent(stage);c.EFlags|=0x10000;
}
#else
std::array<SourceEdictChangeAccessorCandidate,2050> ownedAccessors;
struct ChangeHost{
 FactoryHost& host;
 int32_t team(){return states[actor].base.activeTeam;}uint8_t localNetworkFlag(){return states[actor].base.network.deferredScheduled;}
 bool hasEdict(){return states[actor].base.network.slot0c!=0;}void markLocalNetworkDirty(){states[actor].base.network.flags4c|=1;}
 void markEdictChanged(uint32_t flags){edicts[indexOrders[order][actor]].flags|=flags;}
 void resetChangeAccessor(){for(unsigned stage=0;stage<3;++stage)changeEvent(stage);auto* record=reinterpret_cast<SourceServerEdictStateCandidate*>(states[actor].base.network.slot0c);const auto index=host.edictIndex(record);sourceEdictChangeAccessorCandidate(ownedAccessors.data(),2049,index).word2=0;}
 void setTeam(int32_t team){states[actor].base.activeTeam=team;}
};
#endif
int main(int argc,char** argv){try{
 require(argc==4,"server or -, engine or -, output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);factoryMode=1;namePattern=0;
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);engineTable[0x58/4]=uintptr_t(&createRecord);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockBytes.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},startup};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041d6d0)();bp.configure(false);
 RelocatedEngineAccessorTestFixture realEngine(argv[2]);engineBase=realEngine.base;realEngine.bind(recordBytes.data()+32,accessBytes.data()+32,2049);
#else
 FactoryHost host;SourceClassnamePoolCandidate<FactoryHost> pool(host);ChangeHost changeHost{host};require(uintptr_t(entityAt(0))>UINT32_MAX&&uintptr_t(edicts.data())>UINT32_MAX&&uintptr_t(ownedAccessors.data())>UINT32_MAX,"native64 entity/record/accessor storage above4GiB");
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output");unsigned cases=0,calls=0,notificationsCount=0;
 for(stream=0;stream<3;++stream)for(provided=0;provided<2;++provided)for(order=0;order<2;++order){
  classIds.clear();events.clear();randomRequests=entityAllocations=entityReleases=recordRequests=0;clockBytes.fill(0xe7);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);accessBytes.fill(0xd7);for(auto& a:arenas)a.fill(0xa5);
#ifdef _WIN64
  ownedAccessors.fill({0xd7d7,0xd7d7});
#endif
  for(unsigned i=0;i<actorCount;++i){auto* r=recordAt(indexOrders[order][i]);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);
#ifdef _WIN64
   edicts[indexOrders[order][i]]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};
#endif
  }
#ifndef _WIN64
  *reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));put<uint32_t>(clockBytes.data(),0x58,uint32_t(uintptr_t(recordBytes.data()+32)));std::memset(owner,0xa5,ownerSpan);bp.entries={0x103ebfce,0,0,0};bp.observe=startup;bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();reinterpret_cast<void(__cdecl*)()>(0x1041ad20)();bp.configure(false);
#else
  sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);
#endif
  checkNotificationInitialization();require(randomRequests==8192,"fresh actual initialized owner");
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);constructing=true;const auto* text=names[0][actor];
#ifndef _WIN64
   *reinterpret_cast<uint32_t*>(0x106065d4)=provided?uint32_t(uintptr_t(recordAt(indexOrders[order][actor]))):0;uint32_t unused=0;require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x102ea5a0)(&unused,text)==current+12,"actual complete constructed spawn factory");
#else
   pending=provided?&edicts[indexOrders[order][actor]]:nullptr;const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};states[actor]=sourceTeamSpawnFreshFactoryCandidate(host,pool,logical,notificationState,binding,0x10000e109ull,uintptr_t(current+12),120,text,pending,[](unsigned,const auto&){});
#endif
   constructing=false;
  }
  const std::array<uint32_t,3> batch{stream,provided,order};out.write(reinterpret_cast<const char*>(batch.data()),sizeof(batch));
#ifndef _WIN64
  *reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(engineBase+0x402a1c));const std::vector<uint8_t> serverBefore(image.base,image.base+image.size);require(*reinterpret_cast<uint32_t*>(0x10500354+0x17c)==0x100c11c0,"actual derived ChangeTeam dispatch");
  bp.entries={0x10141ff0,uint32_t(uintptr_t(engineBase+0x12ada0)),uint32_t(uintptr_t(engineBase+0x1b17c0)),0};bp.observe=changeObserver;
#endif
  const auto beforeClock=clockBytes;
  for(actor=0;actor<actorCount;++actor)for(transition=0;transition<teamRequests.size();++transition){current=entityAt(actor);requestedTeam=teamRequests[transition];changeEvents.clear();const auto index=indexOrders[order][actor];put<uint16_t>(accessorAt(index),2,uint16_t(0x5100+transition));const auto beforeAccess=accessBytes;
#ifdef _WIN64
   ownedAccessors[index].word2=uint16_t(0x5100+transition);
#endif
#ifndef _WIN64
   const auto beforeEntities=arenas;const auto beforeRecords=recordBytes;const auto oldTeam=get<int32_t>(current,0x1ec);bp.configure(true);auto** methods=reinterpret_cast<void***>(current);reinterpret_cast<void(__thiscall*)(void*,int32_t)>((*methods)[0x17c/4])(current,requestedTeam);bp.configure(false);
   for(unsigned i=0;i<actorCount;++i)for(size_t j=0;j<arenas[i].size();++j)if(i!=actor||j<64+0x1ec||j>=64+0x1f0)require(arenas[i][j]==beforeEntities[i][j],"team transfer changed unrelated entity bytes");for(size_t j=0;j<recordBytes.size();++j)if(j<32+16*index||j>=36+16*index)require(recordBytes[j]==beforeRecords[j],"team transfer changed unrelated record bytes");require(get<int32_t>(current,0x1ec)==requestedTeam,"actual team assignment");
#else
   const auto oldTeam=states[actor].base.activeTeam;sourceEntityChangeTeamCandidate(changeHost,requestedTeam);for(size_t j=0;j<ownedAccessors.size();++j){put<uint16_t>(accessBytes.data()+32+4*j,0,ownedAccessors[j].word0);put<uint16_t>(accessBytes.data()+32+4*j,2,ownedAccessors[j].word2);}require(states[actor].base.activeTeam==requestedTeam,"owned team assignment");
#endif
   const bool changed=oldTeam!=requestedTeam;require(changeEvents.size()==(changed?3u:0u),"actual server/engine/index calls only for changed team");for(size_t j=0;j<accessBytes.size();++j)if(j<34+4*index||j>=36+4*index)require(accessBytes[j]==beforeAccess[j],"accessor/neighbor bytes changed");require(get<uint16_t>(accessorAt(index),0)==0xd7d7&&get<uint16_t>(accessorAt(index),2)==(changed?0:uint16_t(0x5100+transition)),"real indexed accessor upper-word reset and lower-word preservation");require(clockBytes==beforeClock,"team transfer changed clock");
   const std::array<uint32_t,5> header{actor,transition,index,uint32_t(requestedTeam),uint32_t(changeEvents.size())};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));out.write(reinterpret_cast<const char*>(changeEvents.data()),std::streamsize(changeEvents.size()*sizeof(changeEvents[0])));snapshot(out,5);out.write(reinterpret_cast<const char*>(accessBytes.data()),accessBytes.size());require(bool(out),"output write");++calls;notificationsCount+=changed;
  }
#ifndef _WIN64
  require(std::memcmp(image.base,serverBefore.data(),image.size)==0,"team transfer changed server image");realEngine.verify();*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));
#endif
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){});++entityReleases;
#endif
  }
  require(entityAllocations==5&&entityReleases==5&&recordRequests==(provided?0u:5u),"constructed entity storage/record service counts");
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(liveCount()==1,"native pool retains only node storage");
#else
  pool.clear();require(liveCount()==0,"owned pool string cleanup");
#endif
  guards();++cases;
 }
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x1038bbd0)(reinterpret_cast<void*>(0x10637ed8));image.verify();realEngine.verify();
#endif
 require(liveCount()==0,"provider storage cleanup");guards();out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"team_calls\":"<<calls<<",\"notifications\":"<<notificationsCount<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
