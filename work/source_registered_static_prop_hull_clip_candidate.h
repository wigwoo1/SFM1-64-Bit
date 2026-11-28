#pragma once
#include "source_static_prop_hull_spatial_candidate.h"
#include "source_engine_studio_hull_clip_candidate.h"

// Clip an already registered available hull. Surface properties and world
// identity are resolved host inputs, not guesses from the on-disk MDL cache.
// The lease keeps both shape and parsed contents alive for the entire call.
// Disabled/nonsolid props are excluded by registration, not silently clipped.
template<class ContentsObserver>
SourceEngineStudioHullClipResultCandidate sourceRegisteredStaticPropHullClipCandidate(
    const SourceStaticPropHullSpatialCandidate& scene,uint64_t entityId,
    const SourceServerHullRayCandidate& ray,uint32_t mask,uint16_t surfaceProperty,
    uint64_t worldEntityId,ContentsObserver&& observeContents){
    const auto lease=scene.retain(entityId);
    if(lease.effectiveSolidType!=6||lease.cache!=SourceStaticPropHullCacheCandidate::Available||
       !lease.physicalBounds||lease.partitionHandle==0xffff||!lease.asset||!lease.asset->sharedShape())
        throw std::runtime_error("hull clip requires a registered available prop");
    SourceEngineStudioHullClipParametersCandidate p;
    p.origin=lease.diskBinding.origin;p.angles=lease.diskBinding.angles;
    p.mask=mask;p.solidFlags=lease.diskBinding.solidFlags;p.referenceHandle=lease.diskBinding.referenceHandle;
    p.surfaceProperty=surfaceProperty;p.worldEntityId=worldEntityId;
    return sourceEngineStudioHullClipCandidate(lease.asset->sharedShape().get(),lease.asset->studio(),ray,p,observeContents);
}
inline SourceEngineStudioHullClipResultCandidate sourceRegisteredStaticPropHullClipCandidate(
    const SourceStaticPropHullSpatialCandidate& scene,uint64_t entityId,
    const SourceServerHullRayCandidate& ray,uint32_t mask,uint16_t surfaceProperty,uint64_t worldEntityId){
    return sourceRegisteredStaticPropHullClipCandidate(scene,entityId,ray,mask,surfaceProperty,worldEntityId,[](uint32_t,uint32_t){});
}
