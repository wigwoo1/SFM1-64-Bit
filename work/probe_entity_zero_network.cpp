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
#include "source_server_network_initialize_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
alignas(16) std::array<uint8_t,65536+192> arena{};
uint8_t* storage=nullptr;size_t requested=0;unsigned allocations=0,releases=0;
void* allocateStorage(size_t bytes){require(bytes==requested,"allocation size forwarded");++allocations;require(allocations==1,"one allocation");return storage;}
void releaseStorage(void* p){require(p==storage,"release preserves identity");++releases;require(releases==1,"one release");}
#ifndef _WIN64
std::array<uintptr_t,6> allocatorTable{};
struct Allocator{uintptr_t* table;};Allocator allocator{allocatorTable.data()};Allocator* allocatorOwner=&allocator;
void* __fastcall allocateBoundary(void* self,void*,uint32_t bytes){require(self==&allocator,"allocator owner");return allocateStorage(bytes);}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator,"release owner");releaseStorage(p);}
#else
struct Host{uint8_t* allocate(size_t bytes){return static_cast<uint8_t*>(allocateStorage(bytes));}};
void initializeOwned(uint8_t* p){
 SourceServerNetworkInitializationStateCandidate state;
 state.flags4c=p[0x4c];sourceServerNetworkInitializeCandidate(state,0xe101,0xe102,0xe103,0xe104);
 put<uint32_t>(p,0,uint32_t(state.primaryInterface));put<uint32_t>(p,4,uint32_t(state.secondaryInterface));put<uint32_t>(p,8,uint32_t(state.slot08));put<uint32_t>(p,12,uint32_t(state.slot0c));
 put<uint16_t>(p,0x12,state.slot12);put<uint32_t>(p,0x30,state.slot30);put<uint32_t>(p,0x34,state.referenceHandle);
 put<uint32_t>(p,0x38,uint32_t(state.deferredList));put<uint32_t>(p,0x44,uint32_t(state.deferredReceiver));p[0x48]=state.deferredScheduled;p[0x4c]=state.flags4c;
}
#endif
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 require(IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE)!=0,"SSE2 fixture requirement");
 NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();
 allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);
 *reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));
#else
 // The logical carrier really preserves full-width identities independently
 // of the fixture's canonical32 wire format.
 static_assert(sizeof(uintptr_t)==8,"owned native64 identities");
 SourceServerNetworkInitializationStateCandidate wide;
 sourceServerNetworkInitializeCandidate(wide,0x100000001ull,0x200000002ull,0x300000003ull,0x400000004ull);
 require(wide.primaryInterface==0x100000001ull&&wide.secondaryInterface==0x200000002ull&&wide.deferredList==0x300000003ull&&wide.deferredReceiver==0x400000004ull,"full-width owned identities");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0,allocationCases=0,componentCases=0;
 const std::vector<uint32_t> sizes{0,1,2,3,4,7,15,16,17,31,63,64,127,128,129,255,256,959,960,967,968,969,4095,4096,65535,65536};
 for(unsigned mode=0;mode<3;++mode)for(unsigned profile=0;profile<2;++profile)for(unsigned alignment=0;alignment<16;++alignment)for(unsigned seed:{0x35u,0xa5u}){
  const std::vector<uint32_t> currentSizes=mode==0?sizes:std::vector<uint32_t>{mode==1?0x50u:0x3c8u};
  for(uint32_t bytes:currentSizes){
   for(size_t j=0;j<arena.size();++j)arena[j]=uint8_t(seed+(j*13u)%91u);
   const auto before=arena;storage=arena.data()+64+alignment;requested=bytes;allocations=releases=0;
   uint8_t* result=storage;
#ifndef _WIN64
   *reinterpret_cast<uint32_t*>(0x1072366c)=profile; // Explicit CRT scalar/SSE2 selection, not inferred live state.
   if(mode!=1)result=static_cast<uint8_t*>(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(bytes));
#else
   Host host;if(mode!=1)result=sourceEntityZeroStorageCandidate(host,bytes);
#endif
   require(result==storage,"allocation return identity");auto expected=before;
   const size_t offset=size_t(storage-arena.data());if(mode!=1)std::memset(expected.data()+offset,0,bytes);
   const size_t networkOffset=mode==2?12u:0u;uint8_t* network=storage+networkOffset;
   if(mode){
    auto* e=expected.data()+offset+networkOffset;
#ifndef _WIN64
    put<uint32_t>(e,0,0x104cff8c);put<uint32_t>(e,4,0x104cff84);put<uint32_t>(e,0x38,0x10635d94);put<uint32_t>(e,0x44,uint32_t(uintptr_t(network+4)));
    require(reinterpret_cast<void*(__thiscall*)(void*)>(0x10218a10)(network)==network,"component returns this");
#else
    put<uint32_t>(e,0,0xe101);put<uint32_t>(e,4,0xe102);put<uint32_t>(e,0x38,0xe103);put<uint32_t>(e,0x44,0xe104);initializeOwned(network);
#endif
    put<uint32_t>(e,8,0);put<uint32_t>(e,12,0);put<uint16_t>(e,0x12,0);put<uint32_t>(e,0x30,0);put<uint32_t>(e,0x34,UINT32_MAX);e[0x48]=0;e[0x4c]&=0xfe;
   }
   require(arena==expected,"full raw storage/guards/initializer state");
   if(mode!=1){
#ifndef _WIN64
    reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(result);
#else
    releaseStorage(result);
#endif
   }
   require(allocations==(mode==1?0u:1u)&&releases==allocations&&arena==expected,"balanced storage service/no release mutation");
   // Canonicalize only four verified identity slots after raw full arena check.
   if(mode){put<uint32_t>(network,0,0xe101);put<uint32_t>(network,4,0xe102);put<uint32_t>(network,0x38,0xe103);put<uint32_t>(network,0x44,0xe104);}
   const std::array<uint32_t,7> header{mode,profile,alignment,seed,bytes,allocations,releases};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));out.write(reinterpret_cast<const char*>(arena.data()),std::streamsize(offset+bytes+64));require(bool(out),"write");
   ++cases;if(mode!=1)++allocationCases;if(mode)++componentCases;
  }
 }
#ifndef _WIN64
 image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"allocations\":"<<allocationCases<<",\"components\":"<<componentCases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
