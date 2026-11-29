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
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
alignas(16) std::array<uint8_t,0x500> arena{};
std::array<uint8_t,0x80> clockData{};
uint8_t* entity=nullptr;unsigned allocations=0,releases=0;std::vector<uint32_t> events;
#ifndef _WIN64
std::array<uintptr_t,6> allocatorTable{};
struct Allocator{uintptr_t* table;};Allocator allocator{allocatorTable.data()};Allocator* allocatorOwner=&allocator;
void* __fastcall allocateBoundary(void* self,void*,uint32_t bytes){require(self==&allocator&&bytes==0x3c8&&++allocations==1,"allocation contract");return entity;}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator&&p==entity&&++releases==1,"release contract");}
void observe(unsigned slot,CONTEXT& c){
 require(slot<3,"unexpected network notification on fresh zero object");
 const auto* stack=reinterpret_cast<const uint32_t*>(c.Esp);
 if(slot==0){require(c.Ecx==uintptr_t(entity+12),"network construction owner");events.push_back(1);}
 if(slot==1){require(c.Ecx==uintptr_t(entity+0x164),"collision construction owner");events.push_back(2);}
 if(slot==2){require(c.Ecx==uintptr_t(entity+0x164),"collision binding owner");require(stack[1]==0||stack[1]==uintptr_t(entity),"collision binding argument");events.insert(events.end(),{3,stack[1]?1u:0u});}
 c.EFlags|=0x10000; // Observe, then resume the original instruction unmodified.
}
LONG CALLBACK diagnostic(EXCEPTION_POINTERS* p){
 if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||p->ExceptionRecord->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){
  std::cerr<<"PRIVATE_REFERENCE_FAULT ip="<<std::hex<<p->ContextRecord->Eip<<" ecx="<<p->ContextRecord->Ecx<<"\n";ExitProcess(94);
 }
 return EXCEPTION_CONTINUE_SEARCH;
}
#else
struct Host{uint8_t* allocate(size_t bytes){require(bytes==0x3c8&&++allocations==1,"owned allocation contract");return entity;}};
void encodeReferenceWire(uint8_t* p,const SourceBaseEntityInitialStateCandidate& state){
 // Explicit original32 comparison wire, never an owned runtime object layout.
 auto identity=[&](size_t at,uintptr_t value){require(value<=UINT32_MAX,"wire identity range");put<uint32_t>(p,at,uint32_t(value));};
 identity(0,state.primaryInterface);identity(12,state.network.primaryInterface);identity(16,state.network.secondaryInterface);identity(0x14,state.network.slot08);identity(0x18,state.network.slot0c);
 put<uint16_t>(p,0x1e,state.network.slot12);put<uint32_t>(p,0x3c,state.network.slot30);put<uint32_t>(p,0x40,state.network.referenceHandle);
 identity(0x44,state.network.deferredList);identity(0x50,state.network.deferredReceiver);p[0x54]=state.network.deferredScheduled;p[0x58]=state.network.flags4c;
 identity(0x164,state.collisionInterface);identity(0x168,state.collisionOwner);put<uint16_t>(p,0x18c,state.collisionSlot28);
 const std::array<unsigned,22> referenceOffsets{0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c};
 static_assert(referenceOffsets.size()==size_t(SourceBaseEntityInitialReferenceCandidate::Count),"reference wire correspondence");
 for(size_t j=0;j<referenceOffsets.size();++j)put<uint32_t>(p,referenceOffsets[j],state.references[j]);
 put<uint32_t>(p,0x80,state.currentTick);put<uint32_t>(p,0xfc,state.simulationTick);put<uint32_t>(p,0x11c,state.entityFlags);put<uint32_t>(p,0xf4,state.renderColor);
 put<int32_t>(p,0x1e8,state.initialTeam);put<int32_t>(p,0x1ec,state.activeTeam);
 for(size_t j=0;j<state.coordinateFrame.size();++j)put<float>(p,0x22c+4*j,state.coordinateFrame[j]);
 put<float>(p,0x264,state.friction);put<float>(p,0x268,state.elasticity);put<uint32_t>(p,0x328,state.slot328);put<uint32_t>(p,0x32c,state.slot32c);
 for(size_t j=0;j<3;++j)put<uint32_t>(p,0x330+4*j,state.quantizedSlots[j]);
}
#endif
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();
 allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);
 *reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));
 *reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockData.data()));
 // Explicit shared zero-vector fixture. No claim of complete CRT/engine startup.
 for(unsigned j=0;j<12;++j)*reinterpret_cast<uint8_t*>(0x106de6ac+j)=0;
 PrivateX86BoundaryObserverFixture observer{{0x10218a10,0x100f13c0,0x100f0f90,0x10141ff0},observe};observer.configure(true);
#else
 SourceBaseEntityConstructionBindingsCandidate wide{0x100000001ull,0x200000002ull,0x300000003ull,0x400000004ull,0x500000005ull,0x600000006ull,0x700000007ull};
 const auto wideState=sourceBaseEntityZeroConstructCandidate(wide,120,false,[](unsigned,unsigned){});
 require(wideState.primaryInterface==wide.primaryInterface&&wideState.network.primaryInterface==wide.networkPrimary&&wideState.network.secondaryInterface==wide.networkSecondary&&wideState.network.slot08==wide.entity&&wideState.network.deferredList==wide.deferredList&&wideState.network.deferredReceiver==wide.secondaryReceiver&&wideState.collisionInterface==wide.collisionInterface&&wideState.collisionOwner==wide.entity,"full-width construction bindings");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(unsigned profile=0;profile<2;++profile)for(unsigned alignment=0;alignment<16;++alignment)for(unsigned flag:{0u,1u})for(uint32_t tick:{0u,1u,120u,0x7fffffffu,0xffffffffu})for(unsigned poison:{0x35u,0xa5u}){
  arena.fill(uint8_t(poison));const auto before=arena;entity=arena.data()+64+alignment;allocations=releases=0;events.clear();
  clockData.fill(0xd3);put(clockData.data(),0x18,tick);const auto beforeClock=clockData;
#ifndef _WIN64
  *reinterpret_cast<uint32_t*>(0x1072366c)=profile;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
  auto* allocation=static_cast<uint8_t*>(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x3c8));require(allocation==entity,"allocation identity");
#else
  Host host;require(sourceEntityZeroStorageCandidate(host,0x3c8)==entity,"owned allocation identity");
#endif
  for(unsigned j=0;j<0x3c8;++j)require(entity[j]==0,"actual allocation must clear object before construction");
#ifndef _WIN64
  require(reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(0x100c4660)(entity,flag)==entity,"complete constructor returns this");
#else
  const SourceBaseEntityConstructionBindingsCandidate binding{0xe104,0xe101,0xe102,0xe103,0xe105,0xe106,0xe107};
  const auto state=sourceBaseEntityZeroConstructCandidate(binding,tick,flag!=0,[](unsigned stage,unsigned value){events.push_back(stage);if(stage==3)events.push_back(value);});encodeReferenceWire(entity,state);
#endif
  require(events==std::vector<uint32_t>({1,2,3,0,3,1}),"actual network/collision invocation sequence");
#ifndef _WIN64
  require(*reinterpret_cast<uint32_t*>(0x106065dc)==7,"global counter preserved");
#endif
  require(clockData==beforeClock,"clock preserved");
  const size_t offset=size_t(entity-arena.data());
  for(size_t j=0;j<arena.size();++j)if(j<offset||j>=offset+0x3c8)require(arena[j]==before[j],"outer allocation guards");
#ifndef _WIN64
  require(get<uint32_t>(entity,0)==0x1046473c&&get<uint32_t>(entity,12)==0x104cff8c&&get<uint32_t>(entity,16)==0x104cff84,"actual constructed interface identities");
  require(get<uint32_t>(entity,0x14)==uintptr_t(entity)&&get<uint32_t>(entity,0x44)==0x10635d94&&get<uint32_t>(entity,0x50)==uintptr_t(entity+16)&&get<uint32_t>(entity,0x164)==0x1046349c&&get<uint32_t>(entity,0x168)==uintptr_t(entity),"actual component bindings");
#else
  require(get<uint32_t>(entity,0)==0xe101&&get<uint32_t>(entity,12)==0xe102&&get<uint32_t>(entity,16)==0xe103&&get<uint32_t>(entity,0x14)==0xe104&&get<uint32_t>(entity,0x44)==0xe105&&get<uint32_t>(entity,0x50)==0xe106&&get<uint32_t>(entity,0x164)==0xe107&&get<uint32_t>(entity,0x168)==0xe104,"owned component identities before normalization");
#endif
  require(get<uint32_t>(entity,0x1e8)==0&&get<uint32_t>(entity,0x1ec)==0&&get<uint32_t>(entity,0x18)==0,"actual constructor team/default edict");
  auto canonical=arena;
  for(const auto& field:std::array<std::pair<unsigned,uint32_t>,8>{{{0,0xe101},{12,0xe102},{16,0xe103},{0x14,0xe104},{0x44,0xe105},{0x50,0xe106},{0x164,0xe107},{0x168,0xe108}}})put(canonical.data()+offset,field.first,field.second);
  const auto beforeRelease=arena;
#ifndef _WIN64
  reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(entity);
#else
  ++releases;
#endif
  require(allocations==1&&releases==1&&arena==beforeRelease,"release balance/state");
  const std::array<uint32_t,7> header{profile,alignment,flag,tick,poison,allocations,releases};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*4));require(bool(out),"write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
