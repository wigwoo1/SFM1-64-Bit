#pragma once
#include "material_object_store_candidate.h"
#include <optional>
#include <type_traits>
// Exact evaluated CPU values. No callback view, store pointer, graph pointer or
// GPU handle is retained. Typed texture references retain their shared resource.
struct MaterialOwnedSessionDrawStepCandidate {
 // Historical source key only; it is not a callable material/store handle.
 MaterialObjectStoreCandidate::Id material=0;
 MaterialObjectParameterStateCandidate parameters;
 std::vector<MaterialProxyWriteCandidate>writes;
 std::array<uint32_t,7>forwardValues{};
};
struct MaterialOwnedSessionDrawCandidate {
 std::vector<MaterialOwnedSessionDrawStepCandidate>steps;
};
// Call only while the source callback view is valid. Throwing copies are
// handled by the enclosing store transaction, before it publishes success.
inline MaterialOwnedSessionDrawCandidate copyMaterialOwnedSessionDrawViewCandidate(const MaterialObjectStoreCandidate::SessionDrawView&view){
 MaterialOwnedSessionDrawCandidate staged;staged.steps.reserve(view.steps.size());
 for(const auto&step:view.steps){if(!step.parameters||!step.writes)throw std::runtime_error("owned material draw view incomplete");staged.steps.push_back({step.material,*step.parameters,*step.writes,step.forwardValues});}
 return staged;
}
inline std::optional<MaterialOwnedSessionDrawCandidate>captureMaterialOwnedSessionDrawCandidate(
 MaterialObjectStoreCandidate&store,const std::vector<MaterialObjectStoreCandidate::SessionEntry>&overrides,
 const std::vector<MaterialObjectStoreCandidate::SessionDrawStep>&steps,int phase=0,
 const MaterialObjectStoreCandidate::Permit&permit={},const MaterialTextureResolverCandidate&textures={})noexcept{
 // A successful store commit must not be followed by a throwing output copy.
 static_assert(std::is_nothrow_constructible<std::optional<MaterialOwnedSessionDrawCandidate>,MaterialOwnedSessionDrawCandidate&&>::value,"owned draw return must not throw after store commit");
 try{
  MaterialOwnedSessionDrawCandidate staged;
  const bool ok=store.withSessionDrawSteps(overrides,steps,[&](const auto&view){
   staged=copyMaterialOwnedSessionDrawViewCandidate(view);
   return true;
  },phase,permit,textures);
  if(!ok)return {};
  return std::optional<MaterialOwnedSessionDrawCandidate>{std::move(staged)};
 }catch(...){return {};}
}
