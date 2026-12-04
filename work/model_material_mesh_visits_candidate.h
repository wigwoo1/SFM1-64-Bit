#pragma once
#include "sfm_model_geometry.h"
#include "model_body_selection_candidate.h"
#include "studio_proxy_prebind_selection_candidate.h"
#include <map>
#include <tuple>

// Decoded topology only. Own it before invoking external proxy/permit callbacks.
// Mesh order is the renderer's decoded order; visits use Studio's body/mesh order.
struct ModelMaterialMeshVisitCandidate {
 uint32_t body=0,model=0,mesh=0,textureIndex=0,visit=0;
 int32_t materialType=0;
 std::vector<uint32_t>indices;
};
struct ModelMaterialMeshVisitsCandidate {
 std::vector<uint32_t>visitTextures;
 std::vector<ModelMaterialMeshVisitCandidate>meshes;
};
inline ModelMaterialMeshVisitsCandidate modelMaterialMeshVisitsCandidate(
 const SfmModelGeometryCandidate&geometry,uint32_t skin,uint32_t body){
 if(skin>INT32_MAX||body>INT32_MAX||geometry.materials.names.size()>32768||geometry.materials.skins.empty()||geometry.meshes.size()>(1u<<20))throw std::runtime_error("material mesh selection domain");
 const auto selected=modelBodySelectionCandidate(body,geometry.bodyModelCounts,geometry.bodyBases);
 const auto&family=geometry.materials.skins[skin<geometry.materials.skins.size()?skin:0];
 using Key=std::tuple<uint32_t,uint32_t,uint32_t>;
 std::map<Key,const SfmModelMeshGeometryCandidate*>ordered;
 for(const auto&mesh:geometry.meshes){
  if(mesh.body>=selected.size()||mesh.model>=geometry.bodyModelCounts[mesh.body]||mesh.material<0||size_t(mesh.material)>=family.size()||!ordered.emplace(Key{mesh.body,mesh.model,mesh.mesh},&mesh).second)throw std::runtime_error("material mesh identity");
 }
 ModelMaterialMeshVisitsCandidate out;std::map<uint32_t,uint32_t>visits;
 for(const auto&entry:ordered){const auto&mesh=*entry.second;if(mesh.model!=selected[mesh.body])continue;
  const auto texture=family[size_t(mesh.material)];if(texture>=geometry.materials.names.size())throw std::runtime_error("material mesh texture index");
  if(!visits.count(texture)){visits.emplace(texture,uint32_t(out.visitTextures.size()));out.visitTextures.push_back(texture);}
 }
 for(const auto&mesh:geometry.meshes){if(mesh.model!=selected[mesh.body])continue;const auto texture=family[size_t(mesh.material)];
  ModelMaterialMeshVisitCandidate record{mesh.body,mesh.model,mesh.mesh,texture,visits.at(texture),mesh.materialType,{}};
  if(mesh.triangles.size()>UINT32_MAX/3)throw std::runtime_error("material mesh index overflow");
  record.indices.reserve(mesh.triangles.size()*3);
  for(const auto&triangle:mesh.triangles)for(auto index:triangle){if(index>=geometry.geometry.vertices.size())throw std::runtime_error("material mesh vertex index");record.indices.push_back(index);}
  out.meshes.push_back(std::move(record));
 }
 return out;
}
inline bool modelMaterialMeshVisitsMatchCandidate(const ModelMaterialMeshVisitsCandidate&meshes,const StudioProxyPrebindPlanCandidate&selection)noexcept{
 if(meshes.visitTextures.size()!=selection.visits.size())return false;
 for(size_t n=0;n<selection.visits.size();++n)if(selection.visits[n].textureIndex!=meshes.visitTextures[n]||!selection.visits[n].material)return false;
 for(const auto&mesh:meshes.meshes)if(mesh.visit>=meshes.visitTextures.size()||mesh.textureIndex!=meshes.visitTextures[mesh.visit])return false;
 return true;
}
