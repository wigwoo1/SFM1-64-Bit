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
#include "registered_hull_scene_test_fixture.h"
#include "source_registered_static_prop_hull_clip_candidate.h"
inline std::unique_ptr<SourceStaticPropHullSpatialCandidate>worldScene;
inline std::unique_ptr<SourceBspStaticPropsCandidate>worldProps;
inline std::vector<std::array<std::string,4>>worldManifest;
inline uint64_t worldSceneId(unsigned id){return (uint64_t(id)<<32)|0xdecafbadu;}

#include "source_loose_collision_scene_assets_candidate.h"
inline std::vector<uint16_t> worldResolvedNativeProperties;
inline std::unique_ptr<SourceLooseCollisionSceneAssetsCandidate> worldResolvedAssets;
inline void worldResolvedInitialize(){
#ifdef _WIN64
 std::ifstream in(worldRealEnvironment("SFM64_SURFACE_MOUNTS"));
 if(!in)throw std::runtime_error("resolved surface mounts read");
 std::vector<std::filesystem::path> mounts;std::string line;
 while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(!line.empty())mounts.emplace_back(line);}
 std::vector<uint64_t> ids;for(size_t i=0;i<worldProps->models().size();++i)ids.push_back((uint64_t(i+1)<<32)|0x12345678u);
 worldResolvedAssets=std::make_unique<SourceLooseCollisionSceneAssetsCandidate>(*worldProps,mounts,ids);
 std::ofstream out(std::string(__argv[__argc-1])+".resolved-model-surfaces",std::ios::binary);
 for(const auto&surface:worldResolvedAssets->modelSurfaces()){
  supportPut(out,surface.model);supportPut(out,uint32_t(surface.bones.size()));
  for(int32_t bone:surface.bones)supportPut(out,bone);
 }
 out.flush();if(!out)throw std::runtime_error("resolved model surface output");
#else
 std::ifstream in(worldRealEnvironment("SFM64_NATIVE_SURFACE_PROPERTIES"),std::ios::binary);
 worldResolvedNativeProperties.resize(worldProps->models().size());
 if(!in.read(reinterpret_cast<char*>(worldResolvedNativeProperties.data()),std::streamsize(worldResolvedNativeProperties.size()*2))||in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("pinned native surface table extent");
#endif
}
inline void worldRealInitialize(){
 worldScene=registeredHullSceneFixture(__argv[2],worldRealEnvironment("SFM64_SCENE_MANIFEST").c_str());
 worldProps=std::make_unique<SourceBspStaticPropsCandidate>(worldRealRead(__argv[2]));worldResolvedInitialize();
 std::ifstream manifest(worldRealEnvironment("SFM64_SCENE_MANIFEST"));
 for(size_t i=0;i<worldProps->models().size();++i){std::array<std::string,4>m;for(auto&line:m)if(!std::getline(manifest,line))throw std::runtime_error("scene manifest extent");worldManifest.push_back(m);}
 worldRealProfile=unsigned(std::stoul(worldRealEnvironment("SFM64_MIXED_ENTITY_PROFILE")));if(worldRealProfile>1)throw std::runtime_error("scene profile");
 std::ofstream registration(std::string(__argv[__argc-1])+".owned-registration",std::ios::binary);size_t slot=0;
 for(size_t i=0;i<worldScene->size();++i){const auto&e=worldScene->registrationAt(i);if(!e.physicalBounds)continue;supportPut(registration,uint32_t(i));supportPut(registration,uint32_t(e.partitionHandle));supportPut(registration,*e.physicalBounds);supportPut(registration,worldScene->partition().storedBounds(slot));supportPut(registration,worldScene->partition().storedMask(slot));supportPut(registration,worldScene->partition().storedFlags(slot));++slot;}
 registration.flush();if(!registration)throw std::runtime_error("scene owned registration write");
 const std::string base(__argv[__argc-1]);worldRealOwnedLeaves.open(base+".owned-leaves",std::ios::binary);worldRealNativeLeaves.open(base+".native-leaves",std::ios::binary);if(!worldRealOwnedLeaves||!worldRealNativeLeaves)throw std::runtime_error("scene leaf streams");
}
inline void worldRealSetRay(const uint8_t* ray){std::memcpy(worldRealFullRay.data(),ray,80);}
inline std::array<float,3> worldRealOrigin(unsigned id){return worldProps->records().at(id-1).origin;}
inline std::array<float,3> worldRealAngles(unsigned id){return worldProps->records().at(id-1).angles;}
inline uint16_t worldRealSurface(unsigned id){
 const auto model=worldProps->records().at(id-1).model;
#ifdef _WIN64
 return worldResolvedAssets->modelSurfaces().at(model).traceSurfaceProperty();
#else
 return worldResolvedNativeProperties.at(model);
#endif
}
inline void worldRealLeaf(std::ostream& stream,unsigned id,const std::array<uint8_t,80>& ray,uint32_t mask,const SourcePhysicsSearchTraceCandidate& trace,bool dispatched){
 supportPut(stream,worldRealCase);supportPut(stream,uint32_t(id));supportPut(stream,ray);supportPut(stream,worldRealOrigin(id));supportPut(stream,worldRealAngles(id));supportPut(stream,mask);searchWriteTrace(stream,trace);supportPut(stream,uint32_t(dispatched));
}
inline SourcePhysicsSearchTraceCandidate worldRealOwnedClip(const SourceServerHullRayCandidate& ray,uint32_t mask,unsigned id){
 const auto answer=sourceRegisteredStaticPropHullClipCandidate(*worldScene,worldSceneId(id),ray,mask,worldRealSurface(id),0x3333000000000001ull);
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
inline std::array<uintptr_t,31> worldRealCacheTable{};
inline std::array<uintptr_t,32> worldRealPhysicsTable{};
inline std::array<uintptr_t,18> worldRealCollideableTable{};
inline std::array<std::array<uintptr_t,2>,485> worldRealCollideables{};
inline std::array<void*,485> worldRealEntities{};
inline uintptr_t worldRealModelObject=0,worldRealCacheObject=0,worldRealPhysicsObject=0;
inline unsigned worldRealActiveId=0,worldRealPhysicsCalls=0;
inline std::array<float,3> worldRealActiveOrigin{},worldRealActiveAngles{};
inline const uint8_t* worldRealEngineBase=nullptr;
inline const void* worldRealExpectedShape=nullptr;
struct alignas(16) WorldSceneNativeAsset {std::array<uint8_t,0x138>model{};std::array<uint8_t,32>cache{};std::vector<uint8_t>mdl,original;bool loaded=false;std::array<uint8_t,15>padding{};};
inline std::vector<std::unique_ptr<WorldSceneNativeAsset>>worldSceneNativeAssets;
inline WorldSceneNativeAsset&worldSceneActiveAsset(){return *worldSceneNativeAssets.at(worldProps->records().at(worldRealActiveId-1).model);}
inline const uint8_t* __fastcall worldRealGetModel(void*,void*){return worldSceneActiveAsset().model.data();}
inline const uint8_t* __fastcall worldRealGetStudio(void*,void*,const void* model){auto&a=worldSceneActiveAsset();if(model!=a.model.data())throw std::runtime_error("scene studio model");return a.mdl.data();}
inline void* __fastcall worldRealGetCache(void*,void*,uint16_t id){if(id==0||id>worldSceneNativeAssets.size())throw std::runtime_error("scene cache key");auto&a=*worldSceneNativeAssets[id-1];if(!a.loaded)throw std::runtime_error("unregistered absent scene shape requested");return a.cache.data()+8;}
inline void __fastcall worldSceneBeginScope(void*,void*){}
inline void __fastcall worldSceneEndScope(void*,void*){}
inline const float* __fastcall worldRealGetOrigin(void*,void*){return worldRealActiveOrigin.data();}
inline const float* __fastcall worldRealGetAngles(void*,void*){return worldRealActiveAngles.data();}
inline uint32_t __fastcall worldRealSolidType(void*,void*){return 6;}
inline uint32_t __fastcall worldRealFlags(void*,void*){return 0;}
inline void* __fastcall worldRealHandleEntity(void*,void*){return worldRealEntities.at(worldRealActiveId-1);}
inline void* worldRealCollideable(unsigned id,void* entity){worldRealEntities.at(id-1)=entity;return worldRealCollideables.at(id-1).data();}
inline unsigned worldRealCollideableLabel(const void* value){for(unsigned id=1;id<=485;++id)if(value==worldRealCollideables[id-1].data())return id;throw std::runtime_error("real collideable identity");}
inline void worldRealBindWorld(){worldRealWorldRecord.fill(0);worldRealWorldRecord[0]=4;supportWriteNative(worldRealWorldRecord.data(),12,0x60000001u);*reinterpret_cast<uintptr_t*>(0x1060d704)=uintptr_t(worldRealWorldRecord.data());}
inline void __fastcall worldRealTracePhysics(void*,void*,const uint8_t* ray,uint32_t mask,const uint8_t* contents,const void* shape,const float* position,const float* angles,void* output){
 if(!worldRealInClip||shape!=worldRealExpectedShape||std::memcmp(position,worldRealActiveOrigin.data(),12)||std::memcmp(angles,worldRealActiveAngles.data(),12)||supportReadNative<const uint8_t*>(contents,4)!=worldSceneActiveAsset().mdl.data()||supportReadNative<uint32_t>(contents,0)!=uint32_t(uintptr_t(worldRealEngineBase)+0x354470))throw std::runtime_error("real physics binding");
 ++worldRealPhysicsCalls;using Trace=void(__thiscall*)(void*,const void*,uint32_t,const void*,const void*,const float*,const float*,void*);reinterpret_cast<Trace>(worldRealLibrary->table[31])(worldRealLibrary->object,ray,mask,contents,shape,position,angles,output);
}
inline void worldRealNativeInitialize(uint8_t* engine){
 worldRealEngineBase=engine;worldRealLibrary=std::make_unique<NativeVphysicsLibraryFixture>(worldRealEnvironment("SFM64_STATIC_LIBRARY").c_str());auto& lib=*worldRealLibrary;
 if(lib.rva(lib.table[31])!=0x5e00||lib.rva(lib.table[36])!=0x90a0||lib.rva(lib.table[37])!=0x5eb0)throw std::runtime_error("real physics interface pin");worldRealPhysicsDefault=searchDefaultSurfaceNative(lib);
 for(size_t i=0;i<worldManifest.size();++i){auto a=std::make_unique<WorldSceneNativeAsset>();a->mdl=worldRealRead(worldManifest[i][1]);a->original=a->mdl;a->cache.fill(0xa7);supportWriteNative(a->model.data(),0x110,3u);supportWriteNative(a->model.data(),0x134,uint16_t(i+1));
  if(worldManifest[i][3]=="1"){const auto phy=worldRealRead(worldManifest[i][2]);const auto header=supportReadNative<uint32_t>(phy.data(),0);if(header<16||header>=phy.size()||supportReadNative<uint32_t>(phy.data(),8)!=1||phy.size()-header>INT32_MAX)throw std::runtime_error("scene native PHY span");using Load=void(__thiscall*)(void*,void*,int,const void*,int,bool);reinterpret_cast<Load>(lib.table[36])(lib.object,a->cache.data()+8,1,phy.data()+header,int(phy.size()-header),false);if((supportReadNative<uint16_t>(a->cache.data(),8)&0x7fff)!=1)throw std::runtime_error("scene native load");a->loaded=true;}
  worldSceneNativeAssets.push_back(std::move(a));
 }
 worldRealModelTable[5]=uintptr_t(&worldRealGetStudio);worldRealModelObject=uintptr_t(worldRealModelTable.data());*reinterpret_cast<uintptr_t*>(engine+0x401484)=uintptr_t(&worldRealModelObject);
 worldRealCacheTable[15]=uintptr_t(&worldRealGetCache);worldRealCacheTable[29]=uintptr_t(&worldSceneBeginScope);worldRealCacheTable[30]=uintptr_t(&worldSceneEndScope);worldRealCacheObject=uintptr_t(worldRealCacheTable.data());*reinterpret_cast<uintptr_t*>(engine+0x694200)=uintptr_t(&worldRealCacheObject);
 worldRealPhysicsTable[31]=uintptr_t(&worldRealTracePhysics);worldRealPhysicsObject=uintptr_t(worldRealPhysicsTable.data());*reinterpret_cast<uintptr_t*>(engine+0x6377fc)=uintptr_t(&worldRealPhysicsObject);
 worldRealCollideableTable[0]=uintptr_t(&worldRealHandleEntity);worldRealCollideableTable[7]=uintptr_t(&worldRealGetModel);worldRealCollideableTable[8]=uintptr_t(&worldRealGetOrigin);worldRealCollideableTable[9]=uintptr_t(&worldRealGetAngles);worldRealCollideableTable[11]=uintptr_t(&worldRealSolidType);worldRealCollideableTable[12]=uintptr_t(&worldRealFlags);
 for(auto& value:worldRealCollideables)value[0]=uintptr_t(worldRealCollideableTable.data());

}
inline void worldRealNativeClip(void* self,const uint8_t* ray,uint32_t mask,unsigned id,uint8_t* output){
 worldRealActiveId=id;worldRealActiveOrigin=worldRealOrigin(id);worldRealActiveAngles=worldRealAngles(id);worldRealPhysicsCalls=0;worldRealInClip=true;auto&asset=worldSceneActiveAsset();worldRealExpectedShape=supportReadNative<void**>(asset.cache.data(),12)[0];supportWriteNative(asset.mdl.data(),396,worldRealSurface(id));
 std::array<uint8_t,80> before;std::memcpy(before.data(),ray,80);using Clip=void(__thiscall*)(void*,const void*,uint32_t,void*,void*);reinterpret_cast<Clip>(0x1016f300)(self,ray,mask,worldRealCollideables.at(id-1).data(),output);worldRealInClip=false;
 if(std::memcmp(before.data(),ray,80)||worldRealPhysicsCalls>1)throw std::runtime_error("real clip ray/dispatch invariant");auto trace=searchReadNativeTrace(output,UINT32_MAX);const auto name=supportReadNative<uint32_t>(output,60);if(name==0x103545f8u)trace.surfaceId=UINT64_MAX;else if(name==worldRealPhysicsDefault)trace.surfaceId=0;if(trace.entityId){if(trace.entityId!=0x60000001u)throw std::runtime_error("real static world identity");trace.entityId=0x3333000000000001ull;}
 worldRealLeaf(worldRealNativeLeaves,id,before,mask,trace,worldRealPhysicsCalls!=0);
}
inline void worldRealNativeCleanup(){auto&lib=*worldRealLibrary;for(auto&a:worldSceneNativeAssets){if(a->loaded){using Unload=void(__thiscall*)(void*,void*);reinterpret_cast<Unload>(lib.table[37])(lib.object,a->cache.data()+8);}for(unsigned i=0;i<8;++i)if(a->cache[i]!=0xa7||a->cache[24+i]!=0xa7)throw std::runtime_error("scene native cache canary");supportWriteNative(a->mdl.data(),396,supportReadNative<uint16_t>(a->original.data(),396));if(a->mdl!=a->original)throw std::runtime_error("scene studio bytes changed");}lib.verify();worldSceneNativeAssets.clear();worldRealLibrary.reset();}
#endif
