#pragma once
#include "source_gameinfo_document_reader_candidate.h"
// Owned logical composition of the explicit gameinfo reader and section lookup.
// Borrowing accessors resolve within the current owner, including after a move.
// Status2 retires the parsed owner; original dangling output pointers are never
// exposed as usable native pointers. Nonfatal diagnostic policy is caller-owned.
struct SourceGameInfoSectionsCandidate {
 uint32_t status=1;
 std::optional<SourceMaterialPatchNodeCandidate> document;
 const SourceMaterialPatchNodeCandidate* fileSystem()const{return document?sourceMaterialPatchFindConstCandidate(*document,"FileSystem"):nullptr;}
 const SourceMaterialPatchNodeCandidate* searchPaths()const{auto* fs=fileSystem();return fs?sourceMaterialPatchFindConstCandidate(*fs,"SearchPaths"):nullptr;}
};
inline std::string sourceGameInfoExplicitPathCandidate(std::string directory){
 // The original uses a260-byte buffer. This bounded profile deliberately
 // rejects unverified truncation/overflow paths instead of guessing them.
 if(directory.empty()||directory.size()>240)throw std::runtime_error("gameinfo directory extent");
 for(char& c:directory){if(static_cast<unsigned char>(c)<32||static_cast<unsigned char>(c)>126)throw std::runtime_error("gameinfo directory encoding");if(c=='/')c='\\';}
 if(directory.back()!='\\')directory+='\\';return directory+"gameinfo.txt";
}
template<class Reader>struct SourceGameInfoSectionReadCaptureCandidate {
 Reader& reader;std::string source;
 bool read(const std::string& path,std::string& bytes){auto ok=reader.read(path,bytes);if(ok)source=bytes;return ok;}
};
template<class Reader,class Diagnostic>SourceGameInfoSectionsCandidate sourceGameInfoLoadSectionsCandidate(Reader& reader,const std::string& directory,Diagnostic&& diagnostic){
 auto path=sourceGameInfoExplicitPathCandidate(directory);SourceGameInfoSectionsCandidate result;
 SourceGameInfoSectionReadCaptureCandidate<Reader> captured{reader,{}};
 result.document=sourceGameInfoReadDocumentCandidate(captured,path);
 if(!result.document){diagnostic(1,path+" is missing.");return result;}
 // The frozen reader's admitted alternatives are a complete body, trivia,
 // or a single-token header. Reuse its strict parser to distinguish an empty
 // complete body from a header; do not introduce another body/token parser.
 // Header-only input emits two parser warnings while the owner is still live.
 if(result.document->children.empty()){
  const auto& bytes=captured.source;size_t at=0;
  for(;;){while(at<bytes.size()&&(bytes[at]==' '||bytes[at]=='\t'||bytes[at]=='\r'||bytes[at]=='\n'||bytes[at]=='\v'||bytes[at]=='\f'))++at;if(at+1<bytes.size()&&bytes[at]=='/'&&bytes[at+1]=='/'){while(at<bytes.size()&&bytes[at]!='\n')++at;}else break;}
  if(at<bytes.size()){bool headerOnly=false;try{(void)sourceMaterialKeyValuesParseCandidate(bytes);}catch(const std::runtime_error&){headerOnly=true;}
   if(headerOnly){diagnostic(0,"KeyValues Error: LoadFromBuffer: missing { in file "+path+"\n");diagnostic(0,"\n");}}
 }
 if(!result.fileSystem()||!result.searchPaths()){result.document.reset();result.status=2;diagnostic(2,path+" is not a valid format.");return result;}
 result.status=0;return result;
}
