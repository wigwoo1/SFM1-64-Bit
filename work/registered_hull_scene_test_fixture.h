#pragma once
#include "source_static_prop_hull_spatial_candidate.h"
#include <fstream>
#include <memory>
// Explicit completed-cache manifest from accepted private native fixtures.
// This test loader performs no production missing/cache state inference.
inline std::unique_ptr<SourceStaticPropHullSpatialCandidate> registeredHullSceneFixture(const char* bsp,const char* manifestPath){
    SourceBspStaticPropsCandidate props(readBinaryAssetCandidate(bsp));
    std::ifstream manifest(manifestPath);if(!manifest)throw std::runtime_error("hull manifest read");
    std::vector<SourceStaticPropHullModelCandidate>models;std::vector<uint64_t>ids;
    for(size_t i=0;i<props.models().size();++i){std::string name,mdl,phy,cache;
        if(!std::getline(manifest,name)||!std::getline(manifest,mdl)||!std::getline(manifest,phy)||!std::getline(manifest,cache))throw std::runtime_error("hull manifest truncated");
        SourceStaticPropHullModelCandidate m;m.name=name;m.modelId=((uint64_t(i)+1)<<32)|0x12345678u;m.cache=static_cast<SourceStaticPropHullCacheCandidate>(std::stoul(cache));
        if(m.cache==SourceStaticPropHullCacheCandidate::Available)m.asset=std::make_shared<const SourceStudioLooseHullCollisionAssetCandidate>(readBinaryAssetCandidate(mdl),SourceStudioCollisionReadCandidate{SourceStudioCollisionReadKindCandidate::Bytes,phy,readBinaryAssetCandidate(phy)});
        models.push_back(std::move(m));
    }
    if(manifest.peek()!=std::char_traits<char>::eof())throw std::runtime_error("hull manifest trailing data");
    for(size_t i=0;i<props.records().size();++i)ids.push_back(((uint64_t(i)+1)<<32)|0xdecafbadu);
    return std::make_unique<SourceStaticPropHullSpatialCandidate>(props,models,ids);
}
