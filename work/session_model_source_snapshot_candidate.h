#pragma once
#include "session_render_scene_candidate.h"
#include "scene_material_inputs_candidate.h"
#include "clip_hierarchy.h"

// Owned source identity for one original session-model/material-input group.
// This is graph identity only; it contains no observation of a runtime entity.
struct SessionModelSourceSnapshotCandidate {
    uint32_t modelId=UINT32_MAX;
    std::array<char,16> guid{};
    std::string asset;
    size_t materialInputGroup=SIZE_MAX;
    SessionModelProxyContextCandidate proxyContext;
};

inline std::vector<SessionModelSourceSnapshotCandidate> captureSessionModelSourceSnapshotsCandidate(
        const Graph&graph,const std::vector<SessionRenderModelCandidate>&models,
        const SceneMaterialInputsCandidate&materialInputs){
    if(materialInputs.size()!=models.size())
        throw std::runtime_error("session model/material input group count mismatch");
    std::vector<SessionModelSourceSnapshotCandidate> snapshots;
    snapshots.reserve(models.size());
    for(size_t group=0;group<models.size();++group){
        const auto&model=models[group];
        if(model.id>=graph.elements.size())
            throw std::runtime_error("session model source index outside graph");
        const auto&element=graph.elements[model.id];
        if(element.type>=graph.strings.size()||graph.strings[element.type]!="DmeGameModel")
            throw std::runtime_error("session model source type mismatch");
        const auto*name=namedAttribute(graph,element,"modelName");
        if(!name||name->type!=5||name->values.size()!=1||name->values.front().text.empty()||
           name->values.front().text.find('\0')!=std::string::npos)
            throw std::runtime_error("session model source asset schema");
        const auto&asset=name->values.front().text;
        if(asset!=model.placement.asset)
            throw std::runtime_error("session model source asset mismatch");

        const auto&guid=element.id;
        const auto current=readSessionModelProxyContextCandidate(graph,model.id);
        const auto&captured=model.proxyContext;
        if(current.knownOrdinaryModelSource()){
            if(!current.matches(model.id,guid,asset)||!captured.matches(model.id,guid,asset))
                throw std::runtime_error("session model ordinary source context mismatch");
        }else if(captured.knownOrdinaryModelSource()){
            throw std::runtime_error("session model exceptional source context mismatch");
        }
        snapshots.push_back({model.id,guid,asset,group,captured});
    }
    return snapshots;
}
