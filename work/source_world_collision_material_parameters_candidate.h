#pragma once
#include "source_bsp_collision_surface_table_candidate.h"
#include "material_parameter_orchestration_candidate.h"
#include "material_get_string_candidate.h"

// Snapshot collision fields from a successfully initialized material. This
// adapter does not load files, select an error shader, or infer availability.
// Only absent or created string-valued fields are admitted by this verified
// subset. Other GetString conversions require separate composition evidence.
inline SourceBspCollisionMaterialParametersCandidate sourceWorldCollisionMaterialParametersCandidate(
    std::string name,const MaterialParameterOrchestrationCandidate& material){
    if(name.empty()||material.shader.empty())throw std::runtime_error("initialized collision material identity required");
    SourceBspCollisionMaterialParametersCandidate out;out.name=std::move(name);
    auto field=[&](const char* key)->std::optional<std::string>{
        const MaterialTypedDispatchCandidate* found=nullptr;
        for(const auto& value:material.parameters.values){
            if(value.name.find('\0')!=std::string::npos)throw std::runtime_error("collision material variable name encoding");
            if(sourceMaterialPatchLowerCandidate(value.name)!=key)continue;
            if(found)throw std::runtime_error("duplicate initialized collision material field");
            found=&value;
        }
        if(!found)return {};
        if(!found->created||(found->value.numeric.typeAndMetadata&15u)!=1u)
            throw std::runtime_error("collision material field requires a created string variable");
        MaterialGetStringInputCandidate input;input.type=1;input.text=found->value.text;
        std::string text;if(!materialGetStringCandidate(input,text))throw std::runtime_error("collision material string conversion refused");
        return text;
    };
    out.primary=field("$surfaceprop");out.secondary=field("$surfaceprop2");return out;
}
