#pragma once
#include "source_studio_loose_collision_asset_candidate.h"
#include "source_phy_hull_trace_candidate.h"

// Immutable lease for a supported, explicitly available loose MDL/PHY pair.
// Missing archive providers and included-model resolution are intentionally
// outside this owner's contract. Constructing it publishes no partial asset.
class SourceStudioLooseHullCollisionAssetCandidate {
    SourceStudioPhysicsContentsCandidate studio_;
    std::shared_ptr<const SourcePhyHullTraceCandidate> shape_;
    std::filesystem::path source_;
public:
    SourceStudioLooseHullCollisionAssetCandidate(
        const std::vector<uint8_t>& mdl,
        const SourceStudioCollisionReadCandidate& read)
        : studio_(mdl) {
        uint32_t includes=0;
        std::memcpy(&includes,mdl.data()+336,4);
        if(includes)throw std::runtime_error("hull collision included-model resolution required");
        if(read.kind!=SourceStudioCollisionReadKindCandidate::Bytes)
            throw std::runtime_error("hull collision bytes must be explicitly available");
        if(read.source.empty())throw std::runtime_error("hull collision source identity required");
        if(read.bytes.empty())throw std::runtime_error("hull collision bytes are empty");

        // Parse into a temporary first; members are assigned only after every
        // validation succeeds, so callers never observe a partial lease.
        auto parsed=std::make_shared<const SourcePhyHullTraceCandidate>(read.bytes);
        auto source=read.source;
        shape_=std::move(parsed);
        source_=std::move(source);
    }
    const SourceStudioPhysicsContentsCandidate& studio()const{return studio_;}
    const std::shared_ptr<const SourcePhyHullTraceCandidate>& sharedShape()const{return shape_;}
    const std::filesystem::path& source()const{return source_;}
};
