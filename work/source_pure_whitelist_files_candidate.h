#pragma once
#include "source_material_keyvalues_parser_candidate.h"
#include <stdexcept>
#include <string>
#include <utility>

// Owned plain-file input for the verified pure-whitelist rule owner. The caller
// owns/reuses the KeyValues root and separately decides whether to parse rules.
// The borrowed reader performs actual read-only I/O and interprets path IDs.
// Admitted files contain one well-formed ASCII root, no directives/conditions.
// Missing/zero-byte files return false and preserve the caller input. General
// malformed/multi-root/binary/partial-read and filesystem policies are separate.
template<class Reader>bool sourcePureWhitelistReadFileCandidate(Reader& files,const std::string& filename,const char* pathId,SourceMaterialPatchNodeCandidate& root){
 std::string bytes;if(!files.read(filename,pathId,bytes)||bytes.empty())return false;
 // The original file overload binds strlen after appending two terminators.
 auto at=bytes.find(char(0));if(at!=std::string::npos)bytes.resize(at);
 auto document=sourceMaterialKeyValuesParseCandidate(bytes);
 if(document.roots.size()!=1)throw std::invalid_argument("single whitelist root required by verified file profile");
 root=std::move(document.roots.front());return true;
}
inline void sourcePureWhitelistClearFileInputCandidate(SourceMaterialPatchNodeCandidate& root){
 // The actual Clear preserves the root name and clears its children/type.
 root.children.clear();root.kind=0;
}
