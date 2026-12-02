#pragma once
#include "source_material_keyvalues_parser_candidate.h"
#include <optional>
// Independent owned document reader, not the engine CRT or its binary ABI.
// Admitted profile: explicit ASCII paths, ordinary small read-only files,
// one complete ASCII KeyValues root, trivia-only and single-token headers,
// and missing files. Unsupported grammar throws rather than masquerading as
// an original parse refusal. Partial/multiple-root/binary/directive grammar,
// diagnostics, numeric errno across documents and I/O races are unverified.
template<class Reader>std::optional<SourceMaterialPatchNodeCandidate> sourceGameInfoReadDocumentCandidate(Reader& reader,const std::string& path){
 std::string bytes;if(!reader.read(path,bytes))return std::nullopt;
 // Keep the existing source encoding/extent gate and complete-body parser.
 const SourceMaterialKeyValuesParserCandidate checked(bytes);(void)checked;
 size_t at=0;
 auto space=[](char c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\v'||c=='\f';};
 auto trivia=[&]{for(;;){while(at<bytes.size()&&space(bytes[at]))++at;if(at+1<bytes.size()&&bytes[at]=='/'&&bytes[at+1]=='/'){while(at<bytes.size()&&bytes[at]!='\n')++at;}else break;}};
 trivia();SourceMaterialPatchNodeCandidate root;if(at==bytes.size())return root;
 // Original LoadFromBuffer renames its preallocated empty root from the
 // first token before checking the opening brace. End of input then returns
 // true, including a lone brace token. This is not a synthetic parser failure.
 const char first=bytes[at++];
 if(first=='"'){bool closed=false;while(at<bytes.size()){char c=bytes[at++];if(c=='"'){closed=true;break;}root.key+=c;if(root.key.size()>32767)throw std::runtime_error("gameinfo header token extent");}if(!closed)throw std::runtime_error("gameinfo unterminated header");}
 else {root.key+=first;if(first!='{'&&first!='}'&&first!='=')while(at<bytes.size()&&!space(bytes[at])&&bytes[at]!='{'&&bytes[at]!='}'&&bytes[at]!='='&&bytes[at]!='"'){root.key+=bytes[at++];if(root.key.size()>32767)throw std::runtime_error("gameinfo header token extent");}}
 if(root.key=="="||(!root.key.empty()&&root.key[0]=='[')||sourceMaterialPatchLowerCandidate(root.key)=="#base"||sourceMaterialPatchLowerCandidate(root.key)=="#include")throw std::runtime_error("gameinfo header resolver required");
 trivia();if(at==bytes.size())return root;
 auto doc=sourceMaterialKeyValuesParseCandidate(bytes);if(doc.roots.size()!=1)throw std::runtime_error("one gameinfo root required");return std::move(doc.roots.front());
}
