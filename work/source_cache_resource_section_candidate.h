#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// Independent native resource/frame ownership. No original ABI or model-loader
// implementation. Current admission domain: one actual owner thread, one chosen
// thread slot, unlimited capacity, normal successful client retirement, insertion
// outside frames. Memory and every client context must outlive the cache.
struct SourceCacheStatisticsCandidate {
 uint32_t bytes=0,items=0,lockedBytes=0,lockedItems=0;
};
struct SourceCacheActualUsageCandidate {
 uint64_t bytes=0,items=0,heldBytes=0,heldItems=0;
};
struct SourceCacheNotificationCandidate {
 uint32_t reason=0;std::string_view section;uintptr_t clientId=0;void* payload=nullptr;uint32_t bytes=0;
};
struct SourceCacheClientCandidate {
 void* context=nullptr;
 // This supported contract completes retirement without throwing or vetoing.
 // Veto/error semantics of the original client API remain unverified.
 void(*retire)(void*,const SourceCacheNotificationCandidate&)noexcept=nullptr;
};
struct SourceCacheObserverCandidate {
 void* context=nullptr;
 void(*event)(void*,unsigned,const void*,uint32_t)noexcept=nullptr;
};

template<class Memory>class SourceCacheResourcesCandidate {
public:
 struct Section;
 struct Record {
  Section* section=nullptr;void* payload=nullptr;uintptr_t clientId=0;
  uint32_t bytes=0,handle=0;uint16_t holds=0;
  std::array<Record*,6> next{};std::array<bool,6> linked{};
 };
 struct Frame {uint32_t id=0,depth=0;Record* head=nullptr;Frame* next=nullptr;};
 struct Section {
 private:
  friend class SourceCacheResourcesCandidate;
  SourceCacheResourcesCandidate& owner;
  std::string nameValue;SourceCacheClientCandidate clientValue;
  std::array<Frame*,6> frames{};std::array<Frame*,32> active{};
  Frame* freeHead=nullptr;uint32_t tagValue=0,freeCountValue=0,changeValue=0;
  SourceCacheStatisticsCandidate legacy{};
  Section(SourceCacheResourcesCandidate& cache,std::string_view name,SourceCacheClientCandidate client):owner(cache),nameValue(name),clientValue(client){
   try{for(uint32_t i=0;i<6;++i){auto* p=new(owner.allocateBytes(sizeof(Frame)))Frame{};p->id=i;frames[i]=p;p->next=freeHead;freeHead=p;++tagValue;++freeCountValue;}}
   catch(...){destroyFrames();throw;}
  }
  void destroyFrames(){for(auto*& frame:frames)if(frame){frame->~Frame();owner.memory.release(frame);frame=nullptr;}}
  ~Section(){destroyFrames();}
 public:
  Section(const Section&)=delete;Section&operator=(const Section&)=delete;
  std::string_view name()const{return nameValue;}
  SourceCacheClientCandidate client()const{return clientValue;}
  const SourceCacheStatisticsCandidate& legacyStatistics()const{return legacy;}
  uint32_t changes()const{return changeValue;}
  uint32_t freeCount()const{return freeCountValue;}
  uint32_t taggedFreeState()const{return (tagValue<<16)|freeCountValue;}
  const Frame* freeFrames()const{return freeHead;}
  const Frame* frame(unsigned slot)const{return slot<active.size()?active[slot]:nullptr;}
  const Frame* frameIdentity(unsigned i)const{return i<frames.size()?frames[i]:nullptr;}
 };
 enum class RemoveResult {Removed=0,Invalid=1,Held=2};
private:
 struct Slot {Record* record=nullptr;uint16_t generation=1;uint32_t nextFree=0xffffffffu;};
 Memory& memory;std::thread::id thread;unsigned threadSlot;
 std::vector<Section*> sections;std::vector<Slot> slots;
 uint32_t firstFree=0xffffffffu,lastFree=0xffffffffu;
 SourceCacheStatisticsCandidate legacy;
 SourceCacheObserverCandidate observer;bool retired=false,inCallback=false;
 void* allocateBytes(size_t bytes){auto* storage=memory.allocate(bytes);if(!storage)throw std::bad_alloc();return storage;}
 void requireThread()const{if(std::this_thread::get_id()!=thread||retired||inCallback)throw std::invalid_argument("live serialized owner-thread cache required");}
 void requireSection(const Section& section)const{requireThread();if(std::find(sections.begin(),sections.end(),&section)==sections.end())throw std::invalid_argument("live section from this cache required");}
 Record* lookup(uint32_t handle)const{
  if(!(handle&0xffffu))return nullptr;const auto index=(handle&0xffffu)-1;
  if(index>=slots.size())return nullptr;const auto& slot=slots[index];return slot.generation==uint16_t(handle>>16)?slot.record:nullptr;
 }
 Record* inSection(Section& section,uint32_t handle)const{auto* record=lookup(handle);if(record&&record->section!=&section)throw std::invalid_argument("handle belongs to another section");return record;}
 void observe(unsigned kind,const Section& section,uint32_t handle=0)noexcept{
  if(observer.event){inCallback=true;observer.event(observer.context,kind,&section,handle);inCallback=false;}
 }
 void managerLock(Record& record){if(record.holds==std::numeric_limits<uint16_t>::max())throw std::overflow_error("cache record hold overflow");++record.holds;}
 void managerUnlock(Record& record){if(!record.holds)throw std::invalid_argument("owned hold required");--record.holds;}
 void accountLock(Record& record){if(record.holds==1){record.section->legacy.lockedBytes+=record.bytes;++record.section->legacy.lockedItems;legacy.lockedBytes+=record.bytes;++legacy.lockedItems;}}
 void accountUnlock(Record& record){if(!record.holds){record.section->legacy.lockedBytes-=record.bytes;--record.section->legacy.lockedItems;legacy.lockedBytes-=record.bytes;--legacy.lockedItems;++record.section->changeValue;}}
 void notify(Record& record,uint32_t reason)noexcept{
  const SourceCacheNotificationCandidate n{reason,record.section->nameValue,record.clientId,record.payload,record.bytes};
  inCallback=true;record.section->clientValue.retire(record.section->clientValue.context,n);inCallback=false;
 }
 void unlink(Record& record)noexcept{
  auto& section=*record.section;
  for(unsigned i=0;i<6;++i)if(record.linked[i]){
   auto** p=&section.frames[i]->head;while(*p&&*p!=&record)p=&(*p)->next[i];
   if(*p)*p=record.next[i];record.linked[i]=false;record.next[i]=nullptr;
  }
 }
 void releaseRecord(Record& record)noexcept{
  auto& section=*record.section;unlink(record);
  section.legacy.bytes-=record.bytes;--section.legacy.items;legacy.bytes-=record.bytes;--legacy.items;
  const auto index=(record.handle&0xffffu)-1;auto& slot=slots[index];slot.record=nullptr;++slot.generation;slot.nextFree=0xffffffffu;
  if(lastFree!=0xffffffffu)slots[lastFree].nextFree=index;else firstFree=index;lastFree=index;
  record.~Record();memory.release(&record);
 }
 void destroySection(Section* section)noexcept{
  // Cache shutdown consumes its own records before frames. External references
  // to the cache, client and section follow ordinary C++ owner lifetime rules.
  for(auto& slot:slots)if(slot.record&&slot.record->section==section){notify(*slot.record,2);releaseRecord(*slot.record);}
  section->~Section();memory.release(section);
 }
public:
 explicit SourceCacheResourcesCandidate(Memory& storage,unsigned selectedThreadSlot=0):memory(storage),thread(std::this_thread::get_id()),threadSlot(selectedThreadSlot){if(threadSlot>=32)throw std::invalid_argument("bounded thread slot required");}
 SourceCacheResourcesCandidate(const SourceCacheResourcesCandidate&)=delete;
 SourceCacheResourcesCandidate&operator=(const SourceCacheResourcesCandidate&)=delete;
 ~SourceCacheResourcesCandidate(){for(auto* section:sections)destroySection(section);}
 unsigned selectedThreadSlot()const{return threadSlot;}
 const SourceCacheStatisticsCandidate& legacyStatistics()const{return legacy;}
 size_t count()const{return sections.size();}
 const Record* record(uint32_t handle)const{requireThread();return lookup(handle);}
 SourceCacheActualUsageCandidate actualUsage(const Section* section=nullptr)const{
  requireThread();SourceCacheActualUsageCandidate value;
  if(section&&std::find(sections.begin(),sections.end(),section)==sections.end())throw std::invalid_argument("live usage section required");
  for(const auto& slot:slots)if(slot.record&&(!section||slot.record->section==section)){const auto& record=*slot.record;value.bytes+=record.bytes;++value.items;if(record.holds){value.heldBytes+=record.bytes;++value.heldItems;}}
  return value;
 }
 void setObserver(SourceCacheObserverCandidate value){requireThread();if(bool(value.context)!=bool(value.event))throw std::invalid_argument("complete observer service required");observer=value;}
 Section* create(std::string_view name,SourceCacheClientCandidate client){
  requireThread();if(name.empty()||name.size()>15||name.find('\0')!=std::string_view::npos||!client.context||!client.retire)throw std::invalid_argument("backed short section name and successful retirement client required");
  for(const auto* s:sections)if(s->name()==name)throw std::invalid_argument("fresh section name required");
  auto* storage=allocateBytes(sizeof(Section));Section* section=nullptr;
  try{section=new(storage)Section(*this,name,client);sections.push_back(section);}
  catch(...){if(section)section->~Section();memory.release(storage);throw;}
  return section;
 }
 void insert(Section& section,uintptr_t clientId,void* payload,uint32_t bytes,uint32_t& handle){
  requireSection(section);if(!payload||!bytes||section.active[threadSlot])throw std::invalid_argument("backed nonempty payload and insertion outside frames required");
  if(firstFree==0xffffffffu&&slots.size()>=0xffffu)throw std::length_error("generation handle index capacity exhausted");
  auto* storage=allocateBytes(sizeof(Record));auto* record=new(storage)Record{};
  uint32_t index=firstFree;
  try{if(index==0xffffffffu){index=uint32_t(slots.size());slots.push_back({});}}
  catch(...){record->~Record();memory.release(storage);throw;}
  auto& slot=slots[index];if(firstFree!=0xffffffffu){firstFree=slot.nextFree;if(firstFree==0xffffffffu)lastFree=0xffffffffu;}
  record->section=&section;record->payload=payload;record->clientId=clientId;record->bytes=bytes;record->handle=(uint32_t(slot.generation)<<16)|(index+1);slot.record=record;slot.nextFree=0xffffffffu;
  section.legacy.bytes+=bytes;++section.legacy.items;legacy.bytes+=bytes;++legacy.items;handle=record->handle;
 }
 void* lock(Section& section,uint32_t handle){requireSection(section);auto* record=inSection(section,handle);if(!record)return nullptr;managerLock(*record);accountLock(*record);return record->payload;}
 uint32_t unlock(Section& section,uint32_t handle){requireSection(section);auto* record=inSection(section,handle);if(!record||!record->holds)throw std::invalid_argument("live held record required");observe(2,section,handle);managerUnlock(*record);accountUnlock(*record);return record->holds;}
 uint32_t begin(Section& section){
  requireSection(section);auto*& active=section.active[threadSlot];
  if(active){if(active->depth==UINT32_MAX)throw std::overflow_error("frame depth overflow");observe(0,section);return ++active->depth;}
  if(!section.freeHead)throw std::invalid_argument("no free frame in supported serialized profile");
  observe(0,section);active=section.freeHead;section.freeHead=active->next;--section.freeCountValue;active->depth=1;active->head=nullptr;active->next=nullptr;return 1;
 }
 void* fetch(Section& section,uint32_t handle){
  requireSection(section);auto* frame=section.active[threadSlot];auto* record=frame?inSection(section,handle):nullptr;
  if(record&&record->holds>uint16_t(UINT16_MAX-(record->linked[frame->id]?1:2)))throw std::overflow_error("temporary frame hold overflow");
  observe(1,section,handle);if(!frame||!record)return nullptr;
  managerLock(*record);
  if(!record->linked[frame->id]){record->linked[frame->id]=true;record->next[frame->id]=frame->head;frame->head=record;lock(section,handle);}
  auto* payload=record->payload;managerUnlock(*record);return payload;
 }
 uint32_t end(Section& section){
  requireSection(section);auto*& active=section.active[threadSlot];if(!active)throw std::invalid_argument("active frame required");
  observe(3,section);if(active->depth>1)return --active->depth;
  auto* record=active->head;while(record){auto* next=record->next[active->id];record->linked[active->id]=false;record->next[active->id]=nullptr;unlock(section,record->handle);record=next;}
  active->head=nullptr;active->depth=0;active->next=section.freeHead;section.freeHead=active;active=nullptr;++section.tagValue;++section.freeCountValue;return 0;
 }
 RemoveResult remove(Section& section,uint32_t handle,void** payload=nullptr,uint32_t* bytes=nullptr,bool notification=true){
  requireSection(section);auto* record=inSection(section,handle);if(!record)return RemoveResult::Invalid;if(record->holds)return RemoveResult::Held;
  if(payload)*payload=record->payload;if(bytes)*bytes=record->bytes;if(notification)notify(*record,3);releaseRecord(*record);return RemoveResult::Removed;
 }
 void retire(Section* section){
  requireThread();const auto found=std::find(sections.begin(),sections.end(),section);if(found==sections.end())throw std::invalid_argument("live owned section required");
  if(section->active[threadSlot]||actualUsage(section).heldItems)throw std::invalid_argument("end frames and release holds before section retirement");
  destroySection(section);*found=sections.back();sections.pop_back();
 }
 void close(){requireThread();for(const auto* section:sections)if(section->active[threadSlot]||actualUsage(section).heldItems)throw std::invalid_argument("release all cache holds before close");for(auto* section:sections)destroySection(section);sections.clear();retired=true;}
};
