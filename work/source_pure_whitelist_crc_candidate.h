#pragma once
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

// Independent native checksum cache for the admitted single-directory-root
// filesystem profile. Real synchronous disk reads; no original binary ABI.
// The borrowed filesystem context/root outlives this cache. ASCII relative
// paths, ordinary files/directories, successful reads, no races/reparse points.
// Tracking begins UNCONFIGURED, as in the actual original constructor. The
// admitted caller configures it once through enableTracking; unconfigured
// enumeration still consults policy but does not create checksum records.
// Multi-root/VPK/Steam policies and the rest of CFileTracker are separate.
template<class Files>class SourcePureWhitelistCrcCandidate {
 Files& files;std::map<std::string,uint32_t> cached;uint32_t spewFlags=0;int tracking=-1;
 static std::string normalize(std::string value){for(auto& c:value){if(c=='/')c='\\';else if(c>='A'&&c<='Z')c=char(c-'A'+'a');}return value;}
 static uint32_t checksum(const std::string& bytes){uint32_t crc=UINT32_MAX;for(unsigned char b:bytes){crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);}return crc^UINT32_MAX;}
 template<class Policy,class Observer>void file(const std::string& name,const Policy& policy,Observer& observer){
  observer.considered(name);if(!policy(name))return;auto key=normalize(name);if(cached.find(key)!=cached.end())return;
  std::ifstream stream(files.root/std::filesystem::path(name),std::ios::binary);if(!stream||tracking!=1)return;
  std::string bytes(std::istreambuf_iterator<char>(stream),{});if(stream.bad())throw std::runtime_error("incomplete checksum file read");
  cached.emplace(key,checksum(bytes));observer.hashed(name);
 }
 template<class Policy,class Observer>void enumerate(const std::string& name,uint32_t mode,const Policy& policy,Observer& observer){
  if(mode==0){auto path=files.root/std::filesystem::path(name);std::error_code error;if(std::filesystem::is_regular_file(path,error)&&path.filename().string().front()!='.')file(name,policy,observer);return;}
  std::error_code error;auto path=files.root/std::filesystem::path(name);std::filesystem::directory_iterator entries(path,error);if(error)return;
  for(const auto& entry:entries){auto base=entry.path().filename().string();if(base.empty()||base.front()=='.')continue;auto child=(std::filesystem::path(name)/base).generic_string();
   if(entry.is_directory()){if(mode==2)enumerate(child,mode,policy,observer);}else if(entry.is_regular_file())file(child,policy,observer);
  }
 }
public:
 explicit SourcePureWhitelistCrcCandidate(Files& context):files(context){}
 SourcePureWhitelistCrcCandidate(const SourcePureWhitelistCrcCandidate&)=delete;
 SourcePureWhitelistCrcCandidate&operator=(const SourcePureWhitelistCrcCandidate&)=delete;
 uint32_t flags()const noexcept{return spewFlags;}
 void flags(uint32_t value)noexcept{spewFlags=value;}
 void enableTracking(bool value){if(tracking!=-1)throw std::invalid_argument("one-time tracking configuration required by verified profile");tracking=value?1:0;}
 int trackingState()const noexcept{return tracking;}
 const std::map<std::string,uint32_t>& entries()const noexcept{return cached;}
 bool query(const char* pathId,const std::string& filename,uint32_t& result)const{
  if(!pathId||normalize(pathId)!="game")return false;
  auto found=cached.find(normalize(filename));if(found==cached.end())return false;result=found->second;return true;
 }
 template<class Rules,class Observer>void cache(const Rules& rules,Observer& observer){
  auto records=rules.records();auto order=[](unsigned category){return category==0?0u:category==2?1u:2u;};
  std::sort(records.begin(),records.end(),[&](const auto* a,const auto* b){auto x=order(a->category),y=order(b->category);return x<y||(x==y&&normalize(a->key)<normalize(b->key));});
  auto policy=[&](const std::string& filename){if(rules.allFilesMode())return false;auto* rule=rules.lookupRelative(filename);return rule&&rule->crc;};
  for(auto* rule:records)if(rule->crc){auto mode=order(rule->category);observer.requested(rule->key,mode);enumerate(rule->key,mode,policy,observer);}
 }
 void clear()noexcept{cached.clear();}
};
