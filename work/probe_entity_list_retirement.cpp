// Reuse the authenticated registration fixture without editing its accepted gate.
#include "entity_registration_lifecycle_test_fixture.h"
#include "source_entity_list_retirement_candidate.h"
#include "source_server_owner_handle_candidate.h"
constexpr std::array<std::array<unsigned,count>,3> removalOrders{{{{0,1,2,3,4}},{{4,3,2,1,0}},{{2,0,4,1,3}}}};
unsigned phase=0,operation=0,target=0;uint32_t targetIndex=0,argument=0;
std::array<uint32_t,count> originalHandles{},reusedHandles{},indices{};
std::vector<std::array<uint32_t,18>> retirementEvents;
#ifndef _WIN64
LONG WINAPI reportProbeFault(EXCEPTION_POINTERS* p){std::cerr<<"PRIVATE_PROBE_FAULT code="<<std::hex<<p->ExceptionRecord->ExceptionCode<<" eip="<<p->ContextRecord->Eip<<std::dec<<" mode="<<mode<<" stream="<<stream<<" phase="<<phase<<" op="<<operation<<" index="<<targetIndex<<'\n';return EXCEPTION_EXECUTE_HANDLER;}
#endif
uint32_t tokenFor(uintptr_t p){if(!p)return 0;for(size_t i=0;i<count;++i)if(p==uintptr_t(entityAt(i)))return entityToken(i);throw std::runtime_error("unknown live slot identity");}
void recordEvent(unsigned stage,uint32_t value){
#ifndef _WIN64
 const size_t at=4+16*targetIndex;retirementEvents.push_back({stage,phase,operation,target,targetIndex,value,get<uint32_t>(owner,at+4),tokenFor(get<uint32_t>(owner,at)),get<uint32_t>(current,0x354),attached[target]?get<uint32_t>(recordAt(target),4):UINT32_MAX,indexOf(get<uint32_t>(owner,0x20004)),indexOf(get<uint32_t>(owner,0x20008)),indexOf(get<uint32_t>(owner,0x2000c)),indexOf(get<uint32_t>(owner,0x20010)),get<uint32_t>(owner,0x20014),get<uint32_t>(owner,0x20018),get<uint32_t>(owner,0x2001c),get<uint32_t>(current,0x40)});
#else
 const auto& s=logical.slots[targetIndex];const auto& e=entities[target];retirementEvents.push_back({stage,phase,operation,target,targetIndex,value,s.serial,tokenFor(s.entity),e.references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot354)],attached[target]?edicts[target].serial:UINT32_MAX,uint32_t(logical.activeHead),uint32_t(logical.activeTail),uint32_t(logical.freeHead),uint32_t(logical.freeTail),logical.globalWords[0],logical.globalWords[1],logical.globalWords[2],e.network.referenceHandle});
#endif
}
void ownedObserver(unsigned stage){recordEvent(stage,phase==1?(stage==1||stage==2?output:UINT32_MAX):(stage==1?argument:UINT32_MAX));}
#ifndef _WIN64
void retirementObserver(unsigned slot,CONTEXT& c){uint32_t value=UINT32_MAX;
 const bool setter=phase==1?slot==1:slot==0;const bool callback=phase==1?slot==2:slot==1;const bool link=phase==1?slot==0:slot==3;
 if(setter){require(c.Ecx==uintptr_t(current),"actual setter receiver");value=**reinterpret_cast<uint32_t**>(c.Esp+4);require(value==(phase==1?output:UINT32_MAX),"actual setter supplied handle");}
 else if(callback){require(c.Ecx==uintptr_t(owner)&&*reinterpret_cast<uint32_t*>(c.Esp+4)==uintptr_t(current),"actual owner callback receiver/entity");value=*reinterpret_cast<uint32_t*>(c.Esp+8);require(value==(phase==1?output:argument),"callback packed handle argument");}
 else if(link){require(c.Ecx==uintptr_t(owner)+(phase==1?0x20004:0x2000c)&&*reinterpret_cast<uint32_t*>(c.Esp+4)==uintptr_t(owner)+4+16*targetIndex,"actual active/free append receiver/node");}
 else require(mode&&c.Ecx==uintptr_t(current),"actual identity getter");
 recordEvent(slot,value);c.EFlags|=0x10000;
}
#endif
void encodeOwned(){
#ifdef _WIN64
 for(size_t i=0;i<count;++i){const auto& raw=entities[i];require(raw.network.slot08==uintptr_t(entityAt(i))&&raw.network.slot0c==(attached[i]?uintptr_t(&edicts[i]):0)&&raw.collisionOwner==uintptr_t(entityAt(i)),"native64 entity and record identity");
  auto e=raw;e.primaryInterface=0xe101;e.network.primaryInterface=0xe102;e.network.secondaryInterface=0xe103;e.network.slot08=entityToken(i);e.network.slot0c=attached[i]?recordToken(i):0;e.network.deferredList=0xe105;e.network.deferredReceiver=0xe106;e.collisionInterface=0xe107;e.collisionOwner=0xe108;encodeReferenceWire(entityAt(i),e);
  if(attached[i]){require(edicts[i].unknownOwner==uintptr_t(entityAt(i)),"native64 attached owner");put<uint32_t>(recordAt(i),0,edicts[i].flags);put<uint32_t>(recordAt(i),4,edicts[i].serial);put<uint32_t>(recordAt(i),12,entityToken(i));}
 }
#endif
}
uint32_t resolve(uint32_t handle){
#ifndef _WIN64
 std::array<uint8_t,0x1d0> holder;holder.fill(0xd7);put(holder.data(),0x1c0,handle);const auto before=holder;
 const auto result=uintptr_t(reinterpret_cast<void*(__thiscall*)(void*)>(0x10010090)(holder.data()));require(holder==before,"real handle resolution changed holder");return tokenFor(result);
#else
 return tokenFor(sourceServerOwnerHandleCandidate(handle,[](uint16_t index){require(index<8192,"lookup range");return logical.slots[index];}));
#endif
}
void snapshot(std::ofstream& out){encodeOwned();const auto wire=ownerWire();out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
 for(size_t i=0;i<count;++i){auto canonical=arenas[i];auto recordWire=records[i];auto* e=canonical.data()+64;
#ifndef _WIN64
  const auto* raw=entityAt(i);require(get<uint32_t>(raw,0)==0x1046473c&&get<uint32_t>(raw,12)==0x104cff8c&&get<uint32_t>(raw,16)==0x104cff84&&get<uint32_t>(raw,0x14)==uintptr_t(raw)&&get<uint32_t>(raw,0x18)==(attached[i]?uintptr_t(recordAt(i)):0)&&get<uint32_t>(raw,0x44)==0x10635d94&&get<uint32_t>(raw,0x50)==uintptr_t(raw+16)&&get<uint32_t>(raw,0x164)==0x1046349c&&get<uint32_t>(raw,0x168)==uintptr_t(raw),"raw original bindings before normalization");if(attached[i])require(get<uint32_t>(recordAt(i),12)==uintptr_t(raw),"raw original record owner");
#endif
  put<uint32_t>(e,0,0xe101);put<uint32_t>(e,12,0xe102);put<uint32_t>(e,16,0xe103);put<uint32_t>(e,0x14,entityToken(i));put<uint32_t>(e,0x18,attached[i]?recordToken(i):0);put<uint32_t>(e,0x44,0xe105);put<uint32_t>(e,0x50,0xe106);put<uint32_t>(e,0x164,0xe107);put<uint32_t>(e,0x168,0xe108);if(attached[i])put<uint32_t>(recordWire.data()+16,12,entityToken(i));
  out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(recordWire.data()),recordWire.size());
 }
 std::array<uint32_t,21> results{};size_t k=0;for(auto h:originalHandles)results[k++]=resolve(h);for(auto h:reusedHandles)results[k++]=resolve(h);
 for(auto index:indices){const auto s=get<uint32_t>(wire.data(),8+16*index);results[k++]=resolve(index|(s<<16));results[k++]=resolve(index|((s^1)<<16));}results[k++]=resolve(UINT32_MAX);require(k==results.size(),"lookup vector extent");
 out.write(reinterpret_cast<const char*>(results.data()),sizeof(results));require(bool(out),"snapshot write");
}
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output");
#ifndef _WIN64
 SetUnhandledExceptionFilter(reportProbeFault);
 NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockData.data()));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},shutdownRegistration};
#else
 require(uintptr_t(entityAt(0))>UINT32_MAX&&uintptr_t(edicts.data())>UINT32_MAX,"actual native64 storage above4GiB");Host host;
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0,successfulRemovals=0,emptyRemovals=0,totalEvents=0;order=0;
 for(mode=0;mode<2;++mode)for(stream=0;stream<3;++stream)for(unsigned pattern=0;pattern<2;++pattern)for(unsigned permutation=0;permutation<3;++permutation){
  randomRequests=shutdownRegistrations=allocations=releases=0;retirementEvents.clear();events.clear();reusedHandles.fill(UINT32_MAX);clockData.fill(0xe7);put<uint32_t>(clockData.data(),0x18,120);const auto clockBefore=clockData;
#ifndef _WIN64
  std::memset(owner,0xa5,span);bp.entries={0x103ebfce,0,0,0};bp.observe=shutdownRegistration;bp.configure(true);if(mode)reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();else reinterpret_cast<void*(__thiscall*)(void*)>(0x10111680)(owner);bp.configure(false);if(!mode)std::memset(owner+0x20014,0,span-0x20014);
#else
  logical.globalWords.fill(0);logical.globalFlag=0;sourceEntityListInitializeCandidate(logical,mode?0xe102:0xe101,mode!=0,randomService);shutdownRegistrations=mode;
#endif
  require(randomRequests==8192&&shutdownRegistrations==mode,"actual owner initialization");
  for(size_t i=0;i<count;++i){arenas[i].fill(0xa5);records[i].fill(0xd3);current=entityAt(i);attached[i]=((unsigned(i)+pattern)&1)!=0;put<uint32_t>(recordAt(i),0,0x7fffffff);put<uint32_t>(recordAt(i),4,0xaabbccdd);put<uint32_t>(recordAt(i),8,0x12345678);put<uint32_t>(recordAt(i),12,0x11223344);
#ifndef _WIN64
   require(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x3c8)==current,"actual zero allocation");require(reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(0x100c4660)(current,0)==current,"actual base construction");if(attached[i])reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10218a70)(current+12,recordAt(i));
#else
   sourceEntityZeroStorageCandidate(host,0x3c8);const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};entities[i]=sourceBaseEntityZeroConstructCandidate(binding,120,false,[](unsigned,unsigned){});edicts[i]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};if(attached[i])sourceServerNetworkAttachCandidate(entities[i].network,&edicts[i],host);
#endif
  }
  for(step=0;step<count;++step){current=entityAt(step);indices[step]=orders[0][step];output=0xa55aa55a;
#ifndef _WIN64
   require(reinterpret_cast<uint32_t*(__thiscall*)(void*,uint32_t*,void*,uint32_t,int32_t)>(0x10111960)(owner,&output,current,indices[step],-1)==&output,"initial actual registration");
#else
   sourceEntityReservedRegisterCandidate(logical,mode!=0,entities[step],attached[step]?&edicts[step]:nullptr,uintptr_t(current),indices[step],-1,output,[](unsigned){});
#endif
   originalHandles[step]=output;
  }
  encodeOwned();checkLinks(ownerWire(),5);const std::array<uint32_t,4> header{mode,stream,pattern,permutation};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));snapshot(out);
  for(phase=0;phase<3;++phase)for(operation=0;operation<count;++operation){target=phase==1?operation:removalOrders[permutation][operation];current=entityAt(target);targetIndex=indices[target];argument=phase==0?originalHandles[target]:reusedHandles[target];output=0xa55aa55a;
   if(phase==1&&target==1){const auto wire=ownerWire();targetIndex=get<uint32_t>(wire.data(),0x2000c);require(targetIndex==2049,"actual free head after boundary removal");indices[target]=targetIndex;}
   const auto beforeArenas=arenas;const auto beforeRecords=records;const size_t eventStart=retirementEvents.size();
#ifndef _WIN64
   bp.entries=phase==1?std::array<uint32_t,4>{0x10111620,0x100b6fe0,mode?0x1010ff20u:0x1000f700u,0x100db070}:std::array<uint32_t,4>{0x100b6fe0,mode?0x1010ffa0u:0x1000f700u,0x100db070,0x10111620};bp.observe=retirementObserver;bp.configure(true);const std::vector<uint8_t> beforeImage(image.base,image.base+image.size);
   if(phase!=1)reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,targetIndex);
   else if(target==1)require(reinterpret_cast<uint32_t*(__thiscall*)(void*,uint32_t*,void*)>(0x101119c0)(owner,&output,current)==&output,"actual free allocation return wrapper");
   else require(reinterpret_cast<uint32_t*(__thiscall*)(void*,uint32_t*,void*,uint32_t,int32_t)>(0x10111960)(owner,&output,current,targetIndex,-1)==&output,"actual reserved re-registration return wrapper");
   bp.configure(false);const size_t start=size_t(owner-image.base);require(std::memcmp(image.base,beforeImage.data(),start)==0&&std::memcmp(owner+span,beforeImage.data()+start+span,image.size-start-span)==0,"lifecycle changed private image outside owner");
#else
   if(phase!=1)require(sourceEntityListRemoveCandidate(logical,mode!=0,targetIndex,&entities[target],attached[target]?&edicts[target]:nullptr,uintptr_t(current),ownedObserver),"owned occupied removal");
   else if(target==1)sourceEntityFreeRegisterCandidate(logical,mode!=0,entities[target],attached[target]?&edicts[target]:nullptr,uintptr_t(current),output,ownedObserver);
   else sourceEntityReservedRegisterCandidate(logical,mode!=0,entities[target],attached[target]?&edicts[target]:nullptr,uintptr_t(current),targetIndex,-1,output,ownedObserver);
   encodeOwned();
#endif
   const size_t n=retirementEvents.size()-eventStart;require(n==(phase==1?(mode?4u:3u):(mode?3u:2u)+(targetIndex>=2048?1u:0u)),"all lifecycle callbacks counted");
   for(size_t i=0;i<count;++i){for(size_t j=0;j<arenas[i].size();++j)if(i!=target||j<64+0x354||j>=64+0x358)require(arenas[i][j]==beforeArenas[i][j],"lifecycle changed other entity bytes");for(size_t j=0;j<records[i].size();++j)if(i!=target||!attached[target]||j<20||j>=24)require(records[i][j]==beforeRecords[i][j],"lifecycle changed other edict/neighbor bytes");}
   require(clockData==clockBefore,"lifecycle changed clock");if(phase==1)reusedHandles[target]=output;else ++successfulRemovals;
   const std::array<uint32_t,5> operationHeader{phase,operation,target,targetIndex,uint32_t(n)};out.write(reinterpret_cast<const char*>(operationHeader.data()),sizeof(operationHeader));out.write(reinterpret_cast<const char*>(retirementEvents.data()+eventStart),std::streamsize(n*sizeof(retirementEvents[0])));snapshot(out);
   if(phase!=1){const auto beforeOwner=ownerWire();const auto beforeEntities=arenas;const auto beforeEdicts=records;
#ifndef _WIN64
    const std::vector<uint8_t> before(image.base,image.base+image.size);bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,targetIndex);bp.configure(false);require(std::memcmp(image.base,before.data(),image.size)==0,"empty removal changed private image");
#else
    require(!sourceEntityListRemoveCandidate(logical,mode!=0,targetIndex,nullptr,nullptr,0,ownedObserver),"owned empty removal returns no-op");
#endif
    require(ownerWire()==beforeOwner&&arenas==beforeEntities&&records==beforeEdicts&&retirementEvents.size()==eventStart+n,"empty removal changed state or called lifecycle callbacks");++emptyRemovals;
   }
  }
  for(size_t i=0;i<count;++i){current=entityAt(i);
#ifndef _WIN64
   reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   ++releases;
#endif
  }
  require(allocations==count&&releases==allocations,"provider storage balanced after actual removal");totalEvents+=unsigned(retirementEvents.size());++cases;
 }
#ifndef _WIN64
 image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"removals\":"<<successfulRemovals<<",\"empty_removals\":"<<emptyRemovals<<",\"observations\":"<<totalEvents<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
