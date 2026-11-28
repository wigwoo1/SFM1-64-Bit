#pragma once
#include "source_bsp_static_props_candidate.h"
#include "source_studio_loose_hull_collision_asset_candidate.h"
#include "source_spatial_hull_partition_candidate.h"
#include <memory>
#include <optional>

// A completed host cache result, never inferred here from loose-file lookup.
enum class SourceStaticPropHullCacheCandidate {Unresolved,Available,KnownMissing,KnownEmpty};
struct SourceStaticPropHullModelCandidate {
    std::string name;
    uint64_t modelId=0;
    SourceStaticPropHullCacheCandidate cache=SourceStaticPropHullCacheCandidate::Unresolved;
    std::shared_ptr<const SourceStudioLooseHullCollisionAssetCandidate> asset;
};
struct SourceStaticPropHullLeaseCandidate {
    uint64_t entityId=0;
    SourceStaticPropCollisionBindingCandidate diskBinding;
    uint32_t effectiveSolidType=0;
    uint16_t partitionHandle=0xffff;
    std::optional<std::array<float,6>> physicalBounds;
    SourceStaticPropHullCacheCandidate cache=SourceStaticPropHullCacheCandidate::Unresolved;
    std::shared_ptr<const SourceStudioLooseHullCollisionAssetCandidate> asset;
};
// Immutable initial solid0/solid6 population. Leases retain the actual hull
// assets; disk ordinal identifies a prop, while the partition determines order.
// Surface resolution, collision merging and cache discovery stay with the host.
class SourceStaticPropHullSpatialCandidate {
    struct Prepared {
        std::vector<SourceStaticPropHullLeaseCandidate> leases;
        std::unordered_map<uint64_t,size_t> indices;
        std::vector<SourceSpatialPointEntryCandidate> entries;
    };
    Prepared data_;
    SourceSpatialHullPartitionCandidate partition_;
    static Prepared prepare(const SourceBspStaticPropsCandidate& props,
        const std::vector<SourceStaticPropHullModelCandidate>& models,const std::vector<uint64_t>& ids){
        if(models.size()!=props.models().size()||ids.size()!=props.records().size())throw std::runtime_error("hull population count mismatch");
        std::unordered_map<uint64_t,size_t> modelIds;
        for(size_t i=0;i<models.size();++i){const auto& m=models[i];
            if(m.name!=props.models()[i]||!m.modelId)throw std::runtime_error("hull model identity incomplete");
            switch(m.cache){
            case SourceStaticPropHullCacheCandidate::Available:if(!m.asset||!m.asset->sharedShape())throw std::runtime_error("available hull asset missing");break;
            case SourceStaticPropHullCacheCandidate::KnownMissing:case SourceStaticPropHullCacheCandidate::KnownEmpty:if(m.asset)throw std::runtime_error("absent hull cache has an asset");break;
            default:throw std::runtime_error("hull cache state unresolved or invalid");
            }
            const auto found=modelIds.emplace(m.modelId,i);if(!found.second){const auto& other=models[found.first->second];if(m.asset!=other.asset||m.cache!=other.cache)throw std::runtime_error("inconsistent shared hull model identity");}
        }
        Prepared out;out.leases.reserve(ids.size());out.entries.reserve(ids.size());
        for(size_t i=0;i<ids.size();++i){const auto& r=props.records()[i];const auto& m=models[r.model];
            if(!ids[i]||!out.indices.emplace(ids[i],i).second)throw std::runtime_error("hull entity identity duplicate or zero");
            if(r.solidType!=0&&r.solidType!=6)throw std::runtime_error("hull registration currently requires solid0/solid6");
            SourceStaticPropHullLeaseCandidate e;e.entityId=ids[i];e.diskBinding=sourceStaticPropCollisionBindingCandidate(r,i,m.modelId);e.effectiveSolidType=r.solidType;e.cache=m.cache;e.asset=m.asset;
            if(r.solidType==6){if(m.cache!=SourceStaticPropHullCacheCandidate::Available)e.effectiveSolidType=0;
                else{if(out.entries.size()>=65535)throw std::runtime_error("hull partition handle domain exhausted");e.physicalBounds=m.asset->sharedShape()->bounds(e.diskBinding.origin,e.diskBinding.angles);e.partitionHandle=uint16_t(out.entries.size());out.entries.push_back({e.entityId,0x65,*e.physicalBounds});}}
            out.leases.push_back(std::move(e));
        }
        return out;
    }
public:
    SourceStaticPropHullSpatialCandidate(const SourceBspStaticPropsCandidate& props,
        const std::vector<SourceStaticPropHullModelCandidate>& models,const std::vector<uint64_t>& ids)
        :data_(prepare(props,models,ids)),partition_(data_.entries){}
    size_t size()const{return data_.leases.size();}
    size_t registeredCount()const{return data_.entries.size();}
    const SourceStaticPropHullLeaseCandidate& registrationAt(size_t i)const{return data_.leases.at(i);}
    SourceStaticPropHullLeaseCandidate retain(uint64_t id)const{
        const auto found=data_.indices.find(id);if(found==data_.indices.end())throw std::runtime_error("unknown hull entity identity");return data_.leases[found->second];
    }
    const auto& partition()const{return partition_;}
    std::vector<uint64_t> enumerateCandidates(const SourceServerHullRayCandidate& ray,uint32_t mask=0x65,bool coarse=false,size_t stopAfter=0)const{return partition_.queryHullRay(ray,mask,coarse,stopAfter);}
};
