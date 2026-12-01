#pragma once
#include <cstdint>
#include <cstring>
#include <new>
#include <stdexcept>
#include <string_view>
#include <utility>

inline bool sourceRulesAsciiEqualCandidate(std::string_view a,std::string_view b){
 if(a.size()!=b.size())return false;
 auto fold=[](unsigned char c){return c>='A'&&c<='Z'?unsigned(c+32):unsigned(c);};
 for(size_t i=0;i<a.size();++i){if(static_cast<unsigned char>(a[i])>=128||static_cast<unsigned char>(b[i])>=128||fold(static_cast<unsigned char>(a[i]))!=fold(static_cast<unsigned char>(b[i])))return false;}
 return true;
}

// Logical owned bytes, unrelated to original x86 vector/node/string ABI.
// Memory must outlive this buffer and provide aligned allocate/release.
template<class Memory> class SourceRulesCreationBytesCandidate {
 Memory& memory;
 uint8_t* bytes=nullptr;size_t count=0;
public:
 explicit SourceRulesCreationBytesCandidate(Memory& m):memory(m){}
 SourceRulesCreationBytesCandidate(const SourceRulesCreationBytesCandidate&)=delete;
 SourceRulesCreationBytesCandidate& operator=(const SourceRulesCreationBytesCandidate&)=delete;
 ~SourceRulesCreationBytesCandidate(){if(bytes)memory.release(bytes);}
 const uint8_t* data()const{return bytes;}
 size_t size()const{return count;}
 bool assign(const void* source,size_t length){
  if(!source||!length)throw std::invalid_argument("nonempty backed byte input required");
  if(length==count&&std::memcmp(bytes,source,length)==0)return false;
  auto* fresh=static_cast<uint8_t*>(memory.allocate(length));std::memcpy(fresh,source,length);
  auto* previous=bytes;bytes=fresh;count=length;if(previous)memory.release(previous);return true;
 }
 void swap(SourceRulesCreationBytesCandidate& other){
  if(&memory!=&other.memory)throw std::invalid_argument("same byte-storage service required");
  std::swap(bytes,other.bytes);std::swap(count,other.count);
 }
};

// Verified table domain: GameRulesCreation,capacity1,tick0,flags0,server-side
// classname publication. No original dictionary tree/CRC/network ABI claim.
template<class Memory> struct SourceRulesCreationTableCandidate {
 SourceRulesCreationBytesCandidate<Memory> name,key,payload;
 Memory& memory;
 uint32_t id=0,maxEntries=1,entryBits=0,tick=0,lastChangedTick=0;
 uint32_t flags=0,fixedUserDataSize=0,fixedUserDataBits=0,reserved34=0;
 uintptr_t callback=0,callbackContext=0;
 bool present=false,live=true;
 explicit SourceRulesCreationTableCandidate(Memory& m):name(m),key(m),payload(m),memory(m){name.assign("GameRulesCreation",18);}
 SourceRulesCreationTableCandidate(const SourceRulesCreationTableCandidate&)=delete;
 SourceRulesCreationTableCandidate& operator=(const SourceRulesCreationTableCandidate&)=delete;
 size_t count()const{return present?1:0;}
 std::string_view tableName()const{return {reinterpret_cast<const char*>(name.data()),name.size()-1};}
 void requirePublication(bool server,std::string_view entryName,size_t length,const void* data)const{
  if(!live||!server||entryName!="classname"||length!=13||!data||id||maxEntries!=1||entryBits||tick||lastChangedTick||flags||fixedUserDataSize||fixedUserDataBits||reserved34||callback||callbackContext)
   throw std::invalid_argument("only the verified server classname publication profile is available");
  const auto* text=static_cast<const char*>(data);
  if(text[12]!=0||!sourceRulesAsciiEqualCandidate({text,12},"CTFGameRules"))throw std::invalid_argument("CTFGameRules ASCII query plus NUL required");
 }
 int addString(bool server,std::string_view entryName,size_t length,const void* data){
  requirePublication(server,entryName,length,data);
  if(!present){
   SourceRulesCreationBytesCandidate<Memory> newKey(memory),newData(memory);
   newKey.assign("classname",10);newData.assign(data,length);
   key.swap(newKey);payload.swap(newData);present=true;lastChangedTick=tick;
  }else if(payload.assign(data,length))lastChangedTick=tick;
  return 0;
 }
 const uint8_t* userData(int index,size_t& length)const{
  if(!live||index!=0||!present)throw std::invalid_argument("a live published entry is required");
  length=payload.size();return payload.data();
 }
};

// Owns the native table; BORROWS Memory and current-rules publication storage.
// Explicit retire rejects premature consumption while rules are live. Normal
// C++ scope order must also keep this service alive until after the rules owner.
template<class Memory> class SourceRulesCreationTableContainerCandidate {
 Memory& memory;uintptr_t& currentRules;
 SourceRulesCreationTableCandidate<Memory>* owned=nullptr;
 void destroyOwned(){if(owned){owned->live=false;owned->~SourceRulesCreationTableCandidate<Memory>();memory.release(owned);owned=nullptr;}}
public:
 using Table=SourceRulesCreationTableCandidate<Memory>;
 bool creationOpen=false,retired=false;
 uintptr_t publishedTableIdentity=0;
 explicit SourceRulesCreationTableContainerCandidate(Memory& m,uintptr_t& rules):memory(m),currentRules(rules){}
 SourceRulesCreationTableContainerCandidate(const SourceRulesCreationTableContainerCandidate&)=delete;
 SourceRulesCreationTableContainerCandidate& operator=(const SourceRulesCreationTableContainerCandidate&)=delete;
 ~SourceRulesCreationTableContainerCandidate(){destroyOwned();}
 void openCreation(bool value){if(retired)throw std::invalid_argument("retired table container");creationOpen=value;}
 Table* create(std::string_view name,uint32_t maximum,uint32_t fixedSize=0,uint32_t fixedBits=0,uint32_t tableFlags=0){
  if(retired||!creationOpen||owned||publishedTableIdentity||name!="GameRulesCreation"||maximum!=1||fixedSize||fixedBits||tableFlags)
   throw std::invalid_argument("fresh open one-entry rules creation table required");
  auto* storage=memory.allocate(sizeof(Table));
  try{owned=new(storage)Table(memory);}catch(...){memory.release(storage);throw;}
  publishedTableIdentity=uintptr_t(owned);return owned;
 }
 Table* get(int index)const{return !retired&&index==0?owned:nullptr;}
 Table* find(std::string_view name)const{return !retired&&owned&&sourceRulesAsciiEqualCandidate(owned->tableName(),name)?owned:nullptr;}
 size_t count()const{return owned?1:0;}
 void retire(){
  if(retired||currentRules)throw std::invalid_argument("retire the rules owner before its table service");
  destroyOwned();creationOpen=false;retired=true;
  // Retained numeric identity is observational only, never dereferenced again.
 }
};
