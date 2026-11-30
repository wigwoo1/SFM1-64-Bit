#pragma once
// Authored support promoted from frozen listener fixture; correct three-slot
// IGameEventListener2 test ABI adds observable callback and debug-ID methods.
void receiveEvent(uint32_t id,void* event);
struct Listener {virtual ~Listener()=default;virtual void receive(void* event){receiveEvent(id,event);}virtual int debugId(){return 42;}uint32_t id=0;};
struct ListenerGuard {std::array<uint64_t,4> before;Listener value;std::array<uint64_t,4> after;};
std::vector<std::unique_ptr<ListenerGuard>> borrowed;std::vector<std::array<uint8_t,sizeof(Listener)>> borrowedBytes;
uintptr_t listenerPointer(uint32_t id){if(!id)return 0;require(id<=borrowed.size(),"borrowed listener ID");auto p=uintptr_t(&borrowed[id-1]->value);
#ifdef _WIN64
require(p>UINT32_MAX,"borrowed native64 listener address above4GiB");
#endif
return p;}
uint32_t listenerID(uintptr_t p){for(uint32_t i=1;i<=borrowed.size();++i)if(listenerPointer(i)==p)return i;throw std::runtime_error("unknown borrowed listener address");}
void listenerGuards(){uint32_t id=0;for(const auto& v:borrowed){++id;for(auto x:v->before)require(x==0xc1c2c3c4c5c6c7c8ull,"listener prefix");for(auto x:v->after)require(x==0xc1c2c3c4c5c6c7c8ull,"listener suffix");require(v->value.id==id&&std::memcmp(&v->value,borrowedBytes[id-1].data(),sizeof(Listener))==0,"whole borrowed listener object unchanged");}}
struct WrapperHistory {uintptr_t pointer;uint32_t listener,mode;};std::vector<WrapperHistory> history;
uint32_t wrapperID(uintptr_t p){for(uint32_t i=0;i<history.size();++i)if(history[i].pointer==p)return i+1;throw std::runtime_error("unknown wrapper identity");}
void remember(uintptr_t p,uintptr_t listener,uint32_t mode){for(const auto& v:history)if(v.pointer==p)return;require(mode<=1,"wrapper mode");history.push_back({p,listenerID(listener),mode});}
std::vector<std::string> warnings;
#ifndef _WIN64
constexpr uintptr_t managerAddress=0x106443c8;auto* const manager=reinterpret_cast<uint8_t*>(managerAddress);
unsigned exits=0,workerEntries=0,recursiveEntries=0,removeEntries=0;uint32_t retainedCount=0;uintptr_t retainedTree=0;
std::array<uint8_t,0xa8> emptyManager{};std::array<uint8_t,0x4c> filenameManager{};
void managerRegistration(unsigned slot,CONTEXT& c){require(slot==0&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==0x10317540&&++exits==1,"actual manager cleanup registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void membershipObservation(unsigned slot,CONTEXT& c){require((slot==1?c.Esi:c.Ecx)==managerAddress,"real membership receiver");const auto owner=rd<uint32_t>(manager,0x9c),depth=rd<uint32_t>(manager,0xa0);if(slot==0){require(owner==GetCurrentThreadId()&&depth==1,"actual outer add lock");++workerEntries;}else if(slot==1){require(owner==GetCurrentThreadId()&&depth==2,"actual recursive worker lock");++recursiveEntries;}else{require(slot==2&&owner==0&&depth==0,"remove entry unlocked");++removeEntries;}c.EFlags|=0x10000;}
void __fastcall forbiddenLock(void*,void*,uint32_t,uint32_t){throw std::runtime_error("unexpected contention");}
void __cdecl forbiddenMessage(const char*,...){throw std::runtime_error("unexpected diagnostic");}
void __cdecl missingMessage(const char* fmt,...){require(uintptr_t(fmt)==0x103554e0,"actual missing event format");va_list args;va_start(args,fmt);auto* name=va_arg(args,const char*);require(name!=nullptr,"missing event name argument");warnings.emplace_back(name);va_end(args);}
void claim(std::vector<const void*>& a,const void* p,size_t size);
void inspectSlots(std::ostream& out,const void* vector,std::vector<const void*>& allocations,bool global){auto pointer=rd<uint32_t>(vector,0),cap=rd<uint32_t>(vector,4),count=rd<uint32_t>(vector,12);require(rd<uint32_t>(vector,8)==0&&rd<uint32_t>(vector,16)==pointer&&count<=cap,"all five pointer vector fields");require(cap==0||(cap>=8&&cap<=128&&(cap&(cap-1))==0),"pointer capacity growth");emit(out,cap);emit(out,count);if(!cap){require(pointer==0&&count==0,"empty vector storage");return;}auto* data=reinterpret_cast<const uint8_t*>(uintptr_t(pointer));claim(allocations,data,size_t(cap)*4);std::vector<uint32_t> active;
 for(uint32_t i=0;i<cap;++i){auto raw=rd<uint32_t>(data,i*4);if(i<count){auto* w=reinterpret_cast<void*>(uintptr_t(raw));require(live(w)&&block(w).size==8,"live original wrapper");if(global){remember(raw,rd<uint32_t>(w,0),rd<uint32_t>(w,4));claim(allocations,w,8);}}uint32_t id=raw==0xa5a5a5a5?UINT32_MAX:wrapperID(raw);emit(out,id);if(i<count){require(id!=UINT32_MAX&&std::find(active.begin(),active.end(),id)==active.end(),"unique active wrapper entries");active.push_back(id);}}
}
#else
struct Storage {
 uintptr_t* allocate(size_t bytes){return reinterpret_cast<uintptr_t*>(::allocate(bytes));}
 uintptr_t* reallocate(uintptr_t* p,size_t bytes){return reinterpret_cast<uintptr_t*>(resize(p,bytes));}
 void release(uintptr_t* p){::release(p);}
 uintptr_t newWrapper(uintptr_t listener,uint32_t mode){auto* p=new(::allocate(sizeof(SourceEventListenerWrapperCandidate))) SourceEventListenerWrapperCandidate{listener,mode};require(uintptr_t(p)>UINT32_MAX,"owned wrapper above4GiB");remember(uintptr_t(p),listener,mode);return uintptr_t(p);}
 SourceEventListenerWrapperCandidate& wrapper(uintptr_t p){require(live(reinterpret_cast<void*>(p)),"owned live wrapper");return *reinterpret_cast<SourceEventListenerWrapperCandidate*>(p);}
 void retireWrapper(uintptr_t p){wrapper(p).~SourceEventListenerWrapperCandidate();::release(reinterpret_cast<void*>(p));}
} storage;
struct Guarded {std::array<uint64_t,4> before;SourceEventSchemaRegistryCandidate schemas;SourceEventDebugConfigurationCandidate debug;std::array<uint64_t,4> after;};
void ownGuards(const Guarded& g){for(auto v:g.before)require(v==0xf1e2d3c4b5a69788ull,"owned prefix");for(auto v:g.after)require(v==0xf1e2d3c4b5a69788ull,"owned suffix");require(uintptr_t(&g)>UINT32_MAX,"owned manager above4GiB");require(!g.debug.values[1].enabled(),"constructed default debug config");}
using Registry=SourceEventListenerRegistryCandidate<Storage>;
void writeSlots(std::ostream& out,const Registry::Slots& s){emit(out,uint32_t(s.capacity));emit(out,s.count);if(s.capacity)require(uintptr_t(s.data)>UINT32_MAX&&live(s.data)&&block(s.data).size==size_t(s.capacity)*sizeof(uintptr_t),"native-width owned storage");for(int32_t i=0;i<s.capacity;++i){auto raw=s.data[i];emit(out,raw==uintptr_t(0xa5a5a5a5a5a5a5a5ull)?UINT32_MAX:wrapperID(raw));}}
std::string registry(const SourceEventSchemaRegistryCandidate& schemas,const Registry& memberships){std::ostringstream out(std::ios::binary);writeSlots(out,memberships.listeners);emit(out,uint32_t(schemas.descriptors.size()));require(memberships.events.size()==schemas.descriptors.size(),"composed descriptor memberships");for(size_t i=0;i<schemas.descriptors.size();++i){const auto& d=schemas.descriptors[i];text(out,d.name);emit(out,uint32_t(d.local));emit(out,uint32_t(d.reliable));writeNode(out,d.fields);writeSlots(out,memberships.events[i]);}return out.str();}
#endif
#include "registered_event_service_inspection_fixture.h"
void writeHistory(std::ostream& out){emit(out,uint32_t(history.size()));for(const auto& h:history){const bool alive=live(reinterpret_cast<void*>(h.pointer));if(alive){
#ifndef _WIN64
 require(block(reinterpret_cast<void*>(h.pointer)).size==8&&rd<uint32_t>(reinterpret_cast<void*>(h.pointer),0)==listenerPointer(h.listener)&&rd<uint32_t>(reinterpret_cast<void*>(h.pointer),4)==h.mode,"entire immutable8byte wrapper");
#else
 const auto& w=storage.wrapper(h.pointer);require(w.listener==listenerPointer(h.listener)&&w.mode==h.mode,"typed wrapper fields");
#endif
 }emit(out,h.listener);emit(out,h.mode);emit(out,uint32_t(alive));}}
