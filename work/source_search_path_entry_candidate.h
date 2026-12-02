#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <stdexcept>
#include <string>
// Logical owned64 setup state, NOT the original32 binary layout. Original
// offset+C is a512-byte mod-path OUTPUT BUFFER, not a flag (total524 bytes).
// Borrowed service/input pointers retain their actual native width here.
struct SourceSearchPathEntryContextCandidate {
 const char* directory=nullptr;const char* language=nullptr;void* filesystem=nullptr;
 std::array<char,512> modPath{};
};
inline std::string sourceSearchEntryLowerCandidate(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
inline void sourceSearchEntryCheckCandidate(const std::string& s){if(s.empty()||s.size()>220)throw std::runtime_error("search entry extent");for(unsigned char c:s)if(c<32||c>126||c=='|'||c=='*'||c=='?')throw std::runtime_error("search entry encoding/token");}
template<class Filesystem>void sourceSearchPathEntryCandidate(SourceSearchPathEntryContextCandidate& context,bool& firstGame,const std::string& base,const std::string& input,const std::string& id,bool lowViolence,bool temporaryContent,Filesystem& filesystem){
 sourceSearchEntryCheckCandidate(base);sourceSearchEntryCheckCandidate(input);sourceSearchEntryCheckCandidate(id);
 if(!context.filesystem||context.filesystem!=filesystem.identity())throw std::runtime_error("search entry borrowed service identity");
 auto path=std::filesystem::path(input);if(!std::filesystem::path(base).is_absolute()||path.filename().empty()||(path.has_root_name()!=path.has_root_directory()))throw std::runtime_error("search path root/trailing separator outside profile");
 for(const auto& part:path)if(part=="."||part=="..")throw std::runtime_error("search dot components outside profile");
 if(!path.is_absolute())path=std::filesystem::path(base)/path;
 auto absolute=path.lexically_normal().make_preferred().string();sourceSearchEntryCheckCandidate(absolute);
 const bool game=sourceSearchEntryLowerCandidate(id)=="game";
 if(game){
  if(context.language){std::string language=context.language;if(language.empty()||language.size()>32)throw std::runtime_error("search language extent");for(unsigned char c:language)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))throw std::runtime_error("search language encoding");
   filesystem.add(absolute+"_"+language,"GAME",1);
   if(!filesystem.isSteam()){auto lower=sourceSearchEntryLowerCandidate(absolute);auto at=lower.find("\\game\\");if(at!=std::string::npos)filesystem.add(absolute.substr(0,at)+"\\localization\\"+absolute.substr(at+6)+"_"+language,"GAME",1);}
  }
  if(lowViolence)filesystem.add(absolute+"_lv",id,1);
  if(temporaryContent)filesystem.add(absolute+"_tempcontent",id,1);
  if(firstGame){firstGame=false;filesystem.add(absolute,"MOD",1);context.modPath.fill(0);std::copy(absolute.begin(),absolute.end(),context.modPath.begin());}
  filesystem.add(absolute+"\\bin","GAMEBIN",1);
 }
 filesystem.add(absolute,id,1);
}
