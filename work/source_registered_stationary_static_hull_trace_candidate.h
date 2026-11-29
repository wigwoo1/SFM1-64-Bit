#pragma once

#include "source_engine_hull_trace_candidate.h"
#include "source_registered_static_prop_hull_clip_candidate.h"
#include <cstdint>
#include <stdexcept>
#include <vector>

// Derived stationary-domain adapter; swept adapter remains unchanged.
// Synchronous x64 orchestration for an already prepared static-hull scene.
// World construction, material resolution, and animation/resource ownership
// remain with the caller. Observer callbacks are diagnostic only.
template<class WorldTrace, class SurfaceProperty, class Predicate, class Observer>
SourcePhysicsSearchTraceCandidate sourceRegisteredStationaryStaticHullTraceCandidate(
    const SourceStaticPropHullSpatialCandidate& scene,
    const SourceServerHullRayCandidate& ray,
    uint32_t mask,
    unsigned mode,
    WorldTrace&& worldTrace,
    SurfaceProperty&& surfaceProperty,
    uint64_t worldEntityId,
    Predicate&& predicate,
    Observer&& observer) {
    static_assert(sizeof(uintptr_t) == 8,
        "registered scene identities require a native x64 build");
    static_assert(sizeof(uint64_t) == sizeof(uintptr_t),
        "scene identity must not be truncated");

    if (mode != 0 && mode != 3)
        throw std::runtime_error("registered hull trace supports only modes 0 and 3");
    if (ray.isRay || ray.swept)
        throw std::runtime_error("registered hull trace requires a stationary nonray hull");

    struct Services {
        const SourceStaticPropHullSpatialCandidate& scene;
        WorldTrace& worldTrace;
        SurfaceProperty& surfaceProperty;
        uint64_t worldEntityId;
        Observer& observer;

        SourcePhysicsSearchTraceCandidate traceWorld(
            const SourceServerHullRayCandidate& queryRay, uint32_t queryMask) {
            return worldTrace(queryRay, queryMask);
        }

        std::vector<uintptr_t> enumerateCandidates(
            const SourceServerHullRayCandidate& queryRay) {
            observer.enumeration(queryRay);
            const auto identities = scene.enumerateCandidates(queryRay, 1, false, 0);
            std::vector<uintptr_t> entities;
            entities.reserve(identities.size());
            for (const uint64_t identity : identities) {
                entities.push_back(static_cast<uintptr_t>(identity));
            }
            return entities;
        }

        void candidateOverflow(size_t overflowCount) {
            observer.overflow(overflowCount);
        }

        uintptr_t resolveCollideable(uintptr_t entity) {
            const auto retained = scene.retain(static_cast<uint64_t>(entity));
            (void)retained;
            observer.resolved(static_cast<uint64_t>(entity));
            return entity;
        }

        uint32_t referenceHandle(uintptr_t entity) {
            const auto retained = scene.retain(static_cast<uint64_t>(entity));
            observer.reference(static_cast<uint64_t>(entity));
            return retained.diskBinding.referenceHandle;
        }

        SourcePhysicsSearchTraceCandidate clipToCollideable(
            const SourceServerHullRayCandidate& queryRay,
            uint32_t queryMask,
            uintptr_t entity) {
            const auto identity = static_cast<uint64_t>(entity);
            observer.beforeClip(queryRay, queryMask, identity);
            const auto clipped = sourceRegisteredStaticPropHullClipCandidate(
                scene, identity, queryRay, queryMask,
                surfaceProperty(identity), worldEntityId);
            observer.afterClip(queryRay, queryMask, identity, clipped);
            return clipped.trace;
        }
    };

    Services services{scene, worldTrace, surfaceProperty, worldEntityId, observer};
    return sourceEngineHullTraceCandidate(
        ray, mask, mode, services, static_cast<Predicate&&>(predicate));
}
