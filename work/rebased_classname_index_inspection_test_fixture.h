// TEST ONLY rebased pointer adapter, original index inspection logic retained.
#pragma once
// Private comparison transport only. Process-local reference pointer hashing
// is inspected separately from canonical group/link behavior and never becomes
// the owned runtime's group algorithm or a serialized project format.
#ifndef _WIN64
std::ofstream indexHistory;unsigned indexFrame=0,indexExitRegistrations=0;
void indexExit(unsigned slot,CONTEXT& c){require(slot==0&&*reinterpret_cast<uint32_t*>(c.Esp+4)==mappedServerAddress(0x10432f00),"real index exit registration");++indexExitRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void indexSnapshot(std::ofstream& out,unsigned done,bool retired=false){
 auto* header=reinterpret_cast<const uint8_t*>(mappedServerAddress(0x1060ee9c));const auto raw=get<uint32_t>(header,0);const auto* buckets=reinterpret_cast<const uint8_t*>(raw);
 require(get<uint32_t>(header,4)==(retired?0u:512u)&&get<uint32_t>(header,8)==0&&get<uint32_t>(header,12)==(retired?0u:512u)&&get<uint32_t>(header,16)==raw&&get<uint32_t>(header,20)==0x10000&&get<uint32_t>(header,24)==511,"complete index header");
 if(retired)require(!raw,"retired index top storage");else require(raw&&live(buckets)&&block(const_cast<uint8_t*>(buckets)).size==512*20,"index top storage allocation");
 const std::array<uint32_t,4> frame{indexFrame++,retired?2u:1u,done,uint32_t(classIds.size())};indexHistory.write(reinterpret_cast<const char*>(frame.data()),sizeof(frame));
 std::vector<std::pair<uint32_t,const char*>> keys;for(const auto& p:classIds)keys.push_back({p.second,p.first});std::sort(keys.begin(),keys.end());for(const auto& p:keys){require(live(p.second),"index borrows still-live pool key");const std::array<uint32_t,2> key{p.first,uint32_t(uintptr_t(p.second))};indexHistory.write(reinterpret_cast<const char*>(key.data()),8);}
 auto normalizedHeader=std::array<uint32_t,7>{retired?0u:0xe701u,retired?0u:512u,0,retired?0u:512u,retired?0u:0xe701u,0x10000,511};indexHistory.write(reinterpret_cast<const char*>(normalizedHeader.data()),sizeof(normalizedHeader));
 std::map<uint32_t,uint32_t> heads;std::set<uint32_t> visited;std::set<uintptr_t> storage;
 if(!retired)for(unsigned bucket=0;bucket<512;++bucket){const auto* v=buckets+20*bucket;const auto ptr=get<uint32_t>(v,0),capacity=get<uint32_t>(v,4),grow=get<uint32_t>(v,8),count=get<uint32_t>(v,12),cache=get<uint32_t>(v,16);require(grow==0&&count<=capacity&&capacity<=1024&&cache==ptr&&((capacity==0)==(ptr==0)),"index bucket controls");
  const std::array<uint32_t,5> controls{ptr?0xe800u+bucket:0u,capacity,grow,count,ptr?0xe800u+bucket:0u};indexHistory.write(reinterpret_cast<const char*>(controls.data()),sizeof(controls));
  if(!ptr)continue;const auto* rows=reinterpret_cast<const uint8_t*>(ptr);require(live(rows)&&storage.insert(ptr).second&&block(const_cast<uint8_t*>(rows)).size==size_t(capacity)*8,"exclusive index bucket allocation");
  std::vector<uint8_t> wire(rows,rows+capacity*8);
  for(unsigned position=0;position<count;++position){const auto* row=rows+8*position;const auto* key=reinterpret_cast<const char*>(get<uint32_t>(row,0));const auto found=classIds.find(key);require(found!=classIds.end()&&heads.emplace(found->second,tokenFor(get<uint32_t>(row,4))).second,"index exact pointer key and exclusive group");const auto hashed=reinterpret_cast<uint32_t(__thiscall*)(const void*)>(mappedServerAddress(0x10389bc0))(key);require((hashed&511)==bucket,"actual pointer hash determines bucket");uint32_t cursor=get<uint32_t>(row,4),previous=0;
   while(cursor){const auto token=tokenFor(cursor);require(token>=0xe200&&token<0xe200+done&&visited.insert(token).second,"index linked entity reachability");const auto* e=reinterpret_cast<const uint8_t*>(cursor);require(get<uint32_t>(e,0x5c)==uintptr_t(key)&&get<uint32_t>(e,0x370)==((bucket<<16)|position)&&get<uint32_t>(e,0x374)==previous,"index entity key/handle/back-link");previous=cursor;cursor=get<uint32_t>(e,0x378);}
   put<uint32_t>(wire.data(),8*position+4,tokenFor(get<uint32_t>(row,4)));
  }
  for(size_t j=size_t(count)*8;j<size_t(capacity)*8;++j)require(rows[j]==0xa5,"unused index capacity tail");indexHistory.write(reinterpret_cast<const char*>(wire.data()),wire.size());
 }
 for(unsigned i=0;i<done;++i){const auto* e=entityAt(i);require((get<uint32_t>(e,0x370)!=UINT32_MAX)==bool(visited.count(entityToken(i))),"all index memberships accounted");if(get<uint32_t>(e,0x370)==UINT32_MAX)require(get<uint32_t>(e,0x374)==0&&get<uint32_t>(e,0x378)==0,"removed index links cleared");}
 if(!retired)require(heads.size()==classIds.size(),"one group per interned pointer including empty groups");
 const uint32_t count=uint32_t(heads.size());out.write(reinterpret_cast<const char*>(&count),4);for(const auto& p:heads){const std::array<uint32_t,2> row{p.first,p.second};out.write(reinterpret_cast<const char*>(row.data()),8);}require(bool(indexHistory)&&bool(out),"index history output");guards();
}
#else
SourceEntityClassnameIndexCandidate classnameIndex;
void indexSnapshot(std::ofstream& out,unsigned done,bool retired=false){
 std::map<uint32_t,uint32_t> heads;std::set<uintptr_t> visited;
 for(const auto& group:classnameIndex.groups()){const auto id=classnameId(group.name);uint32_t head=0;for(unsigned i=0;i<done;++i)if(group.head==&indexedBindings[i])head=entityToken(i);require(!group.head||head,"owned index head identity");require(heads.emplace(id,head).second,"owned unique groups");auto* previous=static_cast<SourceEntityClassnameIndexBindingCandidate*>(nullptr);
  for(auto* cursor=group.head;cursor;cursor=cursor->next){require(uintptr_t(cursor)>UINT32_MAX&&cursor->identity>UINT32_MAX&&cursor->classname==group.name&&cursor->previous==previous&&cursor->base->references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot370)]+1==id&&visited.insert(cursor->identity).second,"owned full-width index linkage");previous=cursor;}
 }
 for(unsigned i=0;i<done;++i){const auto& b=indexedBindings[i];require((b.base->references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot370)]!=UINT32_MAX)==bool(visited.count(b.identity)),"owned membership accounted");}
 require(heads.size()==(retired?0:classIds.size()),"owned retained group count");const uint32_t count=uint32_t(heads.size());out.write(reinterpret_cast<const char*>(&count),4);for(const auto& p:heads){const std::array<uint32_t,2> row{p.first,p.second};out.write(reinterpret_cast<const char*>(row.data()),8);}require(bool(out),"owned index output");guards();
}
#endif
