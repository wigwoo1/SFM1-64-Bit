#pragma once
#include "scene_preparation_identity_candidate.h"
#include "session_model_source_snapshot_candidate.h"
class RetainedSessionSceneCandidate;
// Immutable admitted model provenance. This owns no runtime entity and cannot
// infer entity absence from a session model. GPU resources have separate owners.
class PreparedSessionModelInstanceCandidate final {
 std::shared_ptr<const ScenePreparationSampleCandidate> sample_;
 SessionModelSourceSnapshotCandidate source_;
 PreparedSessionModelInstanceCandidate(std::shared_ptr<const ScenePreparationSampleCandidate>sample,const SessionModelSourceSnapshotCandidate&source):sample_(std::move(sample)),source_(source){}
 friend class RetainedSessionSceneCandidate;
public:
 const auto&sample()const noexcept{return sample_;}
 const auto&source()const noexcept{return source_;}
 std::optional<bool>gameEntityPresent()const noexcept{return {};}
};
