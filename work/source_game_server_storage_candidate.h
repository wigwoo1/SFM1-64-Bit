#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>

// Independent native ownership of the verified CGameServer storage prerequisite.
// This is a member service for a future full server, NOT its C++ ABI or a complete
// server implementation. No original offsets, padded object image or x86 pointers.
// The 20-byte entry allocation is opaque owned backing; it has no live entries
// in this admitted fresh profile. Precache payload pointers are BORROWED.
struct SourceServerPrecacheEntryCandidate {
 uint32_t flagsAndUses=0;void* payload=nullptr;
 void bind(unsigned kind,void* value){
  if(kind<1||kind>4)throw std::invalid_argument("verified precache entry kind required");
  flagsAndUses=(flagsAndUses&~7u)|kind;payload=value;
  if(value)flagsAndUses&=7u;
 }
 void* fetch()noexcept{if(payload)flagsAndUses=((flagsAndUses&~7u)+8u)|(flagsAndUses&7u);return payload;}
 uint32_t uses()const noexcept{return flagsAndUses>>3;}
};
template<class Memory>class SourceGameServerStorageCandidate {
public:
 enum class Life {Active,Releasing,Retired};
private:
 Memory& memory;uint8_t* owned=nullptr;uint32_t allocated=1024,count=0;Life life=Life::Active;
 std::array<SourceServerPrecacheEntryCandidate,1024> group0{};
 std::array<SourceServerPrecacheEntryCandidate,512> group1{};
 std::array<SourceServerPrecacheEntryCandidate,8192> group2{};
 std::array<SourceServerPrecacheEntryCandidate,512> group3{};
public:
 explicit SourceGameServerStorageCandidate(Memory& provider):memory(provider){owned=static_cast<uint8_t*>(memory.allocate(1024u*20u));if(!owned)throw std::bad_alloc();}
 SourceGameServerStorageCandidate(const SourceGameServerStorageCandidate&)=delete;
 SourceGameServerStorageCandidate&operator=(const SourceGameServerStorageCandidate&)=delete;
 ~SourceGameServerStorageCandidate(){close();}
 Life lifetime()const noexcept{return life;}
 const uint8_t* allocation()const noexcept{return owned;}
 // Original's second view aliases the SAME allocation; never another owner.
 const uint8_t* entries()const noexcept{return owned;}
 uint32_t capacity()const noexcept{return allocated;}
 uint32_t liveEntries()const noexcept{return count;}
 static size_t groupSize(unsigned group){switch(group){case 0:return 1024;case 1:return 512;case 2:return 8192;case 3:return 512;default:throw std::out_of_range("precache group");}}
 const SourceServerPrecacheEntryCandidate& entryView(unsigned group,size_t index)const{
  if(index>=groupSize(group))throw std::out_of_range("precache index");
  switch(group){case 0:return group0[index];case 1:return group1[index];case 2:return group2[index];default:return group3[index];}
 }
 SourceServerPrecacheEntryCandidate& entry(unsigned group,size_t index){
  if(life!=Life::Active)throw std::invalid_argument("live native server storage required");return const_cast<SourceServerPrecacheEntryCandidate&>(entryView(group,index));
 }
 void close(){
  if(life==Life::Retired)return;
  life=Life::Releasing;memory.release(owned);owned=nullptr;allocated=0;life=Life::Retired;
 }
};
