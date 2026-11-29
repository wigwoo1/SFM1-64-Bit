#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include "source_entity_zero_storage_candidate.h"
#include "source_base_entity_zero_construction_candidate.h"
#include "source_server_network_attach_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
alignas(16) std::array<uint8_t,0x500> arena{};
std::array<uint8_t,0x80> clockData{};
alignas(16) std::array<uint8_t,0x100> edicts{};
uint8_t* entity=nullptr;uint8_t* selected=nullptr;std::vector<uint32_t> events;
unsigned allocations=0,releases=0;
void creationEvent(int32_t index){require(index==-1,"engine create request");events.insert(events.end(),{1,uint32_t(index),get<uint32_t>(selected,0),get<uint32_t>(selected,4),get<uint32_t>(selected,8),get<uint32_t>(selected,12)});}
#ifndef _WIN64
std::array<uintptr_t,6> allocatorTable{};std::array<uintptr_t,24> engineTable{};
struct Interface {uintptr_t* table;};Interface allocator{allocatorTable.data()},engine{engineTable.data()};Interface* allocatorOwner=&allocator;
void* __fastcall allocateBoundary(void* self,void*,uint32_t bytes){require(self==&allocator&&bytes==0x3c8&&++allocations==1,"entity allocation");return entity;}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator&&p==entity&&++releases==1,"entity release");}
void* __fastcall createBoundary(void* self,void*,int32_t index){require(self==&engine,"engine record owner");creationEvent(index);return selected;}
#else
#include "base_entity_reference_wire_fixture.h"
struct Host {
 SourceServerEdictStateCandidate* record=nullptr;
 uint8_t* allocate(size_t bytes){require(bytes==0x3c8&&++allocations==1,"owned entity allocation");return entity;}
 SourceServerEdictStateCandidate* createEdict(int32_t index){creationEvent(index);return record;}
};
void encodeNetwork(uint8_t* p,const SourceServerNetworkInitializationStateCandidate& n){
 put<uint32_t>(p,0,uint32_t(n.primaryInterface));put<uint32_t>(p,4,uint32_t(n.secondaryInterface));put<uint32_t>(p,8,uint32_t(n.slot08));
 put<uint16_t>(p,0x12,n.slot12);put<uint32_t>(p,0x30,n.slot30);put<uint32_t>(p,0x34,n.referenceHandle);
 put<uint32_t>(p,0x38,uint32_t(n.deferredList));put<uint32_t>(p,0x44,uint32_t(n.deferredReceiver));p[0x48]=n.deferredScheduled;p[0x4c]=n.flags4c;
}
#endif
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();
 allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);engineTable[0x58/4]=uintptr_t(&createBoundary);
 *reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockData.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));
 for(unsigned j=0;j<12;++j)*reinterpret_cast<uint8_t*>(0x106de6ac+j)=0;
#else
 // Verify true64 identity retention and untouched record fields directly,
 // independently of the normalized32 reference wire.
 SourceServerNetworkInitializationStateCandidate wide;wide.slot08=0x100000001ull;
 SourceServerEdictStateCandidate wideEdict{0xffffffff,17,0x200000002ull,0};
 Host wideHost;wideHost.record=&wideEdict;sourceServerNetworkAttachCandidate(wide,&wideEdict,wideHost);
 require(wide.slot0c==reinterpret_cast<uintptr_t>(&wideEdict)&&wideEdict.unknownOwner==0x100000001ull&&wideEdict.networkable==0x200000002ull&&wideEdict.serial==17&&wideEdict.flags==4,"full-width owned attachment");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(unsigned mode=0;mode<3;++mode)for(unsigned supplied=0;supplied<2;++supplied)for(unsigned slot:{0u,1u,3u})for(uint32_t flags:{0u,4u,0xffffffffu})for(uint32_t serial:{0u,17u,0xffffffffu})for(uint32_t networkable:{0u,0xabcd1234u}){
  arena.fill(0xa5);edicts.fill(0xd3);clockData.fill(0xe7);put<uint32_t>(clockData.data(),0x18,120);const auto beforeClock=clockData;
  entity=arena.data()+64;selected=edicts.data()+32+16*slot;events.clear();allocations=releases=0;
  put(selected,0,flags);put(selected,4,serial);put(selected,8,networkable);put<uint32_t>(selected,12,0x11223344);const auto beforeEdicts=edicts;
  const auto beforeArena=arena;
#ifndef _WIN64
  *reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
  if(mode==2){require(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x3c8)==entity,"allocation identity");require(reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(0x100c4660)(entity,0)==entity,"actual complete base construction");}
  else {require(reinterpret_cast<void*(__thiscall*)(void*)>(0x10218a10)(entity+12)==entity+12,"network construction");if(mode==1)reinterpret_cast<void(__thiscall*)(void*,void*)>(0x102187e0)(entity+12,entity);}
  const auto constructed=arena;
  reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10218a70)(entity+12,supplied?selected:nullptr);
  require(get<uint32_t>(entity,0x18)==uintptr_t(selected),"raw native edict binding");
  require(get<uint32_t>(selected,12)==(mode?uintptr_t(entity):0u),"actual owner getter and record write");
#else
  SourceServerEdictStateCandidate record{flags,serial,networkable,0x11223344};Host host;host.record=&record;
  SourceServerNetworkInitializationStateCandidate network;
  if(mode==2){sourceEntityZeroStorageCandidate(host,0x3c8);const SourceBaseEntityConstructionBindingsCandidate binding{0xe104,0xe101,0xe102,0xe103,0xe105,0xe106,0xe107};const auto base=sourceBaseEntityZeroConstructCandidate(binding,120,false,[](unsigned,unsigned){});network=base.network;encodeReferenceWire(entity,base);}
  else {network.flags4c=entity[0x58];sourceServerNetworkInitializeCandidate(network,0xe102,0xe103,0xe105,0xe106);if(mode)network.slot08=0xe104;encodeNetwork(entity+12,network);put<uint32_t>(entity,0x18,0);}
  const auto constructed=arena;
  sourceServerNetworkAttachCandidate(network,supplied?&record:nullptr,host);
  require(network.slot0c==reinterpret_cast<uintptr_t>(&record)&&record.unknownOwner==(mode?uintptr_t(0xe104):0u)&&record.networkable==networkable&&record.serial==serial,"owned raw record binding/preserved fields");
  put<uint32_t>(entity,0x18,0xe201);put<uint32_t>(selected,0,record.flags);put<uint32_t>(selected,12,uint32_t(record.unknownOwner));
#endif
  for(size_t j=0;j<arena.size();++j)if(j<64+0x18||j>=64+0x1c)require(arena[j]==constructed[j],"attachment touched other entity state");
  for(size_t j=0;j<edicts.size();++j)if(!(j>=size_t(selected-edicts.data())&&j<size_t(selected-edicts.data())+4)&&!(j>=size_t(selected-edicts.data())+12&&j<size_t(selected-edicts.data())+16))require(edicts[j]==beforeEdicts[j],"attachment record/neighbor guards");
  require(get<uint32_t>(selected,0)==(mode?4u:0u)&&get<uint32_t>(selected,4)==serial&&get<uint32_t>(selected,8)==networkable&&clockData==beforeClock,"actual flags replacement and preserved record/clock");
  require(events==(supplied?std::vector<uint32_t>{}:std::vector<uint32_t>{1,0xffffffffu,flags,serial,networkable,0x11223344}),"create only when no record supplied");
  require(allocations==(mode==2?1u:0u),"expected entity allocation");
  for(size_t j=0;j<arena.size();++j)if(j<64||j>=64+0x3c8)require(arena[j]==beforeArena[j],"outer entity guards");
  // Validate all native identities before normalization.
#ifndef _WIN64
  require(get<uint32_t>(entity,12)==0x104cff8c&&get<uint32_t>(entity,16)==0x104cff84&&get<uint32_t>(entity,0x14)==(mode?uintptr_t(entity):0u)&&get<uint32_t>(entity,0x44)==0x10635d94&&get<uint32_t>(entity,0x50)==uintptr_t(entity+16),"actual network identities");
  if(mode==2)require(get<uint32_t>(entity,0)==0x1046473c&&get<uint32_t>(entity,0x164)==0x1046349c&&get<uint32_t>(entity,0x168)==uintptr_t(entity),"actual base identities");
  require(*reinterpret_cast<uint32_t*>(0x106065dc)==7,"temporary network counter");
#else
  require(get<uint32_t>(entity,12)==0xe102&&get<uint32_t>(entity,16)==0xe103&&get<uint32_t>(entity,0x14)==(mode?0xe104u:0u)&&get<uint32_t>(entity,0x44)==0xe105&&get<uint32_t>(entity,0x50)==0xe106,"owned network identities");
  if(mode==2)require(get<uint32_t>(entity,0)==0xe101&&get<uint32_t>(entity,0x164)==0xe107&&get<uint32_t>(entity,0x168)==0xe104,"owned base identities");
#endif
  auto canonical=arena;auto recordWire=edicts;
  for(const auto& field:std::array<std::pair<unsigned,uint32_t>,6>{{{12,0xe102},{16,0xe103},{0x14,mode?0xe104u:0u},{0x18,0xe201},{0x44,0xe105},{0x50,0xe106}}})put(canonical.data()+64,field.first,field.second);
  if(mode==2){put<uint32_t>(canonical.data()+64,0,0xe101);put<uint32_t>(canonical.data()+64,0x164,0xe107);put<uint32_t>(canonical.data()+64,0x168,0xe108);}
  put<uint32_t>(recordWire.data()+size_t(selected-edicts.data()),12,mode?0xe104u:0u);
  if(mode==2){
#ifndef _WIN64
   reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(entity);
#else
   ++releases;
#endif
  }
  require(releases==allocations,"entity storage balanced");
  const std::array<uint32_t,8> header{mode,supplied,slot,flags,serial,networkable,allocations,releases};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(recordWire.data()),recordWire.size());out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*4));require(bool(out),"write");++cases;
 }
#ifndef _WIN64
 image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
