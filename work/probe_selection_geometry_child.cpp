// Derived owned test fixture from probe_swept_hull_world_trace.cpp.
// The accepted source is unchanged. Only the outer call, typed bridge and
// computePositions=true query selection differ; geometry fixture code remains.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef near
#undef far
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include <memory>
#ifdef _WIN64
#include "world_registered_stationary_hull_x64_fixture.h"
#else
#include "world_registered_stationary_hull_x86_fixture.h"
#endif
#include "source_swept_hull_world_trace_candidate.h"
#include "source_bsp_displacement_collision_candidate.h"
#include "source_bsp_trace_surface_flags_candidate.h"
#include "source_displacement_grid_triangles_candidate.h"

#include "world_hull_effective_material_bindings_fixture.h"
uint32_t requestMask=0,requestGroup=0,requestExcluded=0;
using Vec=std::array<float,3>;using Row=std::array<uint32_t,16>;
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
template<class T>T& at(uint8_t* p,size_t n){return *reinterpret_cast<T*>(p+n);}
template<class T>T at(const uint8_t* p,size_t n){T value;std::memcpy(&value,p+n,sizeof(value));return value;}
std::vector<uint8_t> read(const char* p){std::ifstream f(p,std::ios::binary);require(bool(f),"BSP read");return {(std::istreambuf_iterator<char>(f)),{}};}
std::vector<uint32_t> identities(){std::vector<uint32_t> ids(32768);for(uint32_t i=0;i<ids.size();++i)ids[i]=i;return ids;}
std::vector<uint32_t> materialMapping;std::vector<uint16_t> materialFlags;std::unique_ptr<SourceBspTraceSurfaceFlagsCandidate> boundFlags;
bool excludedBrush(const SourceBspBrushOnlyTraceCandidate& world,uint32_t index,unsigned){const auto& r=world.records.at(index);if(r.optimized){for(unsigned a=0;a<6;++a){uint16_t id;std::memcpy(&id,r.box.data()+32+2*a,2);if(id!=65535&&(materialFlags.at(id)&0x80))return true;}}else{const auto& brush=world.data.brushes.at(index);for(uint32_t a=0;a<brush.count;++a){const auto texture=world.data.sides.at(brush.first+a).texture;if(texture>=0&&(boundFlags->flags({SourceCollisionSurfaceKindCandidate::TextureInfo,uint32_t(texture)})&0x80))return true;}}return false;}
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
template<class T>T& address(uintptr_t p){return *reinterpret_cast<T*>(p);}
struct Entry{Vec plane;uint32_t id;};struct Bucket{Entry* entries;uint32_t allocated,grow,count,unused;};
std::vector<std::array<Entry,8192>> entryStorage;std::vector<Bucket> nativeBuckets;
std::array<Vec,8192> nativePlanes{};alignas(16)std::array<uint8_t,0xf4> mesh{};
unsigned inserts=0,appends=0,acquires=0,releases=0;bool sweeping=false;
bool stageDiagnostics(){char value[2]{};return GetEnvironmentVariableA("SFM64_SELECTION_STAGES",value,2)==1&&value[0]=='1';}
void stageNormal(uintptr_t work){if(!stageDiagnostics())return;std::ofstream f(std::string(__argv[__argc-1])+".native-stages.local.txt",std::ios::app);f<<"fallback normal";for(unsigned i=0;i<3;++i)f<<' '<<address<float>(work+0x108+i*4);f<<" fraction="<<address<float>(work+0x80)<<'\n';if(!f)throw std::runtime_error("stage diagnostic write");}
void allocationBoundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;const auto m=reinterpret_cast<uintptr_t>(mesh.data());
 if(slot==0){require(!sweeping,"allocation during prepared sweep");auto* b=reinterpret_cast<Bucket*>(c.Ecx);require(b>=nativeBuckets.data()&&b<nativeBuckets.data()+nativeBuckets.size(),"bucket insert owner");const auto id=address<uint32_t>(c.Esp+4);require(id==b->count&&id<8192,"bucket insert index");b->entries[id]=*reinterpret_cast<const Entry*>(address<uintptr_t>(c.Esp+8));++b->count;++inserts;O::returnCdecl(c,id);c.Esp+=8;}
 else if(slot==1){require(!sweeping&&c.Ecx==m+0xc4,"plane append owner/phase");const auto id=address<uint32_t>(c.Esp+4);require(id==at<uint32_t>(mesh.data(),0xd0)&&id<8192,"plane append index");nativePlanes[id]=*reinterpret_cast<const Vec*>(address<uintptr_t>(c.Esp+8));at<uint32_t>(mesh.data(),0xd0)=id+1;++appends;O::returnCdecl(c,id);c.Esp+=8;}
 else if(slot==2){require(sweeping&&c.Ecx==m&&at<uint32_t>(mesh.data(),0xbc)>0,"prepared cache acquire owner");++acquires;require(acquires==1,"single acquire per query");O::returnCdecl(c);}
 else if(slot==3){require(sweeping&&c.Ecx==0x10643680&&address<uint32_t>(c.Esp+4)==0x1234,"prepared cache release");++releases;require(releases==acquires,"paired release");O::returnCdecl(c);c.Esp+=4;}
 else throw std::runtime_error("unexpected boundary");
}
void prepare(unsigned power,unsigned buckets,bool masked,const std::vector<Vec>& vertices,
 const std::vector<SourceDisplacementCollisionTriangleCandidate>& triangles,
 const SourceDisplacementCollisionTreeCandidate& tree,const SourceDisplacementHullCacheCandidate& cache,
 std::array<std::array<uint16_t,9>,512>& indices){
 entryStorage.clear();entryStorage.resize(buckets);nativeBuckets.clear();for(unsigned i=0;i<buckets;++i)nativeBuckets.push_back({entryStorage[i].data(),8192,uint32_t(-1),0,0});mesh.fill(0);sweeping=false;inserts=appends=0;
 const uintptr_t owner=0x106436dc;address<uintptr_t>(owner)=reinterpret_cast<uintptr_t>(nativeBuckets.data());address<uint32_t>(owner+0xc)=buckets;address<uint8_t>(owner+0x16)=masked;address<uint32_t>(owner+0x18)=buckets-1;
 at<uint32_t>(mesh.data(),0x24)=0x1234;at<uint32_t>(mesh.data(),0x28)=power;
 at<uintptr_t>(mesh.data(),0x70)=reinterpret_cast<uintptr_t>(vertices.data());at<uintptr_t>(mesh.data(),0x80)=reinterpret_cast<uintptr_t>(triangles.data());
 at<uintptr_t>(mesh.data(),0x90)=reinterpret_cast<uintptr_t>(tree.nodes.data());at<uint32_t>(mesh.data(),0x98)=uint32_t(tree.nodes.size());at<uintptr_t>(mesh.data(),0xa0)=reinterpret_cast<uintptr_t>(tree.leafPairs.data());
 at<uintptr_t>(mesh.data(),0xb0)=reinterpret_cast<uintptr_t>(indices.data());at<uint32_t>(mesh.data(),0xb4)=512;at<uint32_t>(mesh.data(),0xb8)=uint32_t(-1);
 at<uintptr_t>(mesh.data(),0xc4)=reinterpret_cast<uintptr_t>(nativePlanes.data());at<uint32_t>(mesh.data(),0xc8)=8192;
 using Build=void(__thiscall*)(void*);reinterpret_cast<Build>(0x1015c630)(mesh.data());
 require(at<uint32_t>(mesh.data(),0xbc)==triangles.size()&&at<uint32_t>(mesh.data(),0xd0)==cache.planes.size(),"native cache counts");require(std::memcmp(indices.data(),cache.indices.data(),18*triangles.size())==0,"native cache indices");require(cache.planes.empty()||std::memcmp(nativePlanes.data(),cache.planes.data(),12*cache.planes.size())==0,"native cache planes");require(inserts==appends&&appends==cache.planes.size(),"native cache services");for(const auto& b:nativeBuckets)require(b.count==0,"native cache bucket cleanup");
}
struct NativeNode{const SourceLineWalkPlaneCandidate* plane;std::array<int32_t,2> children;};
struct NativeSide{const SourceBspCollisionPlaneCandidate* plane;uint16_t texture,bevel;};
struct alignas(16)NativeBox{std::array<uint8_t,48> bytes;};
struct NativeLeaf{uint32_t contents=0,unused=0;uint16_t first=0,count=0,dispFirst=0,dispCount=0;};
struct NativeWorld {
 const SourceBspBrushOnlyTraceCandidate& source;
 std::vector<NativeNode> nodes;std::vector<NativeSide> sides;std::vector<NativeBox> boxes;
 std::vector<std::array<uint32_t,2>> brushes;std::vector<NativeLeaf> leaves;std::vector<uint16_t> refs;
 std::vector<std::array<uint32_t,2>> surfaces;
 std::array<uint8_t,0x230> fields{};
 explicit NativeWorld(const SourceBspBrushOnlyTraceCandidate& w):source(w),surfaces(materialFlags.size()){
  static_assert(sizeof(SourceLineWalkPlaneCandidate)==20&&sizeof(NativeNode)==12&&sizeof(NativeLeaf)==16&&sizeof(NativeSide)==8,"native record widths");
  for(const auto& n:w.nodes)nodes.push_back({&w.planes.at(n.plane),n.children});
  for(const auto& s:w.data.sides)sides.push_back({&w.data.planes.at(s.plane),uint16_t(boundFlags->forTexture(s.texture)),uint16_t(s.bevel)});
  for(size_t i=0;i<w.records.size();++i){boxes.push_back({w.records[i].box});const auto& b=w.data.brushes.at(i);require(b.first<65536&&b.count<65535&&i<65536,"runtime span");brushes.push_back({b.contents,w.records[i].optimized?(uint32_t(i)<<16)|65535:(b.first<<16)|b.count});}
  for(const auto& row:w.data.leafBrushes){require(refs.size()<65536&&row.size()<65536,"leaf span");leaves.push_back({0,0,uint16_t(refs.size()),uint16_t(row.size()),0,0});for(auto i:row){require(i<65536,"brush reference");refs.push_back(uint16_t(i));}}
  require(w.data.leafContents.size()==leaves.size(),"stationary leaf contents coverage");for(size_t i=0;i<leaves.size();++i)leaves[i].contents=w.data.leafContents[i];
  const auto p=reinterpret_cast<uintptr_t>(fields.data());address<uintptr_t>(p)=reinterpret_cast<uintptr_t>(nodes.data());address<uintptr_t>(p+0x68)=reinterpret_cast<uintptr_t>(sides.data());address<uintptr_t>(p+0x70)=reinterpret_cast<uintptr_t>(boxes.data());address<uintptr_t>(p+0x88)=reinterpret_cast<uintptr_t>(leaves.data());address<uintptr_t>(p+0x98)=reinterpret_cast<uintptr_t>(refs.data());address<uintptr_t>(p+0xa8)=reinterpret_cast<uintptr_t>(brushes.data());address<uintptr_t>(p+0x218)=reinterpret_cast<uintptr_t>(surfaces.data());
 }
};
#endif
std::array<uint16_t,2> details(const SourceCollisionSurfaceCandidate& surface,unsigned){const auto id=boundFlags->identity(surface);if(id==SourceBspTraceSurfaceFlagsCandidate::defaultId)return {0,0};require(id<materialFlags.size(),"bound brush material identity");return {worldBoundEntries.at(id).property,worldBoundEntries.at(id).flags};}
using Record=std::array<uint8_t,88>;
Record pack(const SourceSweptHullWorldTraceCandidate& value){Record r{};auto* t=r.data();const auto& s=value.state;std::memcpy(t,value.startPosition.data(),12);std::memcpy(t+12,value.endPosition.data(),12);std::memcpy(t+0x18,s.trace.plane.data(),16);std::memcpy(t+0x28,s.trace.planeTags.data(),4);at<float>(t,0x2c)=s.trace.fraction;at<uint32_t>(t,0x30)=s.trace.contents;at<uint16_t>(t,0x34)=s.displacementFlags;t[0x36]=uint8_t(s.trace.allSolid);t[0x37]=uint8_t(s.trace.startSolid);at<float>(t,0x38)=s.trace.leftSolid;const auto kind=s.trace.surface.kind;at<uint32_t>(t,0x3c)=kind==SourceCollisionSurfaceKindCandidate::Default?0xffffffffu:kind==SourceCollisionSurfaceKindCandidate::Displacement?0x20000000u+s.trace.surface.index:0x10000000u+boundFlags->identity(s.trace.surface);at<uint16_t>(t,0x40)=s.surfaceProperty;at<uint16_t>(t,0x42)=s.surfaceFlags;at<uint16_t>(t,0x4a)=value.worldSurfaceIndex;at<uint32_t>(t,0x54)=s.displacementHit;return r;}
Record owned(const SourceBspBrushOnlyTraceCandidate& world,const std::vector<SourceDisplacementRuntimeMeshCandidate>& meshes,const SourcePreparedHullWorldTablesCandidate& tables,const std::vector<std::array<uint16_t,2>>& properties,const SourceServerHullRayCandidate& ray,uint32_t mask,bool compute,bool available){return pack(worldMixedOwnedTrace(world,meshes,tables,properties,ray,mask,{0,0},compute,available,[&](uint32_t index){return excludedBrush(world,index,0);},[&](const SourceCollisionSurfaceCandidate& surface){return details(surface,0);},[&](const SourceCollisionSurfaceCandidate& surface){return boundFlags->identity(surface);}));}
#ifndef _WIN64
std::vector<std::array<uint8_t,244>> nativeObjects;
std::vector<std::vector<Vec>> storedPlanes;std::vector<std::vector<std::array<uint16_t,9>>> storedIndices;
std::vector<std::array<uint8_t,48>> nativeCulls;
bool queryPhase=false;uintptr_t activeWork=0;int openCache=-1;uint32_t currentCandidate=UINT32_MAX,selectedIndex=UINT32_MAX;float nativeBeforeFraction=1,initialFraction=1;bool candidateHadBrush=false,caseHadDisp=false,caseBrushThenDisp=false;unsigned nativeDispThenBrush=0,nativeBrushThenDisp=0;
const SourceServerHullRayCandidate* activeRay=nullptr;uint32_t activeMask=0;unsigned poolAcquires=0,poolReleases=0,setupObservations=0;uintptr_t activeInputRay=0;unsigned fallbackCallsThisQuery=0;
void slotZero(CONTEXT& c,uint32_t entry){auto* observer=PrivateX86BoundaryObserverFixture::active;require(observer!=nullptr,"active wrapper observer");observer->entries[0]=entry;c.Dr0=entry;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;}
void boundary(unsigned slot,CONTEXT& c){if(!queryPhase){allocationBoundary(slot,c);return;}using O=PrivateX86BoundaryObserverFixture;auto* work=reinterpret_cast<uint8_t*>(activeWork);
 if(slot==0&&c.Eip==0x10149230){require(++poolAcquires==1&&address<uint32_t>(c.Esp)==0x10149ebb,"work acquire boundary");O::returnCdecl(c,uint32_t(activeWork));slotZero(c,0x10148030);}
 else if(slot==0&&c.Eip==0x10148030){require(c.Esi==activeWork&&activeRay&&address<uint32_t>(c.Esp)==0x1014a09b&&address<uintptr_t>(c.Esp+4)==activeInputRay&&address<int32_t>(c.Esp+8)==0,"public stationary geometry route");const auto& ray=*activeRay;
  for(size_t a=0;a<3;++a){const float end=a==0?ray.center[a]+ray.delta[a]:ray.delta[a]+ray.center[a],negative=ray.extents[a]*-1.f,inverse=ray.delta[a]==0.f?std::numeric_limits<float>::max():1.f/ray.delta[a];require(std::memcmp(work+4*a,&ray.center[a],4)==0&&std::memcmp(work+12+4*a,&end,4)==0&&std::memcmp(work+0x18+4*a,&negative,4)==0&&std::memcmp(work+0x24+4*a,&ray.extents[a],4)==0&&std::memcmp(work+0x30+4*a,&ray.extents[a],4)==0&&std::memcmp(work+0x3c+4*a,&ray.delta[a],4)==0&&std::memcmp(work+0x48+4*a,&inverse,4)==0,"public stationary setup fields");}
  require(at<uint32_t>(work,0xfc)==activeMask&&!work[0x100]&&!work[0x101]&&at<uint32_t>(work,0x114)==0,"public stationary flags/reset");for(size_t a=0;a<3;++a)require(at<uint32_t>(work,0x108+4*a)==0,"public stationary normal reset");SourceSweptHullWorldTraceCandidate reset;reset.state.surfaceProperty=0;const auto expected=pack(reset);require(std::memcmp(work+0x54,expected.data(),84)==0,"public stationary full trace reset");++setupObservations;slotZero(c,0x1014ce00);c.EFlags|=0x10000u;}
 else if(slot==0&&c.Eip==0x1014ce00){require(address<uintptr_t>(c.Esp+4)==activeWork,"public stationary fallback owner");stageNormal(activeWork);++fallbackCallsThisQuery;c.EFlags|=0x10000u;}
 else if(slot==0&&c.Eip==0x1014d100){const auto base=reinterpret_cast<uintptr_t>(nativeObjects.data());require(c.Ecx==activeWork&&c.Edx>=base&&(c.Edx-base)%244==0&&(c.Edx-base)/244<nativeObjects.size(),"wrapper displacement identity");currentCandidate=uint32_t((c.Edx-base)/244);nativeBeforeFraction=at<float>(work,0x80);slotZero(c,0x10148831);c.EFlags|=0x10000u;}
 else if(slot==0&&c.Eip==0x10148831){require(c.Esi==activeWork&&currentCandidate<nativeObjects.size(),"wrapper displacement return");if(at<float>(work,0x80)<nativeBeforeFraction)selectedIndex=currentCandidate;currentCandidate=UINT32_MAX;slotZero(c,0x1014d100);c.EFlags|=0x10000u;}
 else if(slot==1){
  // Both query cleanup and voxel-tree teardown return through this shared
  // allocator method. Keep the same CVoxelTree owner/slot/pointer checks.
  if(address<uintptr_t>(c.Esp)==0x101c32b5||address<uintptr_t>(c.Esp)==0x101bf268){require(c.Ecx==c.Esi+0xe0&&address<uint32_t>(c.Esi)==0x1035f500&&c.Edi<32&&address<uintptr_t>(c.Esp+4)==address<uintptr_t>(c.Esi+c.Edi*4+0x40)-4,"original partition pool release identity");c.EFlags|=0x10000u;}
  else{if(c.Ecx!=0x10637798||address<uintptr_t>(c.Esp+4)!=activeWork-4||address<int32_t>(activeWork+0x11c)!=-1||poolReleases!=0)std::cerr<<"release diagnostic caller="<<std::hex<<address<uintptr_t>(c.Esp)<<" owner="<<c.Ecx<<" argument="<<address<uintptr_t>(c.Esp+4)<<" work="<<activeWork<<" depth="<<address<int32_t>(activeWork+0x11c)<<" prior="<<poolReleases<<std::dec<<'\n';require(c.Ecx==0x10637798&&address<uintptr_t>(c.Esp+4)==activeWork-4&&address<int32_t>(activeWork+0x11c)==-1&&++poolReleases==1,"work release boundary");O::returnCdecl(c);c.Esp+=4;slotZero(c,0x10149230);}
 }

 else if(slot==2){const auto base=reinterpret_cast<uintptr_t>(nativeObjects.data());require(openCache==-1&&c.Ecx>=base&&(c.Ecx-base)%244==0&&(c.Ecx-base)/244<nativeObjects.size(),"wrapper prepared cache acquire");openCache=int((c.Ecx-base)/244);++acquires;O::returnCdecl(c);}
 else if(slot==3){require(openCache>=0&&c.Ecx==0x10643680&&address<uint32_t>(c.Esp+4)==0x1234u+uint32_t(openCache),"wrapper prepared cache release");openCache=-1;++releases;O::returnCdecl(c);c.Esp+=4;}
 else throw std::runtime_error("unexpected wrapper boundary");
}
void prepareObjects(const std::vector<SourceDisplacementRuntimeMeshCandidate>& meshes,const std::vector<SourceDisplacementHullCacheCandidate>& caches,const std::vector<std::array<uint16_t,2>>& properties,const std::vector<SourceLeafDisplacementCullCandidate>& culls,unsigned buckets,bool masked){
 nativeObjects.resize(meshes.size());storedPlanes.resize(meshes.size());storedIndices.resize(meshes.size());nativeCulls.resize(meshes.size());
 for(size_t i=0;i<meshes.size();++i){const auto& input=meshes.at(i);std::array<std::array<uint16_t,9>,512> indices{};prepare(input.power,buckets,masked,input.vertices,input.triangles,input.tree,caches.at(i),indices);storedPlanes[i].assign(nativePlanes.begin(),nativePlanes.begin()+caches[i].planes.size());storedIndices[i].assign(indices.begin(),indices.begin()+input.triangles.size());nativeObjects[i]=mesh;auto* object=nativeObjects[i].data();at<uintptr_t>(object,0xb0)=reinterpret_cast<uintptr_t>(storedIndices[i].data());at<uintptr_t>(object,0xc4)=reinterpret_cast<uintptr_t>(storedPlanes[i].data());at<uint32_t>(object,0x24)=0x1234u+uint32_t(i);at<uint32_t>(object,0x20)=input.contents;at<uint32_t>(object,0x2c)=input.runtimeFlags;std::memcpy(object+4,input.tree.expandedBounds.data(),12);std::memcpy(object+0x14,input.tree.expandedBounds.data()+3,12);std::memcpy(object+0x60,input.baseNormal.data(),12);std::memcpy(object+0x6c,properties[i].data(),4);auto* c=nativeCulls[i].data();nativeCulls[i].fill(0);std::memcpy(c,culls[i].mins.data(),12);std::memcpy(c+16,culls[i].maxs.data(),12);at<uint32_t>(c,32)=culls[i].visitIndex;at<uint32_t>(c,36)=culls[i].contents;}
 address<uintptr_t>(0x10637820)=reinterpret_cast<uintptr_t>(nativeObjects.data());address<uintptr_t>(0x10637824)=reinterpret_cast<uintptr_t>(nativeCulls.data());
 if(stageDiagnostics()){std::ofstream f(std::string(__argv[__argc-1])+".native-stages.local.txt",std::ios::app);for(size_t i=0;i<meshes.size();++i){f<<"mesh "<<i<<" nativeNormal";for(unsigned a=0;a<3;++a)f<<' '<<at<float>(nativeObjects[i].data(),0x60+4*a);f<<" expectedNormal";for(float a:meshes[i].baseNormal)f<<' '<<a;f<<" boundsEqual="<<(std::memcmp(nativeObjects[i].data()+4,meshes[i].tree.expandedBounds.data(),12)==0&&std::memcmp(nativeObjects[i].data()+0x14,meshes[i].tree.expandedBounds.data()+3,12)==0)<<'\n';}if(!f)throw std::runtime_error("mesh diagnostic write");}
}
std::array<uint8_t,0x50> rayBytes(const SourceServerHullRayCandidate& ray){std::array<uint8_t,0x50> bytes{};std::memcpy(bytes.data(),ray.center.data(),12);std::memcpy(bytes.data()+0x10,ray.delta.data(),12);std::memcpy(bytes.data()+0x20,ray.offset.data(),12);std::memcpy(bytes.data()+0x30,ray.extents.data(),12);bytes[0x44]=uint8_t(ray.isRay);bytes[0x45]=uint8_t(ray.swept);return bytes;}
Record native(NativeWorld& world,const std::vector<std::vector<uint32_t>>& refs,const SourceServerHullRayCandidate& ray,uint32_t mask,bool compute,bool available){
 require(compute&&world.source.root==0,"engine real-world compute/headnode domain");
 for(uint32_t i=0;i<world.surfaces.size();++i)world.surfaces[i]={0x10000000u+i,uint32_t(worldBoundEntries.at(i).property)|(uint32_t(worldBoundEntries.at(i).flags)<<16)};address<uint32_t>(0x10402fe8)=0xffffffffu;address<uint32_t>(0x10402fec)=0;
 std::vector<uint16_t> dispRefs;for(size_t leaf=0;leaf<refs.size();++leaf){require(dispRefs.size()<65536&&refs[leaf].size()<65536,"wrapper displacement leaf span");world.leaves[leaf].dispFirst=uint16_t(dispRefs.size());world.leaves[leaf].dispCount=uint16_t(refs[leaf].size());for(auto id:refs[leaf])dispRefs.push_back(uint16_t(id));}at<uintptr_t>(world.fields.data(),0xb0)=reinterpret_cast<uintptr_t>(dispRefs.data());at<uint32_t>(world.fields.data(),0x7c)=available?uint32_t(world.source.data.planes.size()):0;
 // Stationary fallback enters a nested brush traversal. Its generation and
 // visit buffers are work-pool services, just as in the accepted stationary
 // world fixture; the swept-only fixture did not initialize this child depth.
 alignas(16)std::array<uint8_t,0x250> storage{};storage.fill(0xa7);auto* work=storage.data()+16;
 std::vector<uint32_t> brushVisits(world.brushes.size()),dispVisits(nativeObjects.size()),childBrush(world.brushes.size()),childDisp(nativeObjects.size());
 at<uintptr_t>(work,0x104)=reinterpret_cast<uintptr_t>(world.fields.data());at<uint32_t>(work,0x114)=0;at<uint32_t>(work,0x11c)=0;at<uint32_t>(work,0x120)=1;at<uint32_t>(work,0x124)=0;
 at<uintptr_t>(work,0x128)=reinterpret_cast<uintptr_t>(brushVisits.data());at<uintptr_t>(work,0x13c)=reinterpret_cast<uintptr_t>(childBrush.data());at<uint32_t>(work,0x148)=uint32_t(world.brushes.size());
 at<uintptr_t>(work,0x150)=reinterpret_cast<uintptr_t>(dispVisits.data());at<uintptr_t>(work,0x164)=reinterpret_cast<uintptr_t>(childDisp.data());at<uint32_t>(work,0x170)=uint32_t(nativeObjects.size());
 alignas(16)auto input=rayBytes(ray);const auto semantic=input;
 std::ifstream incoming(worldRealEnvironment("SFM64_SPAWN_FULL_RAY"),std::ios::binary);
 require(bool(incoming.read(reinterpret_cast<char*>(input.data()),80))&&incoming.peek()==std::char_traits<char>::eof(),"incoming full ray extent");
 for(size_t i=0;i<80;++i)if(i%16<12&&i<64||i>=64&&i<70)require(input[i]==semantic[i],"incoming ray semantic fields");
 activeInputRay=reinterpret_cast<uintptr_t>(input.data());fallbackCallsThisQuery=0;const auto inputBefore=input;std::array<uint8_t,116> output;output.fill(0xa5);activeWork=reinterpret_cast<uintptr_t>(work);activeRay=&ray;activeMask=mask;poolAcquires=poolReleases=0;openCache=-1;currentCandidate=selectedIndex=UINT32_MAX;acquires=releases=0;
 using Wrapper=void(__cdecl*)(const void*,int32_t,uint32_t,bool,void*);worldMixedNativeCall(input.data(),output.data()+16,mask);require(input==inputBefore,"outer original input Ray_t changed");require(poolAcquires==1&&poolReleases==1&&openCache==-1&&acquires==releases,"wrapper service balance");for(size_t i=0;i<16;++i)require(output[i]==0xa5&&output[100+i]==0xa5&&storage[i]==0xa7&&storage[0x240+i]==0xa7,"wrapper output/work guard");
 require(at<uint32_t>(work,0x120)==1&&at<int32_t>(work,0x11c)==-1&&at<uint32_t>(work,0x124)==fallbackCallsThisQuery,"stationary nested generation/depth finish");
 for(auto mark:brushVisits)require(mark<=1,"stationary parent brush visits");for(auto mark:dispVisits)require(mark<=1,"stationary parent displacement visits");
 for(auto mark:childBrush)require(mark<=fallbackCallsThisQuery,"stationary child brush visits");for(auto mark:childDisp)require(mark==0,"stationary child displacement visits");
 Record result{};std::memcpy(result.data(),output.data()+16,84);const auto name=at<uint32_t>(result.data(),0x3c);if(name==0x10350ee0u){require(selectedIndex<nativeObjects.size(),"wrapper displacement ordinal");at<uint32_t>(result.data(),0x3c)=0x20000000u+selectedIndex;}else require(name==0x103545f8u||name==worldRealPhysicsDefault||name==0xffffffffu||(name>=0x10000000u&&name<0x10000000u+materialFlags.size()),"wrapper surface namespace");at<uint32_t>(result.data(),84)=at<uint32_t>(work,0x114);worldMixedNativeRecord(result);if(name==0x103545f8u||name==worldRealPhysicsDefault)at<uint32_t>(result.data(),60)=0xffffffffu;at<uint32_t>(result.data(),68)=0;at<uint16_t>(result.data(),72)=0;at<uint32_t>(result.data(),76)=0;at<uint32_t>(result.data(),80)=0;return result;
}
Record nativeFinish(const SourceServerHullRayCandidate& ray,const SourceSweptHullWorldTraceCandidate& before){auto result=pack(before);alignas(16)auto input=rayBytes(ray);using Finish=void(__fastcall*)(void*,const void*);reinterpret_cast<Finish>(0x10145e20)(result.data(),input.data());return result;}

#endif

int main(int argc,char** argv){try{
 require(argc==5,"expected engine or -, BSP, private permutation and disposable output");{std::ifstream request(worldRealEnvironment("SFM64_SPAWN_QUERIES"),std::ios::binary);request.seekg(48);require(bool(request.read(reinterpret_cast<char*>(&requestMask),4))&&bool(request.read(reinterpret_cast<char*>(&requestGroup),4))&&bool(request.read(reinterpret_cast<char*>(&requestExcluded),4))&&request.peek()==std::char_traits<char>::eof(),"live selection context");require(requestMask==0x201400b&&(requestGroup==0||requestGroup==8)&&requestExcluded==1,"selection filter metadata");}worldRealInitialize();const auto bsp=read(argv[2]);auto word=[&](size_t offset){require(offset<=bsp.size()&&bsp.size()-offset>=4,"BSP header word");uint32_t value;std::memcpy(&value,bsp.data()+offset,4);return value;};const auto texinfo=word(8+6*16),texinfoBytes=word(8+6*16+4),texdataBytes=word(8+2*16+4);require(texinfoBytes%72==0&&texdataBytes%32==0&&texinfo<=bsp.size()&&texinfoBytes<=bsp.size()-texinfo,"benchmark material lump spans");materialFlags.resize(texdataBytes/32);
 for(uint32_t i=0;i<texinfoBytes/72;++i){const auto id=word(texinfo+72*i+68);require(id<materialFlags.size(),"benchmark material binding");materialMapping.push_back(id);materialFlags[id]|=uint16_t(word(texinfo+72*i+64));}boundFlags=std::make_unique<SourceBspTraceSurfaceFlagsCandidate>(bsp,materialMapping);SourceBspBrushOnlyTraceCandidate world(bsp,materialMapping);for(const auto& brush:world.data.brushes)require(!(brush.contents&0x40000000u),"benchmark brush has hitbox contents");
 std::array<uint32_t,256> raw{};std::ifstream fixture(argv[3],std::ios::binary);fixture.read(reinterpret_cast<char*>(raw.data()),sizeof(raw));require(fixture.gcount()==sizeof(raw)&&fixture.peek()==std::char_traits<char>::eof(),"private permutation fixture");SourcePlaneHashPermutationCandidate permutation{};for(size_t i=0;i<raw.size();++i){require(raw[i]<256,"permutation value");permutation[i]=uint8_t(raw[i]);}
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x643eec);worldRealNativeInitialize(image.base);worldSceneNativeBindImports(image.base);image.seal();worldSceneNativeStart(image.base);require(std::memcmp(raw.data(),reinterpret_cast<void*>(0x104129b0),1024)==0,"permutation identity");PrivateX86BoundaryObserverFixture observer{{0x1015b150,0x10001610,0x1015c760,0x10261300},boundary};
#endif
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"record output");unsigned cases=0,hits=0,solid=0,positionsOff=0,emptyCases=0,offsetCases=0,rounded=0,totalTriangles=0,totalPlanes=0,totalRefs=0;
 for(unsigned hdrType=0;hdrType<2;++hdrType){worldBoundInitialize(bsp,int32_t(hdrType));require(worldBoundMapping==materialMapping&&worldBoundEntries.size()==materialFlags.size(),"world material namespace");for(size_t i=0;i<materialFlags.size();++i)require(worldBoundEntries[i].flags==materialFlags[i],"world flag union");const SourceBspDisplacementCollisionCandidate imported(bsp,int32_t(hdrType));const auto& meshes=imported.meshes;for(const auto& displacement:meshes)require(!(displacement.contents&0x40000000u),"benchmark displacement has hitbox contents");require(meshes.size()==43&&imported.selectedFaceLump==(hdrType?58u:7u),"benchmark displacement schema");auto tables=sourcePreparedHullWorldTablesCandidate(world,meshes,permutation,64,true);std::vector<std::array<uint16_t,2>> properties;unsigned triangles=0;
  for(size_t i=0;i<meshes.size();++i){properties.push_back(worldBoundPairs.at(i));triangles+=unsigned(meshes[i].triangles.size());totalPlanes+=unsigned(tables.caches[i].planes.size());}for(const auto& refs:tables.leafDisplacements)totalRefs+=unsigned(refs.size());require(triangles==5312,"benchmark triangle coverage");totalTriangles+=triangles;
  const std::array<uint32_t,4> header{hdrType,imported.selectedFaceLump,uint32_t(meshes.size()),triangles};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
#ifndef _WIN64
  queryPhase=false;observer.entries={0x1015b150,0x10001610,0x1015c760,0x10261300};observer.configure(true);prepareObjects(meshes,tables.caches,properties,tables.culls,64,true);observer.configure(false);queryPhase=true;observer.entries={0x10149230,0x1000e020,0x1015c760,0x10261300};observer.configure(true);NativeWorld nativeWorld(world);
#endif

  std::ifstream queries(worldRealEnvironment("SFM64_SPAWN_QUERIES"),std::ios::binary);
  if(!queries)throw std::runtime_error("measured spawn queries missing");
  for(unsigned ordinal=0;ordinal<1;++ordinal){
   std::array<Vec,4> q{};
   if(!queries.read(reinterpret_cast<char*>(q.data()),sizeof(q)))throw std::runtime_error("measured spawn query extent");
   const auto ray=sourceServerHullRayCandidate(q[0],q[1],q[2],q[3]);
   require(!ray.swept&&!ray.isRay,"selection stationary hull flags");
   const auto expected=owned(world,meshes,tables,properties,ray,requestMask,true,true);auto result=expected;
#ifndef _WIN64
   result=native(nativeWorld,tables.leafDisplacements,ray,requestMask,true,true);
   require(result==expected,"measured spawn full trace mismatch");
#endif
   out.write(reinterpret_cast<const char*>(result.data()),result.size());require(bool(out),"spawn record write");
   ++cases;hits+=at<float>(result.data(),0x2c)<1;solid+=result[0x37]!=0;
   offsetCases+=ray.offset!=Vec{};
  }
  queries.seekg(12,std::ios::cur);require(bool(queries)&&queries.peek()==std::char_traits<char>::eof(),"selection query trailing data");
#ifndef _WIN64
  observer.configure(false);for(size_t i=0;i<meshes.size();++i){require(storedPlanes[i].size()==tables.caches[i].planes.size()&&storedIndices[i]==tables.caches[i].indices,"wrapper cached indices changed");require(storedPlanes[i].empty()||std::memcmp(storedPlanes[i].data(),tables.caches[i].planes.data(),storedPlanes[i].size()*12)==0,"wrapper cached plane bytes changed");}
#endif
 }
 const std::array<uint32_t,4> finishHeader{2,0,36,0};out.write(reinterpret_cast<const char*>(finishHeader.data()),16);unsigned finishCases=0;
 for(unsigned variant=0;variant<4;++variant)for(float fraction:{0.f,.25f,1.f})for(float left:{0.f,.25f,1.f}){SourceServerHullRayCandidate ray;if(variant==0){ray.center={-0.f,-0.f,0};ray.offset={-0.f,0,-0.f};ray.delta={-0.f,2,-3};}if(variant==1){ray.center={100000000,-100000000,17};ray.offset={-100000000,100000000,-17};ray.delta={1,-3,.25f};}if(variant==2){ray.center={-2,3,-4};ray.offset={.5f,-.25f,1};ray.delta={5,-6,7};}if(variant==3){ray.center={.03125f,-.03125f,2};ray.offset={-.0625f,.0625f,-2};ray.delta={.125f,.25f,-.5f};}SourceSweptHullWorldTraceCandidate before;before.state.trace.fraction=fraction;before.state.trace.leftSolid=left;before.startPosition={91,92,93};before.endPosition={94,95,96};auto value=before;sourceHullWorldTracePositionsCandidate(ray,value);const auto expected=pack(value);auto result=expected;
#ifndef _WIN64
 result=nativeFinish(ray,before);require(result==expected,"direct coordinate finisher mismatch");
#endif
 out.write(reinterpret_cast<const char*>(result.data()),result.size());++finishCases;
 }
#ifndef _WIN64
 require(setupObservations>0,"wrapper setup observation coverage");worldSceneNativeStop();worldRealNativeCleanup();image.verify();
#endif
 require(cases==2&&positionsOff==0&&offsetCases<=2,"measured spawn coverage");std::cout<<"{\"cases\":"<<cases<<",\"finish_cases\":"<<finishCases<<",\"face_modes\":2,\"meshes_per_mode\":43,\"triangles_total\":"<<totalTriangles<<",\"planes_total\":"<<totalPlanes<<",\"leaf_refs_total\":"<<totalRefs<<",\"materials\":"<<materialFlags.size()<<",\"texinfo\":"<<materialMapping.size()<<",\"hits\":"<<hits<<",\"start_solid\":"<<solid<<",\"positions_disabled\":"<<positionsOff<<",\"empty_world\":"<<emptyCases<<",\"nonzero_offset\":"<<offsetCases<<",\"rounded_delta_cases\":"<<rounded<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
