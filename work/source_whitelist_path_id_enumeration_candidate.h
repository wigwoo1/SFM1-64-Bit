#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

// Borrowed path-ID enumeration services,not another filesystem/mount owner.
// Each recursive call visits the SAME complete sorted set of configured IDs.
// find(pattern,id) preserves the provider's directory enumeration order. Only
// ordinary ASCII relative paths and finite,non-reparse directory trees admitted.
template<class Files>class SourceWhitelistPathIdEnumerationCandidate {
 Files& files;
 static std::string slashes(std::string s){std::replace(s.begin(),s.end(),'/','\\');return s;}
 template<class Policy,class Observer>
 void walk(const std::string& name,uint32_t mode,const std::vector<std::string>& ids,Policy& policy,Observer& observer,unsigned depth){
  if(depth>16)throw std::invalid_argument("bounded directory depth required");
  auto pattern=slashes(name);
  if(mode){if(!pattern.empty()&&pattern.back()!='\\')pattern+='\\';pattern+="*.*";}
  auto separator=pattern.find_last_of('\\');
  const auto prefix=separator==std::string::npos?std::string(".\\"):pattern.substr(0,separator+1);
  observer.worker(depth,name,mode,ids);
  for(const auto& id:ids){
   observer.find(depth,pattern,id);
   for(const auto& entry:files.find(pattern,id)){
    if(entry.name.empty()||entry.name.front()=='.')continue;
    const auto child=prefix+entry.name;
    if(entry.directory){if(mode==2)walk(child,mode,ids,policy,observer,depth+1);}
    else{const bool accepted=policy(child);observer.candidate(depth,child,id,accepted);if(accepted)observer.accepted(child,id,entry);}
   }
  }
 }
public:
 explicit SourceWhitelistPathIdEnumerationCandidate(Files& context):files(context){}
 template<class Policy,class Observer>void enumerate(const std::string& name,uint32_t mode,Policy& policy,Observer& observer){
  if(mode>2||name.empty()||name.size()>200||name.find(':')!=std::string::npos||name.front()=='/'||name.front()=='\\')throw std::invalid_argument("bounded relative cache request required");
  auto ids=files.pathIds();std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
  walk(name,mode,ids,policy,observer,0);
 }
};
