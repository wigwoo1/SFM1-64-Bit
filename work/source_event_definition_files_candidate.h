#pragma once
#include "source_event_schema_int32_candidate.h"
#include "source_material_keyvalues_parser_candidate.h"
// Independently reconstructed, bounded plain-file event loading. Provider reads
// bytes without modifying input files. No original runtime or binary ABI.
// Directives/conditions, malformed grammar, file races and post-reset ID reuse
// remain outside this component's verified domain.
struct SourceEventDefinitionFilesCandidate {
 SourceEventSchemaRegistryCandidate schemas;
 std::vector<std::string> filenames;
 template<class Provider> uint32_t load(const std::string& filename,Provider& provider){
  if(std::find(filenames.begin(),filenames.end(),filename)==filenames.end())filenames.push_back(filename);
  std::string bytes;if(!provider.read(filename,bytes)||bytes.empty())return 0;
  // Original file overload appends NULs then binds strlen, not file length.
  auto nul=bytes.find(char(0));if(nul!=std::string::npos)bytes.resize(nul);
  auto parsed=sourceMaterialKeyValuesParseCandidate(bytes);
  // Only the first root's immediate block children are event definitions.
  if(!parsed.roots.empty())for(auto& schema:parsed.roots.front().children)
   if(schema.kind==0)(void)sourceEventSchemaRegisterInt32Candidate(schemas,&schema);
  return uint32_t(schemas.descriptors.size());
 }
 // Caller must retire composed listener memberships before resetting schemas.
 void reset(){schemas.reset();filenames.clear();}
};
