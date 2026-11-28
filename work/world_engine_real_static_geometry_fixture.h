#pragma once
// Test-only real studio geometry bindings. Placements and partition order are
// controlled inputs, not an inferred BSP prop population or spatial index.
#include <memory>
#include "source_engine_studio_hull_clip_candidate.h"
inline std::vector<uint8_t> worldRealPhy,worldRealMdl;
inline std::unique_ptr<SourcePhyHullTraceCandidate> worldRealShape;
inline std::unique_ptr<SourceStudioPhysicsContentsCandidate> worldRealStudio;
inline std::array<uint8_t,80> worldRealFullRay{};
inline std::array<float,3> worldRealModelCenter{};
inline std::ofstream worldRealOwnedLeaves,worldRealNativeLeaves;
inline uint32_t worldRealCase=0,worldRealProfile=0,worldRealPhysicsDefault=0;
inline bool worldRealInClip=false;
inline std::string worldRealEnvironment(const char* name){char text[32768]{};const auto n=GetEnvironmentVariableA(name,text,32768);if(!n||n>=32768)throw std::runtime_error("real static fixture environment missing");return std::string(text,n);}
inline std::vector<uint8_t> worldRealRead(const std::string& path){std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("real static asset read");return {(std::istreambuf_iterator<char>(in)),{}};}
inline void worldRealInitialize(){
 worldRealPhy=worldRealRead(worldRealEnvironment("SFM64_STATIC_PHY"));worldRealMdl=worldRealRead(worldRealEnvironment("SFM64_STATIC_MDL"));
 worldRealShape=std::make_unique<SourcePhyHullTraceCandidate>(worldRealPhy);worldRealStudio=std::make_unique<SourceStudioPhysicsContentsCandidate>(worldRealMdl);
 worldRealProfile=unsigned(std::stoul(worldRealEnvironment("SFM64_MIXED_ENTITY_PROFILE")));if(worldRealProfile>3)throw std::runtime_error("real static profile");
 for(unsigned a=0;a<3;++a){float lo,hi;std::memcpy(&lo,worldRealMdl.data()+104+4*a,4);std::memcpy(&hi,worldRealMdl.data()+116+4*a,4);worldRealModelCenter[a]=(lo+hi)*.5f;if(!std::isfinite(worldRealModelCenter[a]))throw std::runtime_error("model hull center");}
 const std::string base(__argv[__argc-1]);worldRealOwnedLeaves.open(base+".owned-leaves",std::ios::binary);worldRealNativeLeaves.open(base+".native-leaves",std::ios::binary);if(!worldRealOwnedLeaves||!worldRealNativeLeaves)throw std::runtime_error("real static leaf streams");
}
inline void worldRealSetRay(const uint8_t* ray){std::memcpy(worldRealFullRay.data(),ray,80);}
inline std::array<float,3> worldRealOrigin(unsigned id){
 std::array<float,3> out{};const float scale=worldRealProfile==3?(id==3?8.f:.25f):worldRealProfile==2?(id==3?8.f:0.f):(id==1?.25f:id==2?.65f:8.f);
 for(unsigned a=0;a<3;++a){float center,delta;std::memcpy(&center,worldRealFullRay.data()+4*a,4);std::memcpy(&delta,worldRealFullRay.data()+16+4*a,4);const float travel=delta*scale;const float position=center+travel;out[a]=position-worldRealModelCenter[a];if(id==3)out[a]+=4096.f;}
 return out;
}
inline std::array<float,3> worldRealAngles(unsigned id){return {0.f,worldRealProfile==0&&id==2?90.f:0.f,0.f};}
inline uint16_t worldRealSurface(unsigned id){return uint16_t(0x7100u+id);}
inline void worldRealLeaf(std::ostream& stream,unsigned id,const std::array<uint8_t,80>& ray,uint32_t mask,const SourcePhysicsSearchTraceCandidate& trace,bool dispatched){
 supportPut(stream,worldRealCase);supportPut(stream,uint32_t(id));supportPut(stream,ray);supportPut(stream,worldRealOrigin(id));supportPut(stream,worldRealAngles(id));supportPut(stream,mask);searchWriteTrace(stream,trace);supportPut(stream,uint32_t(dispatched));
}
inline SourcePhysicsSearchTraceCandidate worldRealOwnedClip(const SourceServerHullRayCandidate& ray,uint32_t mask,unsigned id){
 SourceEngineStudioHullClipParametersCandidate p;p.origin=worldRealOrigin(id);p.angles=worldRealAngles(id);p.mask=mask;p.referenceHandle=0x40000000u+id;p.surfaceProperty=worldRealSurface(id);p.worldEntityId=0x3333000000000001ull;
 const auto answer=sourceEngineStudioHullClipCandidate(worldRealShape.get(),*worldRealStudio,ray,p);
 auto raw=worldRealFullRay;std::memcpy(raw.data()+16,ray.delta.data(),12);worldRealLeaf(worldRealOwnedLeaves,id,raw,mask,answer.trace,answer.physicsDispatched);return answer.trace;
}
inline void worldRealFinish(){worldRealOwnedLeaves.flush();worldRealNativeLeaves.flush();if(!worldRealOwnedLeaves||!worldRealNativeLeaves)std::abort();}
#ifndef _WIN64
// Same x87 operation and store order as the accepted owned x64 MASM bridge.
// This derived probe also evaluates owned geometry in its PE32 comparison.
extern "C" inline void sfm64OriginalStyleSinCos(const float* radians,float* sine,float* cosine){
 __asm {
  mov eax,radians
  fld dword ptr [eax]
  fsincos
  mov eax,cosine
  fstp dword ptr [eax]
  mov eax,sine
  fstp dword ptr [eax]
 }
}
#include "native_vphysics_library_fixture.h"
#include "native_physics_search_fixture.h"
inline std::unique_ptr<NativeVphysicsLibraryFixture> worldRealLibrary;
inline std::vector<uint8_t> worldRealRuntimeStudio;
inline std::array<uint8_t,0x138> worldRealModel{};
alignas(16) inline std::array<uint8_t,32> worldRealCache{};
inline std::array<uint8_t,16> worldRealWorldRecord{};
inline std::array<uintptr_t,6> worldRealModelTable{};
inline std::array<uintptr_t,16> worldRealCacheTable{};
inline std::array<uintptr_t,32> worldRealPhysicsTable{};
inline std::array<uintptr_t,18> worldRealCollideableTable{};
inline std::array<std::array<uintptr_t,2>,3> worldRealCollideables{};
inline std::array<void*,3> worldRealEntities{};
inline uintptr_t worldRealModelObject=0,worldRealCacheObject=0,worldRealPhysicsObject=0;
inline unsigned worldRealActiveId=0,worldRealPhysicsCalls=0;
inline std::array<float,3> worldRealActiveOrigin{},worldRealActiveAngles{};
inline const uint8_t* worldRealEngineBase=nullptr;
inline const void* worldRealExpectedShape=nullptr;
inline const uint8_t* __fastcall worldRealGetModel(void*,void*){return worldRealModel.data();}
inline const uint8_t* __fastcall worldRealGetStudio(void*,void*,const void* model){if(model!=worldRealModel.data())throw std::runtime_error("real studio model service");return worldRealRuntimeStudio.data();}
inline void* __fastcall worldRealGetCache(void*,void*,uint16_t id){if(id!=7)throw std::runtime_error("real cache key");return worldRealCache.data()+8;}
inline const float* __fastcall worldRealGetOrigin(void*,void*){return worldRealActiveOrigin.data();}
inline const float* __fastcall worldRealGetAngles(void*,void*){return worldRealActiveAngles.data();}
inline uint32_t __fastcall worldRealSolidType(void*,void*){return 6;}
inline uint32_t __fastcall worldRealFlags(void*,void*){return 0;}
inline void* __fastcall worldRealHandleEntity(void*,void*){return worldRealEntities.at(worldRealActiveId-1);}
inline void* worldRealCollideable(unsigned id,void* entity){worldRealEntities.at(id-1)=entity;return worldRealCollideables.at(id-1).data();}
inline unsigned worldRealCollideableLabel(const void* value){for(unsigned id=1;id<=3;++id)if(value==worldRealCollideables[id-1].data())return id;throw std::runtime_error("real collideable identity");}
inline void worldRealBindWorld(){worldRealWorldRecord.fill(0);worldRealWorldRecord[0]=4;supportWriteNative(worldRealWorldRecord.data(),12,0x60000001u);*reinterpret_cast<uintptr_t*>(0x1060d704)=uintptr_t(worldRealWorldRecord.data());}
inline void __fastcall worldRealTracePhysics(void*,void*,const uint8_t* ray,uint32_t mask,const uint8_t* contents,const void* shape,const float* position,const float* angles,void* output){
 if(!worldRealInClip||shape!=worldRealExpectedShape||std::memcmp(position,worldRealActiveOrigin.data(),12)||std::memcmp(angles,worldRealActiveAngles.data(),12)||supportReadNative<const uint8_t*>(contents,4)!=worldRealRuntimeStudio.data()||supportReadNative<uint32_t>(contents,0)!=uint32_t(uintptr_t(worldRealEngineBase)+0x354470))throw std::runtime_error("real physics binding");
 ++worldRealPhysicsCalls;using Trace=void(__thiscall*)(void*,const void*,uint32_t,const void*,const void*,const float*,const float*,void*);reinterpret_cast<Trace>(worldRealLibrary->table[31])(worldRealLibrary->object,ray,mask,contents,shape,position,angles,output);
}
inline void worldRealNativeInitialize(uint8_t* engine){
 worldRealEngineBase=engine;worldRealLibrary=std::make_unique<NativeVphysicsLibraryFixture>(worldRealEnvironment("SFM64_STATIC_LIBRARY").c_str());auto& lib=*worldRealLibrary;
 if(lib.rva(lib.table[31])!=0x5e00||lib.rva(lib.table[36])!=0x90a0||lib.rva(lib.table[37])!=0x5eb0)throw std::runtime_error("real physics interface pin");worldRealPhysicsDefault=searchDefaultSurfaceNative(lib);
 worldRealCache.fill(0xa7);worldRealRuntimeStudio=worldRealMdl;supportWriteNative(worldRealModel.data(),0x110,3u);supportWriteNative(worldRealModel.data(),0x134,uint16_t(7));
 worldRealModelTable[5]=uintptr_t(&worldRealGetStudio);worldRealModelObject=uintptr_t(worldRealModelTable.data());*reinterpret_cast<uintptr_t*>(engine+0x401484)=uintptr_t(&worldRealModelObject);
 worldRealCacheTable[15]=uintptr_t(&worldRealGetCache);worldRealCacheObject=uintptr_t(worldRealCacheTable.data());*reinterpret_cast<uintptr_t*>(engine+0x694200)=uintptr_t(&worldRealCacheObject);
 worldRealPhysicsTable[31]=uintptr_t(&worldRealTracePhysics);worldRealPhysicsObject=uintptr_t(worldRealPhysicsTable.data());*reinterpret_cast<uintptr_t*>(engine+0x6377fc)=uintptr_t(&worldRealPhysicsObject);
 worldRealCollideableTable[0]=uintptr_t(&worldRealHandleEntity);worldRealCollideableTable[7]=uintptr_t(&worldRealGetModel);worldRealCollideableTable[8]=uintptr_t(&worldRealGetOrigin);worldRealCollideableTable[9]=uintptr_t(&worldRealGetAngles);worldRealCollideableTable[11]=uintptr_t(&worldRealSolidType);worldRealCollideableTable[12]=uintptr_t(&worldRealFlags);
 for(auto& value:worldRealCollideables)value[0]=uintptr_t(worldRealCollideableTable.data());const uint32_t header=supportReadNative<uint32_t>(worldRealPhy.data(),0);if(header<16||header>=worldRealPhy.size()||supportReadNative<uint32_t>(worldRealPhy.data(),8)!=1||worldRealPhy.size()-header>INT32_MAX)throw std::runtime_error("real PHY span");
 using Load=void(__thiscall*)(void*,void*,int,const void*,int,bool);reinterpret_cast<Load>(lib.table[36])(lib.object,worldRealCache.data()+8,1,worldRealPhy.data()+header,int(worldRealPhy.size()-header),false);if((supportReadNative<uint16_t>(worldRealCache.data(),8)&0x7fff)!=1)throw std::runtime_error("real PHY load");const auto shapes=supportReadNative<void**>(worldRealCache.data(),12);if(!shapes||!shapes[0])throw std::runtime_error("real PHY shape");worldRealExpectedShape=shapes[0];
}
inline void worldRealNativeClip(void* self,const uint8_t* ray,uint32_t mask,unsigned id,uint8_t* output){
 worldRealActiveId=id;worldRealActiveOrigin=worldRealOrigin(id);worldRealActiveAngles=worldRealAngles(id);worldRealPhysicsCalls=0;worldRealInClip=true;supportWriteNative(worldRealRuntimeStudio.data(),396,worldRealSurface(id));
 std::array<uint8_t,80> before;std::memcpy(before.data(),ray,80);using Clip=void(__thiscall*)(void*,const void*,uint32_t,void*,void*);reinterpret_cast<Clip>(0x1016f300)(self,ray,mask,worldRealCollideables.at(id-1).data(),output);worldRealInClip=false;
 if(std::memcmp(before.data(),ray,80)||worldRealPhysicsCalls>1)throw std::runtime_error("real clip ray/dispatch invariant");auto trace=searchReadNativeTrace(output,UINT32_MAX);const auto name=supportReadNative<uint32_t>(output,60);if(name==0x103545f8u)trace.surfaceId=UINT64_MAX;else if(name==worldRealPhysicsDefault)trace.surfaceId=0;if(trace.entityId){if(trace.entityId!=0x60000001u)throw std::runtime_error("real static world identity");trace.entityId=0x3333000000000001ull;}
 worldRealLeaf(worldRealNativeLeaves,id,before,mask,trace,worldRealPhysicsCalls!=0);
}
inline void worldRealNativeCleanup(){auto& lib=*worldRealLibrary;using Unload=void(__thiscall*)(void*,void*);reinterpret_cast<Unload>(lib.table[37])(lib.object,worldRealCache.data()+8);for(unsigned i=0;i<8;++i)if(worldRealCache[i]!=0xa7||worldRealCache[24+i]!=0xa7)throw std::runtime_error("real cache canary");supportWriteNative(worldRealRuntimeStudio.data(),396,supportReadNative<uint16_t>(worldRealMdl.data(),396));if(worldRealRuntimeStudio!=worldRealMdl)throw std::runtime_error("real runtime studio mutation");lib.verify();worldRealLibrary.reset();}
#endif
