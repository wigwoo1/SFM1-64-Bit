from pathlib import Path

root = Path(__file__).resolve().parent
base = (root / "world_engine_registered_hull_fixture.h").read_text()
start = base.index(
    "template<class SurfaceExcludes,class SurfaceDetails,class SurfaceIdentity>\n"
    "SourceSweptHullWorldTraceCandidate worldMixedOwnedTrace"
)
end = base.index('\n#include "world_engine_registered_hull_partition_fixture.h"', start)
replacement = r'''template<class SurfaceExcludes,class SurfaceDetails,class SurfaceIdentity>
SourceSweptHullWorldTraceCandidate worldMixedOwnedTrace(const SourceBspBrushOnlyTraceCandidate& world,
 const std::vector<SourceDisplacementRuntimeMeshCandidate>& meshes,const SourcePreparedHullWorldTablesCandidate& tables,
 const std::vector<std::array<uint16_t,2>>& properties,const SourceServerHullRayCandidate& ray,uint32_t mask,
 const std::array<uint16_t,2>& defaultSurface,bool compute,bool available,SurfaceExcludes excludes,SurfaceDetails details,SurfaceIdentity identities){
 if(!compute||ray.isRay||!ray.swept||world.root!=0)throw std::runtime_error("bounded real world engine corpus domain");
 worldMixedReadProfile();worldMixedStreams();worldMixedOwnedEvents.clear();worldMixedOwnedEnumerated.fill(0xff);
 worldRealCase=uint32_t(worldMixedOwnedCalls);worldMixedActiveOwnedMask=mask;worldRealSetRay(worldMixedRayBytes(ray).data());
 bool callbacksActive=true;
 SourceSweptHullWorldTraceCandidate publicValue;
 auto worldTrace=[&](const SourceServerHullRayCandidate& r,uint32_t m)->SourcePhysicsSearchTraceCandidate{
  if(!callbacksActive)throw std::runtime_error("world callback escaped synchronous trace call");
  publicValue=sourcePreparedWorldTraceCandidate(world,meshes,tables,properties,r,m,defaultSurface,true,available,excludes,details,identities);
  auto result=sourcePreparedWorldPhysicsTraceCandidate(publicValue,[&](const SourceCollisionSurfaceCandidate& s)->uint64_t{
   if(s.kind==SourceCollisionSurfaceKindCandidate::Default)return 0;
   if(s.kind==SourceCollisionSurfaceKindCandidate::Displacement)return 0x2222000000000000ull;
   const auto id=identities(s);if(id==UINT32_MAX||id>=65535)throw std::runtime_error("engine brush name binding");
   return 0x1111000000000000ull+id;
  });
  WorldMixedAnnotationFixture annotate;sourceServerTraceAnnotationCandidate(1,result,{0,0},annotate);
#ifndef _WIN64
  if(result.entityId==1)result.entityId=worldMixedEntityId;
#endif
  return result;
 };
 auto surfaceProperty=[&](uint64_t identity)->uint16_t{
  if(!callbacksActive)throw std::runtime_error("surface callback escaped synchronous trace call");
  const auto lease=worldScene->retain(identity);const auto id=unsigned(lease.entityId>>32);
  if(id<1||id>worldMixedCandidateCount()||uint32_t(lease.diskBinding.referenceHandle)!=worldMixedHandle(id))
   throw std::runtime_error("registered scene diagnostic identity");
  return worldRealSurface(id);
 };
 auto predicate=[&](uintptr_t entity,uint32_t queryMask)->bool{
  if(!callbacksActive)throw std::runtime_error("predicate escaped synchronous trace call");
  if(queryMask!=worldMixedActiveOwnedMask)throw std::runtime_error("mixed owned predicate mask");
  const auto identity=static_cast<uint64_t>(entity);const auto id=unsigned(identity>>32);
  if((identity&0xffffffffull)!=0xdecafbadu||id<1||id>worldMixedCandidateCount())
   throw std::runtime_error("registered predicate identity");
  const auto lease=worldScene->retain(identity);const auto label=(lease.diskBinding.referenceHandle&0xffffu)+1u;
  worldMixedOwnedEvents.push_back({4,label});return worldMixedAllowed(label);
 };
 struct Observer{
  bool& active;
  void check()const{if(!active)throw std::runtime_error("observer escaped synchronous trace call");}
  void enumeration(const SourceServerHullRayCandidate& queryRay){check();worldMixedOwnedEnumerated=worldMixedRayBytes(queryRay);}
  unsigned label(uint64_t identity)const{
   if((identity&0xffffffffull)!=0xdecafbadu)throw std::runtime_error("registered observer identity tag");
   const auto id=unsigned(identity>>32);const auto lease=worldScene->retain(identity);
   const auto label=(lease.diskBinding.referenceHandle&0xffffu)+1u;
   if(id<1||id>worldMixedCandidateCount()||label!=id)throw std::runtime_error("registered observer lease label");
   return label;
  }
  void resolved(uint64_t identity){check();worldMixedOwnedEvents.push_back({1,label(identity)});}
  void reference(uint64_t identity){check();worldMixedOwnedEvents.push_back({2,label(identity)});}
  void beforeClip(const SourceServerHullRayCandidate& queryRay,uint32_t queryMask,uint64_t identity){
   check();
   if(queryMask!=worldMixedActiveOwnedMask||worldMixedRayBytes(queryRay)!=worldMixedOwnedEnumerated)
    throw std::runtime_error("registered clip ray/mask");
   worldMixedOwnedEvents.push_back({3,label(identity)});
  }
  void afterClip(const SourceServerHullRayCandidate& queryRay,uint32_t queryMask,uint64_t identity,
                 const SourceEngineStudioHullClipResultCandidate& result){
   check();
   worldRealLeaf(worldRealOwnedLeaves,label(identity),worldMixedRayBytes(queryRay),queryMask,
                 result.trace,result.physicsDispatched);
  }
  void overflow(size_t count){check();if(count)++worldMixedObservedOverflows;}
 }observer{callbacksActive};
 const auto trace=sourceRegisteredStaticHullTraceCandidate(*worldScene,ray,mask,
  worldMixedReadProfile()==1?3u:0u,worldTrace,surfaceProperty,worldMixedEntityId,predicate,observer);
 callbacksActive=false;
 searchWriteTrace(worldMixedOwned,trace);supportPut(worldMixedOwnedEnumeration,worldMixedOwnedEnumerated);
 worldMixedWriteEvents(worldMixedOwnedEventStream,worldMixedOwnedEvents);
 supportPut(worldMixedRays,worldMixedRayBytes(ray));++worldMixedOwnedCalls;
 publicValue.startPosition=trace.start;publicValue.endPosition=trace.end;
 publicValue.state.trace.fraction=trace.fraction;publicValue.state.trace.leftSolid=trace.fractionLeftSolid;
 publicValue.state.trace.contents=trace.contents;publicValue.state.trace.allSolid=trace.allSolid!=0;
 publicValue.state.trace.startSolid=trace.startSolid!=0;
 for(unsigned axis=0;axis<3;++axis)publicValue.state.trace.plane[axis]=trace.plane.normal[axis];
 publicValue.state.trace.plane[3]=trace.plane.distance;publicValue.state.trace.planeTags=trace.planeTags;
 publicValue.state.displacementFlags=trace.displacementFlags;publicValue.state.surfaceProperty=uint16_t(trace.surfaceMetadata);
 publicValue.state.surfaceFlags=uint16_t(trace.surfaceMetadata>>16);publicValue.worldSurfaceIndex=trace.worldSurface;
 if(trace.surfaceId==UINT64_MAX||trace.surfaceId==0)publicValue.state.trace.surface={};
 if(trace.surfaceId>=0x1111000000000000ull&&trace.surfaceId<0x1111000000010000ull)
  publicValue.state.trace.surface={SourceCollisionSurfaceKindCandidate::RuntimeSurface,uint32_t(trace.surfaceId-0x1111000000000000ull)};
 return publicValue;
}'''
derived = base[:start] + replacement + base[end:]
derived = derived.replace(
    '#include "source_engine_hull_trace_candidate.h"',
    '#include "source_registered_static_hull_trace_candidate.h"', 1)
derived = derived.replace(
    'inline uint32_t worldMixedActiveOwnedMask=0;',
    'inline uint32_t worldMixedActiveOwnedMask=0;\ninline uint64_t worldMixedObservedOverflows=0;', 1)
derived = derived.replace(
    '<<worldMixedNativeCalls<<"}\\n";',
    '<<worldMixedNativeCalls<<",\\"overflow\\":"<<worldMixedObservedOverflows<<"}\\n";', 1)
(root / "world_registered_hull_trace_services_fixture.h").write_text(derived)

probe = (root / "probe_world_engine_registered_hull.cpp").read_text()
probe = probe.replace(
    '#include "world_engine_registered_hull_fixture.h"',
    '#include "world_registered_hull_trace_services_fixture.h"', 1)
safety = r'''struct TraceSafetyObserver{
 unsigned& callbacks;
 void enumeration(const SourceServerHullRayCandidate&){++callbacks;}
 void resolved(uint64_t){++callbacks;}
 void reference(uint64_t){++callbacks;}
 void beforeClip(const SourceServerHullRayCandidate&,uint32_t,uint64_t){++callbacks;}
 void afterClip(const SourceServerHullRayCandidate&,uint32_t,uint64_t,const SourceEngineStudioHullClipResultCandidate&){++callbacks;}
 void overflow(size_t){++callbacks;}
};
void verifyRegisteredTraceSafety(){
 SourceServerHullRayCandidate ray;ray.center={1,2,3};ray.delta={4,5,6};ray.extents={1,1,1};ray.swept=true;
 unsigned callbacks=0;TraceSafetyObserver observer{callbacks};
 auto world=[&](const SourceServerHullRayCandidate&,uint32_t)->SourcePhysicsSearchTraceCandidate{++callbacks;return {};};
 auto surface=[&](uint64_t)->uint16_t{++callbacks;return 0;};
 auto predicate=[&](uintptr_t,uint32_t)->bool{++callbacks;return false;};
 auto rejected=[&](unsigned mode,const SourceServerHullRayCandidate& query){
  try{(void)sourceRegisteredStaticHullTraceCandidate(*worldScene,query,0x2081,mode,world,surface,worldMixedEntityId,predicate,observer);}
  catch(const std::runtime_error&){return;}
  throw std::runtime_error("unsupported registered hull query accepted");
 };
 for(unsigned mode:{1u,2u,4u})rejected(mode,ray);
 auto point=ray;point.isRay=true;rejected(0,point);
 auto nonswept=ray;nonswept.swept=false;rejected(3,nonswept);
 if(callbacks)throw std::runtime_error("rejected query invoked callback");
 bool unknownRejected=false;
 try{(void)worldScene->retain(UINT64_MAX);}catch(const std::runtime_error&){unknownRejected=true;}
 if(!unknownRejected)throw std::runtime_error("unknown scene identity accepted");
}
'''
needle = 'int main(int argc,char** argv){try{\n require(argc==5'
probe = probe.replace(needle, safety + '\n' + needle, 1)
probe = probe.replace(
    'require(argc==5,"expected engine or -, BSP, private permutation and disposable output");worldRealInitialize();',
    'require(argc==5,"expected engine or -, BSP, private permutation and disposable output");worldRealInitialize();verifyRegisteredTraceSafety();', 1)
(root / "probe_registered_hull_trace_services.cpp").write_text(probe)
