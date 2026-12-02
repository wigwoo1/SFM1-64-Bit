#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

// Fixed CModelLoader storage profile: 324 opaque bytes per cell, initially
// 1024 cells, then 2048, 3072, ... . These are NOT native model_t objects or
// serialized original32 records. Native free links occupy sizeof(uintptr_t)
// bytes and use memcpy because a 324-byte stride need not align an 8-byte link.
// Memory supplies stable backing until release. All borrows end before clear,
// close or destruction. No concurrent access or legacy allocation-failure claim.
template<class Memory>class SourceModelLoaderPoolCandidate {
 struct Slab{uint8_t* backing;size_t count;std::vector<uint8_t> borrowed;};
 Memory& memory;std::vector<Slab> slabs;uint8_t* freeHead=nullptr;
 uint32_t activeCount=0,peakCount=0;bool closed=false;
 void grow(){
  if(slabs.size()>=UINT16_MAX)throw std::length_error("bounded model pool slab count required");
  const size_t count=(slabs.size()+1)*size_t(1024);
  if(count>SIZE_MAX/324)throw std::length_error("model pool backing extent");
  Slab next{nullptr,count,std::vector<uint8_t>(count,0)};
  next.backing=static_cast<uint8_t*>(memory.allocate(count*324));
  if(!next.backing)throw std::bad_alloc();
  auto* raw=next.backing;
  try{slabs.push_back(std::move(next));}catch(...){memory.release(raw);throw;}
  for(size_t i=0;i<count;++i){const auto link=i+1<count?uintptr_t(raw+(i+1)*324):0;std::memcpy(raw+i*324,&link,sizeof(link));}
  freeHead=raw;
 }
 std::pair<size_t,size_t> locate(const void* p)const{
  const auto address=uintptr_t(p);
  for(size_t i=0;i<slabs.size();++i){const auto base=uintptr_t(slabs[i].backing);if(address>=base&&address-base<slabs[i].count*324&&(address-base)%324==0)return {i,(address-base)/324};}
  throw std::invalid_argument("current model pool cell required");
 }
 void retire(){for(auto& slab:slabs)memory.release(slab.backing);slabs.clear();freeHead=nullptr;activeCount=0;}
public:
 explicit SourceModelLoaderPoolCandidate(Memory& allocator):memory(allocator){grow();}
 SourceModelLoaderPoolCandidate(const SourceModelLoaderPoolCandidate&)=delete;
 SourceModelLoaderPoolCandidate&operator=(const SourceModelLoaderPoolCandidate&)=delete;
 ~SourceModelLoaderPoolCandidate(){retire();}
 void* allocate(){
  if(closed)throw std::invalid_argument("live model pool required");
  if(!freeHead)grow();auto* result=freeHead;const auto place=locate(result);
  auto& bit=slabs[place.first].borrowed[place.second];if(bit)throw std::logic_error("model pool free chain overlaps borrowed cell");
  uintptr_t next=0;std::memcpy(&next,result,sizeof(next));freeHead=reinterpret_cast<uint8_t*>(next);bit=1;++activeCount;if(activeCount>peakCount)peakCount=activeCount;return result;
 }
 void release(void* p){
  if(closed)throw std::invalid_argument("live model pool required");if(!p)return;
  const auto place=locate(p);auto& bit=slabs[place.first].borrowed[place.second];if(!bit)throw std::invalid_argument("borrowed model pool cell required");
  const auto next=uintptr_t(freeHead);std::memcpy(p,&next,sizeof(next));freeHead=static_cast<uint8_t*>(p);bit=0;--activeCount;
 }
 // Bulk retirement invalidates every cell. Peak is deliberately retained, as
 // it is by the installed pool; the next allocation starts again at 1024 cells.
 void clear(){if(closed)throw std::invalid_argument("live model pool required");retire();}
 void close(){if(closed||activeCount)throw std::invalid_argument("one model pool close after all clients release required");retire();closed=true;}
 uint32_t active()const{return activeCount;}
 uint32_t peak()const{return peakCount;}
 size_t slabCount()const{return slabs.size();}
 size_t cells(size_t slab)const{return slabs.at(slab).count;}
 const void* backing(size_t slab)const{return slabs.at(slab).backing;}
 uint8_t* cell(size_t slab,size_t index)const{const auto& s=slabs.at(slab);if(index>=s.count)throw std::out_of_range("model pool cell index");return s.backing+324*index;}
 const void* head()const{return freeHead;}
};
