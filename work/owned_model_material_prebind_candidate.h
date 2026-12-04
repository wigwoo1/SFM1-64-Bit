#pragma once
#include "model_material_prebind_draw_candidate.h"
#include "material_owned_session_draw_candidate.h"
#include "retained_session_scene_candidate.h"
#include "model_material_mesh_visits_candidate.h"
struct OwnedModelMaterialPrebindCandidate {
 std::shared_ptr<const PreparedSessionModelInstanceCandidate>instance;
 StudioProxyPrebindPlanCandidate selection;
 ModelMaterialMeshVisitsCandidate meshes;
 MaterialOwnedSessionDrawCandidate draw;
 // Explicit caller inputs; absent modelContext inherits the checked source
 // context from instance in the prebind adapter, never an entity observation.
 MaterialProxyEvaluationInputsCandidate inputs;
};
// Separate candidate: no editor proxy admission or conversion to shader inputs.
inline std::optional<OwnedModelMaterialPrebindCandidate>captureOwnedModelMaterialPrebindCandidate(
 MaterialObjectStoreCandidate&store,const RetainedSessionSceneCandidate&owner,const PreparedSessionSceneCandidate&frame,
 std::shared_ptr<const PreparedSessionModelInstanceCandidate>instance,const Graph&graph,const SessionRenderModelCandidate&model,
 const SfmModelGeometryCandidate&geometry,const std::vector<ModelMaterialResourceBindingCandidate>&bindings,
 const std::vector<MaterialObjectStoreCandidate::SessionEntry>&overrides,const MaterialProxyEvaluationInputsCandidate&inputs,
 int phase=0,const MaterialObjectStoreCandidate::Permit&permit={},const MaterialTextureResolverCandidate&textures={})noexcept{
 static_assert(std::is_nothrow_constructible<std::optional<OwnedModelMaterialPrebindCandidate>,OwnedModelMaterialPrebindCandidate&&>::value,"owned model packet return must not throw");
 try{
  // This producer has no entity service. Do not accept injected entity state.
  if(inputs.modelContext&&inputs.modelContext->hasRuntimeEntityObservation())return {};
  auto valid=[&](){
   if(!instance||!frame.preparationIdentity||instance->sample()!=frame.preparationIdentity||!owner.ownsPreparationIdentity(instance->sample()))return false;
   validatePreparedSessionModelInstancesCandidate(frame);const auto&source=instance->source();const auto group=source.materialInputGroup;
   return group<frame.modelInstances.size()&&frame.modelInstances[group]==instance&&source.proxyContext.matches(model.id,source.guid,model.placement.asset)&&model.id==source.modelId&&model.id<graph.elements.size()&&graph.elements[model.id].id==source.guid;
  };
  if(!valid())return {};
  OwnedModelMaterialPrebindCandidate staged;staged.instance=instance;staged.inputs=inputs;
  staged.meshes=modelMaterialMeshVisitsCandidate(geometry,model.skin,model.body);
  const bool ok=withModelMaterialPrebindDrawCandidate(store,graph,model,model.placement.asset,geometry,bindings,overrides,staged.inputs,[&](const auto&view){
   if(!valid()||!modelMaterialMeshVisitsMatchCandidate(staged.meshes,view.selection))return false;staged.selection=view.selection;staged.draw=copyMaterialOwnedSessionDrawViewCandidate(view.draw);return valid();
  },phase,permit,textures);
  if(!ok)return {};
  return std::optional<OwnedModelMaterialPrebindCandidate>{std::move(staged)};
 }catch(...){return {};}
}
