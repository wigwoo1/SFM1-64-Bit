#pragma once
#include "source_whitelist_path_id_enumeration_candidate.h"
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>

// Synchronous checksum owner for the verified ordinary-directory mount profile.
// Borrows the SAME mounted context as rules/reader/enumerator. Cached physical
// bytes are shared across ID aliases; public records retain their path-ID/name.
// This is not the original CFileTracker ABI,full filesystem or Steam/VPK policy.
template<class Files>class SourcePureWhitelistMountedCrcCandidate {
 Files& files;
 using Key=std::pair<std::string,std::string>;
 std::map<Key,uint32_t> records;std::map<std::string,uint32_t> physical;
 uint32_t spewFlags=0;int tracking=-1;
 static std::string fold(std::string s){for(char& c:s){if(c=='/')c='\\';else if(c>='A'&&c<='Z')c=char(c+32);}return s;}
 static uint32_t crc32(const std::string& bytes){uint32_t crc=UINT32_MAX;for(unsigned char b:bytes){crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);}return crc^UINT32_MAX;}
 template<class Observer,class Entry>void accept(const std::string& name,const std::string& id,const Entry& entry,Observer& observer){
  const auto path=entry.physical.lexically_normal();auto key=fold(path.string());auto found=physical.find(key);
  if(found==physical.end()){std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("mounted checksum source unavailable");std::string bytes(std::istreambuf_iterator<char>(in),{});if(in.bad())throw std::runtime_error("incomplete mounted checksum read");found=physical.emplace(key,crc32(bytes)).first;observer.hashed(name);}
  records[{fold(id),fold(name)}]=found->second;
 }
 template<class Observer>struct Adapter {
  SourcePureWhitelistMountedCrcCandidate& cache;Observer& observer;
  void worker(unsigned,const std::string&,uint32_t,const std::vector<std::string>&){}
  void find(unsigned,const std::string&,const std::string&){}
  void candidate(unsigned,const std::string& name,const std::string&,bool){observer.considered(name);}
  template<class Entry>void accepted(const std::string& name,const std::string& id,const Entry& entry){cache.accept(name,id,entry,observer);}
 };
public:
 explicit SourcePureWhitelistMountedCrcCandidate(Files& context):files(context){}
 SourcePureWhitelistMountedCrcCandidate(const SourcePureWhitelistMountedCrcCandidate&)=delete;
 SourcePureWhitelistMountedCrcCandidate&operator=(const SourcePureWhitelistMountedCrcCandidate&)=delete;
 uint32_t flags()const noexcept{return spewFlags;}void flags(uint32_t n)noexcept{spewFlags=n;}
 void enableTracking(bool value){if(tracking!=-1)throw std::logic_error("one-time tracking setup required");tracking=value?1:0;}
 int trackingState()const noexcept{return tracking;}
 const std::map<Key,uint32_t>& entries()const noexcept{return records;}
 bool query(const char* id,const std::string& name,uint32_t& result)const{if(!id)return false;auto found=records.find({fold(id),fold(name)});if(found==records.end())return false;result=found->second;return true;}
 template<class Rules,class Observer>void cache(const Rules& rules,Observer& observer){
  auto rows=rules.records();const auto order=[](unsigned c){return c==0?0:c==2?1:2;};std::sort(rows.begin(),rows.end(),[&](const auto* a,const auto* b){auto x=order(a->category),y=order(b->category);return x<y||(x==y&&fold(a->key)<fold(b->key));});
  for(auto* row:rows)if(row->crc&&tracking!=1)throw std::logic_error("populated mounted cache requires enabled tracking in verified profile");
  auto policy=[&](const std::string& name){if(rules.allFilesMode())return false;auto* r=rules.lookupRelative(name);return r&&r->crc;};Adapter<Observer> adapter{*this,observer};SourceWhitelistPathIdEnumerationCandidate<Files> enumeration(files);
  for(auto* row:rows)if(row->crc){const auto mode=uint32_t(order(row->category));observer.requested(row->key,mode);enumeration.enumerate(row->key,mode,policy,adapter);}
 }
 void clear()noexcept{records.clear();physical.clear();}
};
