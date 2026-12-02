#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>

// Independently owned native-width memory stack for the installed map profile:
// 48MiB reserve,32MiB initial commit,64KiB commit increments,16byte allocations.
// OS must provide real reserve/commit/decommit/release, never chosen addresses.
// Untracked successful allocation profile only; not original C++ ABI, general
// memory-stack modes, failed OS operation parity, restart or thread safety.
template<class MemoryOS>class SourceMapMemoryStackCandidate {
 uint8_t* base=nullptr;size_t usedBytes=0,committedBytes=0,reservedBytes=0;
 size_t alignment=16,commitGranularity=0,initialCommit=0;bool dirty=false,attempted=false;
 static size_t rounded(size_t bytes,size_t unit){if(bytes>SIZE_MAX-(unit-1))throw std::length_error("memory-stack extent overflow");return (bytes+unit-1)&~(unit-1);}
 void requireLive()const{if(!base)throw std::invalid_argument("live map memory stack required");}
 void commitTo(size_t bytes){
  const auto target=rounded(bytes,commitGranularity);if(target>reservedBytes)throw std::length_error("reserved map memory exhausted");
  if(target<=committedBytes)return;
  if(MemoryOS::allocate(base+committedBytes,target-committedBytes,0x1000,4)!=base+committedBytes)throw std::bad_alloc();
  committedBytes=target;dirty=committedBytes!=0;
 }
public:
 SourceMapMemoryStackCandidate()=default;
 SourceMapMemoryStackCandidate(const SourceMapMemoryStackCandidate&)=delete;
 SourceMapMemoryStackCandidate&operator=(const SourceMapMemoryStackCandidate&)=delete;
 ~SourceMapMemoryStackCandidate(){if(base){MemoryOS::release(base,0,0x8000);}}
 void initialize(){
  if(attempted)throw std::invalid_argument("one fresh map memory initialization required");
  const auto page=MemoryOS::pageSize();if(!page||65536u%page)throw std::invalid_argument("compatible real OS page granularity required");
  attempted=true;reservedBytes=48u*1024u*1024u;commitGranularity=65536;initialCommit=32u*1024u*1024u;
  base=static_cast<uint8_t*>(MemoryOS::allocate(nullptr,reservedBytes,0x2000,1));if(!base)throw std::bad_alloc();
  try{commitTo(initialCommit);}catch(...){MemoryOS::release(base,0,0x8000);base=nullptr;throw;}
 }
 void* allocateUntracked(size_t bytes,bool clear){
  requireLive();const auto extent=bytes?rounded(bytes,alignment):alignment;
  if(extent>reservedBytes-usedBytes)throw std::length_error("reserved map memory exhausted");
  commitTo(usedBytes+extent);auto* result=base+usedBytes;if(clear)std::memset(result,0,extent);usedBytes+=extent;return result;
 }
 void rewind(size_t mark,bool decommit){
  requireLive();const auto next=rounded(mark,alignment);if(next>usedBytes)throw std::invalid_argument("retained map allocation point required");if(next==usedBytes)return;
  if(decommit){const auto target=(rounded(next,commitGranularity)>initialCommit?rounded(next,commitGranularity):initialCommit);
   if(target>committedBytes)throw std::invalid_argument("rewind beyond verified initial-commit lifetime");
   if(target!=committedBytes){if(!MemoryOS::release(base+target,committedBytes-target,0x4000))throw std::runtime_error("map decommit failed");committedBytes=target;dirty=next!=0;}
  }usedBytes=next;
 }
 void reset(bool decommit){
  requireLive();if(!committedBytes)return;
  if(decommit){if(!MemoryOS::release(base,committedBytes,0x4000))throw std::runtime_error("map reset decommit failed");committedBytes=0;dirty=false;}usedBytes=0;
 }
 void close(){
  if(!base)return;
  if(committedBytes){if(!MemoryOS::release(base,committedBytes,0x4000))throw std::runtime_error("map shutdown decommit failed");committedBytes=0;usedBytes=0;dirty=false;}
  if(!MemoryOS::release(base,0,0x8000))throw std::runtime_error("map reservation release failed");base=nullptr;
 }
 uint8_t* data()const{return base;}
 // Semantic observation only. Retired original raw pointers are stale; native
 // state keeps safe offsets/capacity and clears its sole owning base pointer.
 std::array<uint32_t,9> observation()const{return {{uint32_t(usedBytes),uint32_t(committedBytes),uint32_t(reservedBytes),base?1u:0u,uint32_t(dirty),uint32_t(reservedBytes),uint32_t(alignment),uint32_t(commitGranularity),uint32_t(initialCommit)}};}
};
