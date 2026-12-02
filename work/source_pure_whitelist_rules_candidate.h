#pragma once
#include "source_material_patch_policy_candidate.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

// Independent native rule owner, not the original C++ ABI or complete sv_pure.
// Admitted input: immediate narrow-string KeyValues, ASCII relative paths,
// successful serialized allocation, distinct keys in each rule category.
// Filesystem is BORROWED and outlives this owner. File loading, absolute path
// conversion, CRC caching, effective all-files wrappers and map startup are
// separate services; lookupRelative deliberately does not simulate them.
template<class Memory,class Filesystem>class SourcePureWhitelistRulesCandidate {
public:
 struct Rule {char* key=nullptr;uint16_t sequence=0;uint8_t category=0;bool disk=false,crc=false;};
private:
 Memory& memory;Filesystem& files;std::vector<Rule*> rules;uint16_t sequence=0;bool all=false;
 static std::string lower(std::string value){for(auto& c:value)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return value;}
 static std::string path(std::string value){if(value.find(char(0))!=std::string::npos)throw std::invalid_argument("embedded NUL outside verified path profile");value.resize(std::min<size_t>(value.size(),259));std::replace(value.begin(),value.end(),'/','\\');return value;}
 static std::string directory(const std::string& value){auto at=value.find_last_of('\\');return at==std::string::npos?std::string():value.substr(0,at+1);}
 void clear(){for(auto* r:rules){memory.release(r->key);r->~Rule();memory.release(r);}rules.clear();}
public:
 SourcePureWhitelistRulesCandidate(Memory& allocator,Filesystem& filesystem):memory(allocator),files(filesystem){}
 SourcePureWhitelistRulesCandidate(const SourcePureWhitelistRulesCandidate&)=delete;
 SourcePureWhitelistRulesCandidate&operator=(const SourcePureWhitelistRulesCandidate&)=delete;
 ~SourcePureWhitelistRulesCandidate(){clear();}
 Filesystem& borrowedFilesystem()const noexcept{return files;}
 uint16_t nextSequence()const noexcept{return sequence;}
 bool allFilesMode()const noexcept{return all;}
 const std::vector<Rule*>& records()const noexcept{return rules;}
 void clearForAllFiles(){clear();all=true;}
 template<class Diagnostics>void parse(const SourceMaterialPatchNodeCandidate& root,Diagnostics& diagnostics){
  for(const auto& node:root.children){
   if(node.kind==0)continue;
   if(node.kind!=1)throw std::invalid_argument("non-string whitelist value outside verified profile");
   auto name=path(node.key);bool steam=false,disk=false,crc=false;
   for(size_t start=0;start<node.text.size();){
    auto end=node.text.find('+',start);if(end==std::string::npos)end=node.text.size();
    auto token=node.text.substr(start,end-start),folded=lower(token);
    if(!token.empty()){
     if(folded=="from_steam")steam=true;
     else if(folded=="allow_from_disk")disk=true;
     else if(folded=="check_crc")crc=true;
     else diagnostics("Unknown modifier in whitelist file: "+token+".\n");
    }
    start=end+1;
   }
   if(steam&&(disk||crc)){disk=crc=false;diagnostics("Whitelist: from_steam not compatible with other modifiers (used on "+name+").\n");diagnostics("           Other markers removed.\n");}
   const auto dir=directory(name),base=name.substr(dir.size());
   const uint8_t category=base=="..."?1:base=="*.*"?2:0;const auto key=category?dir:name;
   for(auto* r:rules)if(r->category==category&&lower(r->key)==lower(key))throw std::invalid_argument("duplicate whitelist key; original fatal-error route not reconstructed");
   auto* storage=memory.allocate(sizeof(Rule));if(!storage)throw std::bad_alloc();auto* rule=new(storage)Rule{};
   try{rule->key=static_cast<char*>(memory.allocate(key.size()+1));if(!rule->key)throw std::bad_alloc();std::memcpy(rule->key,key.c_str(),key.size()+1);rule->sequence=sequence;rule->category=category;rule->disk=disk;rule->crc=crc;rules.push_back(rule);}
   catch(...){if(rule->key)memory.release(rule->key);rule->~Rule();memory.release(rule);throw;}
   ++sequence;
  }
 }
 const Rule* lookupRelative(const std::string& input)const{
  if(input.empty()||input[0]=='/'||input[0]=='\\'||input.find(':')!=std::string::npos)throw std::invalid_argument("relative nonempty whitelist path required");
  auto full=lower(path(input)),dir=directory(full);const Rule* winner=nullptr;
  // Sequence wins across categories; specificity alone does not win.
  auto consider=[&](uint8_t category,const std::string& key){for(auto* r:rules)if(r->category==category&&lower(r->key)==key&&(!winner||r->sequence>winner->sequence))winner=r;};
  consider(0,full);if(!dir.empty())consider(2,dir);
  while(!dir.empty()){consider(1,dir);dir.pop_back();auto at=dir.find_last_of('\\');dir=at==std::string::npos?std::string():dir.substr(0,at+1);}
  return winner;
 }
};
