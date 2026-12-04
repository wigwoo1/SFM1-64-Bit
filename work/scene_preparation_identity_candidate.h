#pragma once
#include <memory>
#include <cstdint>
class RetainedSessionSceneCandidate;
// Identity only: these tokens do not own graph, material or GPU resources.
class ScenePreparationGenerationCandidate final {
 ScenePreparationGenerationCandidate()=default;
 friend class RetainedSessionSceneCandidate;
};
class ScenePreparationSampleCandidate final {
 std::shared_ptr<const ScenePreparationGenerationCandidate> generation_;
 int32_t outputTick_,sampleTick_;
 ScenePreparationSampleCandidate(std::shared_ptr<const ScenePreparationGenerationCandidate> generation,int32_t output,int32_t sample):generation_(std::move(generation)),outputTick_(output),sampleTick_(sample){}
 friend class RetainedSessionSceneCandidate;
public:
 const auto&generation()const noexcept{return generation_;}
 int32_t outputTick()const noexcept{return outputTick_;}
 int32_t sampleTick()const noexcept{return sampleTick_;}
};
