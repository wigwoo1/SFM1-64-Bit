#pragma once
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>

// Independent effective policy over the existing typed rule owner. The paths
// service and rules borrow the SAME filesystem context, which outlives both.
// No original binary layout, retained callback ownership or map-start claim.
inline std::string sourcePureWhitelistPathFoldCandidate(std::string value){
 for(auto& c:value){if(c=='/')c='\\';else if(c>='A'&&c<='Z')c=char(c-'A'+'a');}return value;
}
inline bool sourcePureWhitelistRestrictedPrefixCandidate(const std::string& input){
 auto value=sourcePureWhitelistPathFoldCandidate(input);
 for(const char* name:{"sound","models","materials"}){std::string prefix(name);if(value.size()>prefix.size()&&value.compare(0,prefix.size(),prefix)==0&&value[prefix.size()]=='\\')return true;}
 return false;
}
template<class Files>class SourcePureWhitelistDirectoryPathsCandidate {
 Files& files;
public:
 explicit SourcePureWhitelistDirectoryPathsCandidate(Files& context):files(context){}
 Files& borrowedFilesystem()const noexcept{return files;}
 // Admitted provider profile: one absolute directory root, ASCII paths shorter
 // than512 bytes, no archive paths/links/canonicalization/path-ID restriction.
 // Like the real conversion, this maps a search-root prefix without testing
 // existence. Failure retains the copied input; success yields folded slashes.
 bool relativeFromAbsolute(const std::string& input,std::string& output)const{
  if(input.size()>=512||input.find(char(0))!=std::string::npos)throw std::invalid_argument("path outside verified directory profile");
  output=input.substr(0,259);if(input.empty())return false;
  auto value=sourcePureWhitelistPathFoldCandidate(input),root=sourcePureWhitelistPathFoldCandidate(files.root.string());
  if(root.empty()||root.back()!='\\')root+='\\';
  if(value.compare(0,root.size(),root)!=0)return false;
  output=value.substr(root.size(),259);return true;
 }
};
template<class Rules,class Paths>class SourcePureWhitelistPolicyCandidate {
 const Rules& rules;Paths& paths;
public:
 SourcePureWhitelistPolicyCandidate(const Rules& owner,Paths& resolver):rules(owner),paths(resolver){
  if(std::addressof(rules.borrowedFilesystem())!=std::addressof(paths.borrowedFilesystem()))throw std::invalid_argument("whitelist filesystem identities differ");
 }
 const typename Rules::Rule* lookup(const std::string& input)const{
  auto relative=input.substr(0,259);
  bool absolute=!relative.empty()&&(relative[0]=='/'||relative[0]=='\\'||(relative.size()>1&&relative[1]==':'));
  if(absolute&&!paths.relativeFromAbsolute(input,relative))return nullptr;
  if(relative.empty())return nullptr;
  if(relative.back()=='/'||relative.back()=='\\'){
   // Original directory extraction starts before the final character. A
   // trailing separator therefore queries the PARENT directory's wildcards.
   // Preserve exact-key matching against the unmodified full path as well.
   auto full=sourcePureWhitelistPathFoldCandidate(relative);
   auto at=full.size()>1?full.find_last_of('\\',full.size()-2):std::string::npos;
   auto directory=at==std::string::npos?std::string():full.substr(0,at+1);
   const typename Rules::Rule* winner=nullptr;
   for(auto* rule:rules.records()){
    auto key=sourcePureWhitelistPathFoldCandidate(rule->key);
    bool eligible=(rule->category==0&&key==full)||(rule->category==2&&!directory.empty()&&key==directory)||(rule->category==1&&!key.empty()&&directory.compare(0,key.size(),key)==0);
    if(eligible&&(!winner||rule->sequence>winner->sequence))winner=rule;
   }
   return winner;
  }
  return rules.lookupRelative(relative);
 }
 bool diskAllowed(const std::string& input)const{
  if(rules.allFilesMode())return !sourcePureWhitelistRestrictedPrefixCandidate(input);
  auto* rule=lookup(input);return !rule||rule->disk;
 }
 bool crcRequired(const std::string& input)const{
  if(rules.allFilesMode())return false;
  auto* rule=lookup(input);return rule&&rule->crc;
 }
};
