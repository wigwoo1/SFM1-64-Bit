#pragma once
#include "source_event_schema_registry_candidate.h"
#include "source_keyvalues_int32_string_candidate.h"
// Successful int32/string/block registration; original node-to-string mutation
// is visible on the temporary input. Preserve original null/limit-before-lookup
// behavior before converting any values. File loading/listeners are separate.
inline bool sourceEventSchemaRegisterInt32Candidate(SourceEventSchemaRegistryCandidate& registry,SourceMaterialPatchNodeCandidate* schema){
 if(!schema||registry.descriptors.size()==512)return registry.registerStringSchema(schema);
 for(const auto& field:schema->children)if(field.kind>2)throw std::runtime_error("event schema field outside checked int32/string domain");
 for(auto& field:schema->children)(void)sourceKeyValuesInt32GetStringCandidate(field,nullptr,"");
 return registry.registerStringSchema(schema);
}
