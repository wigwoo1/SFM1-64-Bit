#pragma once
#include "source_material_keyvalues_parser_candidate.h"

// Plain, well-formed ASCII files for the voice loader. File service and parsed
// data stay host-owned; directives/conditions and malformed recovery unverified.
struct SourceVoiceKeyValuesFileCandidate {
    bool loaded=false;
    SourceMaterialKeyValuesDocumentCandidate document;
    template<class Files> void load(Files& files,const std::string& filename) {
        document={};SourceMaterialPatchNodeCandidate root;root.key="VoiceCommands";
        document.roots.push_back(std::move(root));loaded=false;
        std::string bytes;if(!files.read(filename,bytes)||bytes.empty())return;
        loaded=true;auto nul=bytes.find(char(0));if(nul!=std::string::npos)bytes.resize(nul);
        if(!bytes.empty())document=sourceMaterialKeyValuesParseCandidate(bytes);
    }
};
