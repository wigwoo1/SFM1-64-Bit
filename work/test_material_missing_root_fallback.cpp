#include "material_session_file_runtime_candidate.h"
#include "builtin_error_material_seed_candidate.h"
#include <iostream>

int main(){
 try{
  using Store=MaterialObjectStoreCandidate;
  Store store;std::vector<std::string>requests;
  MaterialObjectParameterOptionsCandidate options;
  options.provider=[&](const std::string&path)->std::optional<std::string>{requests.push_back(path);return {};};
  auto seed=builtinErrorMaterialSeedCandidate();Store::Source source=std::make_unique<SourceMaterialPatchNodeCandidate>(seed.source);
  Store::Id error=0;if(!store.createMaterial(seed.name,source,error)||!error)throw std::runtime_error("create separately owned builtin error material");
  MaterialSessionFileRuntimeCandidate withoutFallback(store,options);
  const std::string first="models/weapons/w_flamethrower/w_flamethrower01_blue";
  const std::string second="models/weapons/w_flamethrower/w_flamethrower_hose";
  if(withoutFallback.findMaterial(first))throw std::runtime_error("legacy no-fallback caller stays unavailable");
  MaterialSessionFileRuntimeCandidate runtime(store,options,error);
  for(const auto&name:{first,second}){
   auto one=runtime.findMaterial(name),two=runtime.findMaterial(name);
   if(!one||!two||*one!=error||*two!=error)throw std::runtime_error("root miss returns exact borrowed global error ID");
   if(store.find(name,false)!=0)throw std::runtime_error("requested missing name was not cached");
  }
  if(requests!=std::vector<std::string>{"materials/"+first+".vmt","materials/"+first+".vmt","materials/"+first+".vmt","materials/"+second+".vmt","materials/"+second+".vmt"})throw std::runtime_error("exact repeated GAME material requests");
  MaterialObjectParameterOptionsCandidate invalidOptions=options;invalidOptions.provider=[](const std::string&)->std::optional<std::string>{return std::string("not a KeyValues material");};
  MaterialSessionFileRuntimeCandidate invalidFile(store,invalidOptions,error);
  if(invalidFile.findMaterial("malformed"))throw std::runtime_error("malformed file is not treated as missing-root fallback");
  if(store.get(error)->parameterState||store.get(error)->initializationPending)throw std::runtime_error("Find fallback did not initialize global error resource");

  {
   MaterialSessionStoreBindingsCandidate bindings(store,[&](std::string_view name){return runtime.findMaterial(name);});
   if(!bindings.define(7)||!bindings.setName(7,first)||!bindings.acquire(7))throw std::runtime_error("session binding acquired fallback resource");
   if(bindings.get(7)->binding.resource!=error||store.get(error)->references.load()!=2)throw std::runtime_error("session binding retained exact fallback resource");
   if(!bindings.erase(7)||store.get(error)->references.load()!=1)throw std::runtime_error("session binding released fallback resource");
  }
  if(!store.removeAndDelete(error))throw std::runtime_error("retire test global error resource");
  if(runtime.findMaterial(first))throw std::runtime_error("stale borrowed error ID refused");
  std::cout<<"PASS missing_root_fallback_checks=16 exact_materials=2 repeated_misses_uncached=1 malformed_not_fallback=1 binding_retain_release=1 stale_id_refused=1\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
