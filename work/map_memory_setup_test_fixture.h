// Mechanically checked helper prefix; frozen parent remains unchanged.
// TEST ONLY original map backing service versus native-width owned OS memory.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "source_map_memory_stack_candidate.h"
#include <filesystem>

constexpr uint32_t reservationBytes=48u*1024u*1024u,initialBytes=32u*1024u*1024u;
uint8_t* reservationAnchor=nullptr;bool reservationLive=false;
std::vector<std::array<uint32_t,6>> osEvents;
uint32_t offset(const void* p){if(!p)return 0;const auto value=uintptr_t(p),anchor=uintptr_t(reservationAnchor);require(anchor&&value>=anchor&&value-anchor<=reservationBytes,"actual reservation-relative address");return uint32_t(value-anchor);}
LPVOID WINAPI observedVirtualAlloc(LPVOID address,SIZE_T size,DWORD kind,DWORD protection){
 require(size<=UINT32_MAX,"bounded OS allocation size");const auto relative=offset(address);auto* result=VirtualAlloc(address,size,kind,protection);require(result!=nullptr,"real successful OS allocation");
 if(kind==MEM_RESERVE){require(!reservationAnchor&&!address&&size==reservationBytes&&protection==PAGE_NOACCESS,"actual sole reservation");reservationAnchor=static_cast<uint8_t*>(result);reservationLive=true;}
 else require(kind==MEM_COMMIT&&reservationLive&&result==address&&protection==PAGE_READWRITE,"actual backed OS commit");
 osEvents.push_back({kind==MEM_RESERVE?1u:2u,relative,uint32_t(size),kind,protection,1});return result;
}
BOOL WINAPI observedVirtualFree(LPVOID address,SIZE_T size,DWORD kind){
 require(reservationLive&&size<=UINT32_MAX&&(kind==MEM_DECOMMIT||kind==MEM_RELEASE),"actual owned OS retirement");const auto relative=offset(address);const auto result=VirtualFree(address,size,kind);require(result!=0,"real successful OS retirement");
 if(kind==MEM_RELEASE){require(address==reservationAnchor&&size==0,"actual sole reservation release");reservationLive=false;}
 osEvents.push_back({kind==MEM_RELEASE?4u:3u,relative,uint32_t(size),kind,0,1});return result;
}
struct MapOS {
 static uint32_t pageSize(){SYSTEM_INFO info{};GetSystemInfo(&info);return info.dwPageSize;}
 static void* allocate(void* address,size_t bytes,uint32_t kind,uint32_t protection){return observedVirtualAlloc(address,bytes,kind,protection);}
 static bool release(void* address,size_t bytes,uint32_t kind){return observedVirtualFree(address,bytes,kind)!=0;}
};
std::vector<uint8_t> expectedPayload(reservationBytes,0);
uint32_t modelCursor=0,modelCommitted=0;unsigned phaseCount=0,allocationsMade=0;

#ifndef _WIN64
constexpr uintptr_t memoryOwner=0x106702e8,trackingControl=0x10670310;
std::array<uint32_t,2> exitCallbacks{};unsigned exitCount=0;void* controlPayload=nullptr;
void captureMemoryExits(unsigned slot,CONTEXT& context){
 require(slot==0&&exitCount<2,"actual memory/control exit requests");const auto callback=rd<uint32_t>(reinterpret_cast<void*>(context.Esp),4);require(callback==(exitCount?0x10318eb0u:0x10318ea0u),"actual memory/control cleanup identity");exitCallbacks[exitCount++]=callback;PrivateX86BoundaryObserverFixture::returnCdecl(context);
}
void checkTracking(bool retired){
 std::array<uint8_t,88> wanted{};for(const auto& field:std::vector<std::pair<unsigned,uint32_t>>{{0,retired?0x103b6cacu:0x103b6efcu},{12,0x10366580},{16,0x1031c308},{20,0x4000},{24,0x103b6ed8},{28,uint32_t(trackingControl)},{32,0x1031ebfc},{36,retired?0u:uint32_t(uintptr_t(controlPayload))},{40,2}})wr<uint32_t>(wanted.data(),field.first,field.second);
 require(std::memcmp(reinterpret_cast<void*>(trackingControl),wanted.data(),wanted.size())==0,"complete actual tracking-control state");require(rd<uint32_t>(reinterpret_cast<void*>(0x106a7630),0)==trackingControl&&rd<uint32_t>(reinterpret_cast<void*>(0x106a7634),0)==0,"real pending unregistered control membership");
 require(controlPayload&&block(controlPayload).size==2&&live(controlPayload)==!retired,"tracking control owned string lifetime");if(!retired)require(rd<uint16_t>(controlPayload,0)==0x30,"real copied zero default");
}
struct Stack {
 uint8_t* data()const{return reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(memoryOwner),12)));}
 std::array<uint32_t,9> observation()const{
  std::array<uint32_t,9> result{};std::memcpy(result.data(),reinterpret_cast<void*>(memoryOwner),36);for(unsigned i=0;i<3;++i)result[i]=offset(reinterpret_cast<void*>(uintptr_t(result[i])));require(!result[3]||result[3]==uintptr_t(reservationAnchor),"real sole owner base");result[3]=result[3]?1u:0u;return result;
 }
 void initialize(){require(reinterpret_cast<bool(__thiscall*)(void*,uint32_t,uint32_t,uint32_t,uint32_t)>(0x102584d0)(reinterpret_cast<void*>(memoryOwner),reservationBytes,65536,initialBytes,16),"actual whole reserve/initialize method");}
 void* allocateUntracked(uint32_t bytes,bool clear){checkTracking(false);return reinterpret_cast<void*(__cdecl*)(uint32_t,const char*,bool)>(0x101e52a0)(bytes,allocationsMade==3?"edicts":allocationsMade==4?"edictchangeinfo":"owned_memory",clear);}
 void rewind(uint32_t mark,bool decommit){reinterpret_cast<void(__thiscall*)(void*,uint32_t,bool)>(0x10258700)(reinterpret_cast<void*>(memoryOwner),mark,decommit);}
 void reset(bool decommit){reinterpret_cast<void(__thiscall*)(void*,bool)>(0x10258490)(reinterpret_cast<void*>(memoryOwner),decommit);}
 void close(){require(exitCount==2,"real captured memory exit available");reinterpret_cast<void(__cdecl*)()>(uintptr_t(exitCallbacks[0]))();}
};
#else
using Stack=SourceMapMemoryStackCandidate<MapOS>;
#endif

void checkPages(uint32_t committed){
 if(!reservationAnchor){require(!reservationLive&&!committed,"no OS region before initialize");return;}
 for(size_t at=0;at<reservationBytes;){MEMORY_BASIC_INFORMATION info{};auto* address=reservationAnchor+at;require(VirtualQuery(address,&info,sizeof(info))==sizeof(info),"real OS page query");
  if(reservationLive){require(info.AllocationBase==reservationAnchor&&info.Type==MEM_PRIVATE,"actual private reservation ownership");if(at<committed)require(info.State==MEM_COMMIT&&info.Protect==PAGE_READWRITE,"actual committed writable pages");else require(info.State==MEM_RESERVE,"remaining pages reserved only");}
  else require(info.State==MEM_FREE&&info.AllocationBase==nullptr,"actual entire reservation released");
  const auto end=uintptr_t(info.BaseAddress)+info.RegionSize;require(end>uintptr_t(address),"real page-query progress");const auto next=size_t(end-uintptr_t(reservationAnchor));require(!(at<committed&&next>committed),"page boundary agrees with committed limit");at=next;
 }
}
void snapshotMemory(std::ostream& out,Stack& stack,unsigned phase){
 const auto state=stack.observation();require(state[0]==modelCursor&&state[1]==modelCommitted,"actual cursor/commit match authored operation model");checkPages(modelCommitted);
 if(modelCommitted)require(reservationLive&&stack.data()==reservationAnchor&&std::memcmp(reservationAnchor,expectedPayload.data(),modelCommitted)==0,"every committed payload byte matches authored retention/clear model");
 if(reservationLive){require(state[3]==1&&state[2]==reservationBytes&&state[5]==reservationBytes,"actual reservation bounds");
#ifdef _WIN64
  require(uintptr_t(stack.data())>UINT32_MAX&&uintptr_t(&stack)>UINT32_MAX,"fullwidth native owner/reservation addresses");
#endif
 }
 emit(out,uint32_t(phase));for(auto v:state)emit(out,v);emit(out,uint32_t(osEvents.size()));for(const auto& event:osEvents)for(auto v:event)emit(out,v);require(bool(out),"memory state/event stream");guards();++phaseCount;
}
uint8_t authoredByte(unsigned id,uint32_t index){return uint8_t((index*19u+id*41u)^(index>>9));}
void allocateCase(std::ostream& out,Stack& stack,unsigned phase,uint32_t bytes,bool clear){
 const auto previous=modelCursor,oldCommitted=modelCommitted,extent=bytes?(bytes+15u)&~15u:16u;auto* pointer=static_cast<uint8_t*>(stack.allocateUntracked(bytes,clear));
 require(pointer==reservationAnchor+previous,"actual allocator returns owned prior cursor");modelCursor+=extent;modelCommitted=(modelCursor>oldCommitted?(modelCursor+65535u)&~65535u:oldCommitted);
 if(modelCommitted>oldCommitted)std::fill(expectedPayload.begin()+oldCommitted,expectedPayload.begin()+modelCommitted,uint8_t(0));if(clear)std::fill(expectedPayload.begin()+previous,expectedPayload.begin()+modelCursor,uint8_t(0));snapshotMemory(out,stack,phase);
 ++allocationsMade;for(uint32_t i=0;i<extent;++i){const auto byte=authoredByte(allocationsMade,i);pointer[i]=byte;expectedPayload[previous+i]=byte;}
}

