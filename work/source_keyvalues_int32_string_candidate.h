#pragma once
#include "source_material_patch_policy_candidate.h"
#include <charconv>
#include <system_error>
// Checked KeyValues GetString subset: block/default, string and signed int32.
// Mutates int32 nodes exactly at conversion time; children/union bits survive.
// Numeric formatting is deliberately independent of the host locale.
inline const char* sourceKeyValuesInt32GetStringCandidate(SourceMaterialPatchNodeCandidate& root,const char* key,const char* fallback){
 auto* n=sourceMaterialPatchFindCandidate(root,key?key:"",false);
 if(!n||n->kind==0)return fallback;
 if(n->kind==1)return n->text.c_str();
 if(n->kind!=2)throw std::runtime_error("KeyValues GetString type outside checked int32 domain");
 int32_t value;std::memcpy(&value,&n->bits,sizeof(value));
 char storage[16];auto converted=std::to_chars(storage,storage+sizeof(storage),value);
 if(converted.ec!=std::errc{})throw std::runtime_error("int32 text conversion failed");
 n->text.assign(storage,converted.ptr);n->kind=1;return n->text.c_str();
}
