#pragma once
// TEST ONLY semantic wire; original addresses never become portable state.
struct LevelMapEvidence {
 struct Record{void* pointer;uint32_t size;};
 std::vector<Record> records;std::vector<std::array<uint32_t,3>> events;
 std::array<std::array<uint8_t,64>,2> callers{};
 LevelMapEvidence(){records.reserve(2);events.reserve(4);for(auto& a:callers)a.fill(0xaf);std::memcpy(callers[0].data()+16,"owned_map",10);std::memcpy(callers[1].data()+16,"owned_second",13);}
 char* caller(unsigned i){return reinterpret_cast<char*>(callers[i].data()+16);}
 unsigned identity(const void* p)const{if(!p)return 0;for(unsigned i=0;i<records.size();++i)if(records[i].pointer==p)return i+1;throw std::runtime_error("unknown map owner identity");}
 void allocated(void* p,size_t size){require(p&&records.size()<2&&size<=UINT32_MAX,"bounded actual map allocation");records.push_back({p,uint32_t(size)});events.push_back({0,uint32_t(records.size()),uint32_t(size)});}
 void released(void* p){const auto id=identity(p);require(id&&events.size()<4,"actual map release identity");events.push_back({1,id,records[id-1].size});}
 template<class Storage,class CacheState>void snapshot(std::ostream& out,unsigned phase,const char* current,uint32_t flag,Storage storage,CacheState cacheState){
  require(phase<7&&records.size()<=2&&events.size()<=4,"bounded map snapshots");const auto id=identity(current);put32(out,phase);put32(out,id);const auto size=id?records[id-1].size:0;put32(out,size);
  if(current){require(storage(records[id-1]),"published map is backed/live with exact extent");out.write(current,size);require(current[size-1]==0&&std::strlen(current)+1==size,"map owns exact bytes and NUL");}
  put32(out,flag);put32(out,uint32_t(records.size()));
  for(unsigned i=0;i<2;++i){const bool present=i<records.size();put32(out,uint32_t(present));put32(out,uint32_t(present&&storage(records[i])));put32(out,present?records[i].size:0);}
  put32(out,uint32_t(events.size()));for(const auto& event:events)for(auto v:event)put32(out,v);
  for(unsigned i=0;i<3;++i){const auto state=cacheState(i);put32(out,state.first);put32(out,state.second);}
  for(const auto& a:callers)out.write(reinterpret_cast<const char*>(a.data()),a.size());require(bool(out),"actual map-state wire write");
 }
 static void put32(std::ostream& out,uint32_t value){out.write(reinterpret_cast<const char*>(&value),4);}
};
