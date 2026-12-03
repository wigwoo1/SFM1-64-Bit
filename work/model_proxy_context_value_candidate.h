#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>

struct Graph;
class SessionModelProxyContextCandidate;
inline SessionModelProxyContextCandidate readSessionModelProxyContextCandidate(const Graph&,uint32_t);

// Graph-independent, value-owned source identity. A session graph can identify
// an ordinary DmeGameModel source, but it cannot observe the later runtime
// IClientRenderable or its GetBaseEntity() result.
class SessionModelProxyContextCandidate {
    uint32_t model_=UINT32_MAX;
    std::array<char,16>guid_{};
    std::string asset_;
    bool ordinaryModelSource_=false;
    friend SessionModelProxyContextCandidate readSessionModelProxyContextCandidate(const Graph&,uint32_t);
public:
    SessionModelProxyContextCandidate()=default;
    bool knownOrdinaryModelSource()const noexcept{return ordinaryModelSource_;}
    // Entity state is runtime data and is never inferred from the DMX graph.
    std::optional<bool>gameEntityPresent()const noexcept{return {};}
    uint32_t model()const noexcept{return model_;}
    const std::array<char,16>&guid()const noexcept{return guid_;}
    const std::string&asset()const noexcept{return asset_;}
    bool matches(uint32_t model,const std::array<char,16>&guid,const std::string&asset)const noexcept{
        return ordinaryModelSource_&&model_==model&&guid_==guid&&asset_==asset;
    }
};

// A per-draw binding, distinct from a bare source snapshot. The target identity
// must match at construction. Store frames own a copy, never a caller pointer.
class MaterialModelProxyBindContextCandidate {
    SessionModelProxyContextCandidate source_;
    std::optional<bool>gameEntityPresent_;
public:
    MaterialModelProxyBindContextCandidate()=default;
    static std::optional<MaterialModelProxyBindContextCandidate>checked(
            const SessionModelProxyContextCandidate&source,uint32_t model,
            const std::array<char,16>&guid,const std::string&asset,
            std::optional<bool>runtimeGameEntityPresent=std::nullopt){
        if(!source.matches(model,guid,asset))return {};
        // This is a trusted per-draw input from the caller, never inferred
        // from the session graph. Controlled tests may inject fixture values.
        MaterialModelProxyBindContextCandidate out;out.source_=source;out.gameEntityPresent_=runtimeGameEntityPresent;return out;
    }
    bool verifiedModelSourceWithoutGameEntity()const noexcept{
        return source_.knownOrdinaryModelSource()&&gameEntityPresent_==std::optional<bool>(false);
    }
    std::optional<bool>gameEntityPresent()const noexcept{return gameEntityPresent_;}
    bool hasRuntimeEntityObservation()const noexcept{return gameEntityPresent_.has_value();}
    const SessionModelProxyContextCandidate&source()const noexcept{return source_;}
};
