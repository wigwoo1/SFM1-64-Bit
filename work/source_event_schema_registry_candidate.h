#pragma once
#include "source_material_patch_policy_candidate.h"
// Bounded persistent event-schema policy. This is independent reconstruction,
// not the original ABI/tree layout or a file loader/listener manager. Scalar
// values must already be strings; numeric GetString conversion is not covered.
struct SourceEventSchemaDescriptorCandidate {
 std::string name;bool local=false,reliable=true;
 SourceMaterialPatchNodeCandidate fields;
};
struct SourceEventSchemaDiagnosticCandidate {
 uint32_t kind;std::string value,field,event;
};
struct SourceEventSchemaRegistryCandidate {
 std::vector<SourceEventSchemaDescriptorCandidate> descriptors;
 std::vector<SourceEventSchemaDiagnosticCandidate> diagnostics;
 static bool flag(const std::string& value){
  // Checked decimal prefix domain of original V_atoi, not standard atoi:
  // no leading-whitespace/plus handling. Hex/character/overflow are excluded.
  size_t i=0;if(i<value.size()&&value[i]=='-')++i;
  if((i<value.size()&&value[i]=='\'')||(i+1<value.size()&&value[i]=='0'&&(value[i+1]=='x'||value[i+1]=='X')))throw std::runtime_error("event flag hex/character outside checked domain");
  uint64_t magnitude=0;while(i<value.size()&&value[i]>='0'&&value[i]<='9'){
   magnitude=magnitude*10+uint64_t(value[i++]-'0');
   if(magnitude>(value.size()&&value[0]=='-'?uint64_t(0x80000000):uint64_t(INT32_MAX)))throw std::runtime_error("event flag checked integer extent");
  }return magnitude!=0;
 }
 bool registerStringSchema(const SourceMaterialPatchNodeCandidate* schema){
  if(!schema)return false;
  if(descriptors.size()==512){diagnostics.push_back({2,"","",schema->key});return false;}
  if(schema->key.empty())throw std::runtime_error("empty event names outside checked domain");
  for(const auto& field:schema->children)if(field.kind!=1&&field.kind!=0)
   throw std::runtime_error("event schema numeric GetString conversion not verified");
  size_t index=0;const auto lower=sourceMaterialPatchLowerCandidate(schema->key);
  for(;index<descriptors.size();++index)if(sourceMaterialPatchLowerCandidate(descriptors[index].name)==lower)break;
  if(index==descriptors.size()){SourceEventSchemaDescriptorCandidate d;d.name=schema->key;descriptors.push_back(std::move(d));}
  auto& d=descriptors[index];d.fields={};d.fields.key="descriptor";
  const char* types[]={"local","string","float","long","short","byte","bool","uint64"};
  for(const auto& field:schema->children){
   const auto value=field.kind==1?field.text:std::string{};
   if(field.key=="local"){d.local=flag(value);continue;}
   if(field.key=="reliable"){d.reliable=flag(value);continue;}
   uint32_t type=0;bool known=false;
   for(uint32_t i=0;i<8;++i)if(value==types[i]){type=i;known=true;break;}
   auto* destination=sourceMaterialPatchFindCandidate(d.fields,field.key,true);
   destination->kind=2;destination->bits=type;
   if(!known)diagnostics.push_back({1,value,field.key,schema->key});
  }return true;
 }
 void reset(){descriptors.clear();}
};
