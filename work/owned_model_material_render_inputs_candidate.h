#pragma once
#include "owned_model_material_prebind_candidate.h"
#include "retained_model_texture_inputs_candidate.h"
#include <iomanip>
#include <set>

struct OwnedModelMaterialRenderInputsCandidate {
 // Copy of the complete evaluated packet, including typed resources and model/
 // sample owner. No live store handle or mutable decoded asset cache is used.
 std::shared_ptr<const OwnedModelMaterialPrebindCandidate>packet;
 std::shared_ptr<const ModelRenderInputsCandidate>inputs;
};
inline bool ownedRenderParameterEqualCandidate(const MaterialTypedDispatchCandidate&a,const MaterialTypedDispatchCandidate&b){
 return a.created==b.created&&a.name==b.name&&a.value.numeric.typeAndMetadata==b.value.numeric.typeAndMetadata&&a.value.numeric.integer==b.value.numeric.integer&&a.value.numeric.vector==b.value.numeric.vector&&a.value.text==b.value.text&&a.matrix==b.matrix&&a.texture==b.texture;
}
inline std::string ownedRenderScalarTextCandidate(float value){std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(std::numeric_limits<float>::max_digits10)<<value;return out.str();}
// Explicit UnlitGeneric white-modulation profile. No envmap, detail, lighting,
// fog, special blend/depth flags or alpha-test route. Reject other initialized
// fields rather than borrowing stale decoded fields. This is owned renderer
// conversion, not a claim of original shader/pixel equivalence.
inline std::optional<OwnedModelMaterialRenderInputsCandidate>prepareOwnedModelMaterialRenderInputsCandidate(
 const OwnedModelMaterialPrebindCandidate&source,uint32_t mip=0)noexcept{
 try{
  if(!source.instance||!source.instance->sample()||!source.instance->source().proxyContext.knownOrdinaryModelSource()||
     (source.inputs.modelContext&&source.inputs.modelContext->hasRuntimeEntityObservation())||!modelMaterialMeshVisitsMatchCandidate(source.meshes,source.selection)||source.selection.visits.empty()||source.selection.visits.size()!=source.draw.steps.size())return {};
  // Reference values come from the existing explicit initializer, never a
  // caller-supplied baseline or a live material object. The profile is fixed.
  SourceMaterialPatchNodeCandidate root;root.key="UnlitGeneric";root.children={{"$basetexture",1,"owned/profile"}};
  MaterialObjectParameterOptionsCandidate options;options.externalSource=&root;
  MaterialObjectParameterPlanCandidate canonical;if(!materialObjectParameterPrepareCandidate(canonical,"owned/profile",4,nullptr,options)||!canonical.state)return {};
  const auto&defaults=canonical.state->material.parameters.values;
  if(defaults.size()!=68)return {};
  auto packet=std::make_shared<const OwnedModelMaterialPrebindCandidate>(source);
  ModelRenderInputsCandidate output;std::vector<RetainedModelTextureSelectionCandidate>textures;
  for(size_t visit=0;visit<packet->draw.steps.size();++visit){
   const auto&step=packet->draw.steps[visit];const auto&state=step.parameters;const auto&values=state.material.parameters.values;
   if(step.material!=packet->selection.visits[visit].material||state.material.shader!="UnlitGeneric"||values.size()<68||values.size()>255||state.srgbReturn!=0)return {};
   std::set<std::string>names;
   for(size_t n=0;n<values.size();++n){const auto&v=values[n];if(!v.created||!names.insert(v.name).second)return {};
    if(n<68){if(v.name!=defaults[n].name)return {};if(n!=0&&n!=1&&n!=5&&n!=6&&n!=7&&n!=8&&n!=62&&n!=63&&!ownedRenderParameterEqualCandidate(v,defaults[n]))return {};}
    else if(v.name.compare(0,14,"__owned_proxy_")!=0||v.matrix||v.texture.valid()||!v.value.text.empty()||((v.value.numeric.typeAndMetadata&15u)!=0&&(v.value.numeric.typeAndMetadata&15u)!=4))return {};
   }
   for(const auto&write:step.writes){const auto n=write.index;if(n>=values.size()||write.operation>9)return {};if(n<68&&n!=5&&n!=6&&n!=7&&n!=8&&n!=62&&n!=63)return {};}
   auto scalar=[&](size_t n){const auto&v=values[n];auto type=v.value.numeric.typeAndMetadata&15u;if((type!=0&&type!=4)||v.matrix||v.texture.valid()||!v.value.text.empty())throw std::runtime_error("owned scalar type");auto f=materialMatrixFloatCandidate(v.value.numeric.vector[0]);if(!std::isfinite(f))throw std::runtime_error("owned scalar finite");return f;};
   auto integer=[&](size_t n){const auto&v=values[n];if((v.value.numeric.typeAndMetadata&15u)!=4||v.matrix||v.texture.valid()||!v.value.text.empty())throw std::runtime_error("owned integer type");return v.value.numeric.integer;};
   const auto flags=integer(0),defined=integer(1);constexpr uint32_t allowed=0x800u|0x200000u;
   if((flags&~allowed)||(defined&~allowed))return {};
   const float alpha=scalar(5);if(alpha<0||alpha>1)return {};
   const auto frame=integer(7);if(frame>INT32_MAX)return {};
   if(integer(62)>1||integer(63)>1||!materialTypedTextureValidCandidate(values[6])||values[6].texture.isEnvironment())return {};
   const auto&transform=values[8];if((transform.value.numeric.typeAndMetadata&15u)!=7||!transform.matrix||transform.texture.valid()||!transform.value.text.empty())return {};
   std::array<float,16>matrix;for(size_t n=0;n<16;++n){matrix[n]=materialMatrixFloatCandidate((*transform.matrix)[n]);if(!std::isfinite(matrix[n]))return {};}
   for(size_t n:{2u,6u,8u,9u,11u,12u,13u,14u})if(matrix[n]!=0)return {};
   if(matrix[10]!=1||matrix[15]!=1)return {};
   ModelRenderMaterialCandidate material;material.source.syntax.key="UnlitGeneric";
   material.source.syntax.children={{"$alpha",ownedRenderScalarTextCandidate(alpha),{},false},{"$translucent",(flags&0x200000u)?"1":"0",{},false}};
   material.translucent=(flags&0x200000u)||alpha<1;
   material.colorSpace={integer(62)!=1,integer(63)!=1};
   material.baseTextureTransform={matrix[0],matrix[1],matrix[3],0,matrix[4],matrix[5],matrix[7],0};
   output.materials.push_back(std::move(material));textures.push_back({visit,RetainedModelTextureChannelCandidate::Base,values[6].texture,mip,frame});
  }
  // One output slot per texture-index visit, even when names/store IDs alias.
  std::set<std::tuple<uint32_t,uint32_t,uint32_t>>meshes;
  for(const auto&mesh:packet->meshes.meshes){if(mesh.materialType!=0||!meshes.emplace(mesh.body,mesh.model,mesh.mesh).second||mesh.indices.size()%3||mesh.indices.size()>UINT32_MAX-output.indices.size())return {};
   output.ranges.push_back({uint32_t(output.indices.size()),uint32_t(mesh.indices.size()),mesh.visit,mesh.body,mesh.model,mesh.mesh,-1});output.indices.insert(output.indices.end(),mesh.indices.begin(),mesh.indices.end());
  }
  auto prepared=prepareRetainedModelTextureInputsCandidate(output,textures);if(!prepared)return {};
  return OwnedModelMaterialRenderInputsCandidate{std::move(packet),std::move(prepared)};
 }catch(...){return {};}
}
