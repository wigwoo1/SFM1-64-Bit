#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

// Explicit installed network auxiliary-pool configuration only:128-byte cells,
// 8192 cells per slab,128-byte alignment,constant growth. Owns actual native
// backing through Memory; free links retain uintptr_t width. No original ABI,
// general memory-pool modes, thread safety or failed-allocation parity claim.
template<class Memory>class SourceNetworkAuxiliaryPoolCandidate {
 struct Slab{void* backing;uint8_t* cells;std::vector<uint8_t> live;};
 Memory& memory;std::vector<Slab> slabs;uint8_t* freeHead=nullptr;
 uint32_t activeCount=0,peakCount=0;bool closed=false;
 void grow(){
  if(slabs.size()>=UINT16_MAX)throw std::length_error("bounded auxiliary slab count required");
  constexpr size_t bytes=128u*8192u+127u;
  auto* raw=static_cast<uint8_t*>(memory.allocate(bytes));if(!raw)throw std::bad_alloc();
  try{
   auto* cells=reinterpret_cast<uint8_t*>((uintptr_t(raw)+127u)&~uintptr_t(127u));
   Slab slab{raw,cells,std::vector<uint8_t>(8192,0)};slabs.push_back(std::move(slab));
   for(unsigned i=0;i<8192;++i){const auto next=i+1<8192?uintptr_t(cells+128u*(i+1)):0;std::memcpy(cells+128u*i,&next,sizeof(next));}
   freeHead=cells;
  }catch(...){memory.release(raw);throw;}
 }
 std::pair<size_t,size_t> locate(const void* p)const{
  const auto address=uintptr_t(p);
  for(size_t i=0;i<slabs.size();++i){const auto base=uintptr_t(slabs[i].cells);if(address>=base&&address-base<128u*8192u&&(address-base)%128u==0)return {i,(address-base)/128u};}
  throw std::invalid_argument("actual aligned auxiliary cell required");
 }
public:
 explicit SourceNetworkAuxiliaryPoolCandidate(Memory& backing):memory(backing){grow();}
 SourceNetworkAuxiliaryPoolCandidate(const SourceNetworkAuxiliaryPoolCandidate&)=delete;
 SourceNetworkAuxiliaryPoolCandidate&operator=(const SourceNetworkAuxiliaryPoolCandidate&)=delete;
 ~SourceNetworkAuxiliaryPoolCandidate(){for(auto& slab:slabs)memory.release(slab.backing);}
 void* allocate(){
  if(closed)throw std::invalid_argument("live auxiliary pool required");if(!freeHead)grow();auto* result=freeHead;const auto place=locate(result);auto& bit=slabs[place.first].live[place.second];
  if(bit)throw std::logic_error("free cell cannot already be borrowed");uintptr_t next=0;std::memcpy(&next,result,sizeof(next));freeHead=reinterpret_cast<uint8_t*>(next);bit=1;++activeCount;if(activeCount>peakCount)peakCount=activeCount;return result;
 }
 void release(void* p){
  if(closed)throw std::invalid_argument("live auxiliary pool required");if(!p)return;const auto place=locate(p);auto& bit=slabs[place.first].live[place.second];if(!bit)throw std::invalid_argument("borrowed auxiliary cell required");
  const auto next=uintptr_t(freeHead);std::memcpy(p,&next,sizeof(next));freeHead=static_cast<uint8_t*>(p);bit=0;--activeCount;
 }
 void close(){
  if(closed||activeCount)throw std::invalid_argument("one auxiliary close after all clients release required");
  // Original Clear retires its oldest blob first. Metadata representation here
  // is native owned state, not a padded copy of the original intrusive headers.
  for(auto& slab:slabs)memory.release(slab.backing);slabs.clear();freeHead=nullptr;closed=true;
 }
 uint32_t active()const{return activeCount;}
 uint32_t peak()const{return peakCount;}
 size_t slabCount()const{return slabs.size();}
 uint8_t* cell(size_t slab,unsigned index)const{return slabs.at(slab).cells+128u*index;}
 const void* backing(size_t slab)const{return slabs.at(slab).backing;}
 const void* head()const{return freeHead;}
};

// Native-width logical caller data. Word0 is intentionally opaque and retained.
// The original cleanup checks signed word2, frees its owned pointer only >4,
// then clears that pointer/word2. This is not the original32 structure layout.
struct SourceNetworkAuxiliaryListCandidate {uint16_t word0=0;int16_t allocationCount=0;void* data=nullptr;};
template<class Pool>void sourceNetworkAuxiliaryListCleanupCandidate(SourceNetworkAuxiliaryListCandidate& list,Pool& pool){
 if(list.allocationCount>4){pool.release(list.data);list.data=nullptr;list.allocationCount=0;}
}
