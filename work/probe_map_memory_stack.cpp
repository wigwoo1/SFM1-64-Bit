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

int main(int argc,char** argv){try{
 require(argc==3,"private engine or dash,and disposable output required");const auto output=std::filesystem::absolute(argv[2]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated D output");
#ifndef _WIN64
 const auto input=std::filesystem::canonical(argv[1]);require(input.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private D engine input only");AddVectoredExceptionHandler(0,&diagnostic);
 NativePrivateWorldImageFixture image(input.string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);auto kernel=GetModuleHandleA("kernel32.dll");require(kernel!=nullptr,"real OS module");
 require(GetProcAddress(kernel,"VirtualAlloc")&&GetProcAddress(kernel,"VirtualFree")&&GetProcAddress(kernel,"GetSystemInfo"),"real OS exports");
 wr<uint32_t>(image.base,0x31a138,uint32_t(uintptr_t(&observedVirtualAlloc)));wr<uint32_t>(image.base,0x31a13c,uint32_t(uintptr_t(&observedVirtualFree)));wr<uint32_t>(image.base,0x31a160,uint32_t(uintptr_t(GetProcAddress(kernel,"GetSystemInfo"))));
 const std::vector<uint8_t> imageBefore(image.base,image.base+image.size);
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},captureMemoryExits};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10311690)();reinterpret_cast<void(__cdecl*)()>(0x103116c0)();capture.configure(false);require(capture.hits==2,"only actual memory/control registration captures");}
 controlPayload=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(trackingControl),36)));checkTracking(false);require(liveCount()==2,"separate genuine CRT/control storage");Stack stack;
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-","native64 memory without original runtime inputs");Stack stack;
#endif
 osEvents.reserve(16);std::ofstream out(output,std::ios::binary);require(bool(out),"memory stream opens");snapshotMemory(out,stack,0);stack.initialize();modelCommitted=initialBytes;snapshotMemory(out,stack,1);
 std::memset(stack.data(),0xa5,initialBytes);std::fill(expectedPayload.begin(),expectedPayload.begin()+initialBytes,uint8_t(0xa5));snapshotMemory(out,stack,2);
 allocateCase(out,stack,3,0,true);allocateCase(out,stack,4,1,false);allocateCase(out,stack,5,17,true);allocateCase(out,stack,6,32768,true);allocateCase(out,stack,7,8192,true);allocateCase(out,stack,8,33u*1024u*1024u,true);
 stack.rewind(64,true);modelCursor=64;std::fill(expectedPayload.begin()+initialBytes,expectedPayload.begin()+modelCommitted,uint8_t(0));modelCommitted=initialBytes;snapshotMemory(out,stack,9);
 allocateCase(out,stack,10,17,false);stack.reset(false);modelCursor=0;snapshotMemory(out,stack,11);allocateCase(out,stack,12,1,false);
 stack.reset(true);std::fill(expectedPayload.begin(),expectedPayload.begin()+modelCommitted,uint8_t(0));modelCursor=modelCommitted=0;snapshotMemory(out,stack,13);allocateCase(out,stack,14,0,true);
#ifdef _WIN64
 const auto before=stack.observation();const auto eventCount=osEvents.size();unsigned refusals=0;auto refuse=[&](auto action){bool caught=false;try{action();}catch(const std::invalid_argument&){caught=true;}catch(const std::length_error&){caught=true;}require(caught&&stack.observation()==before&&eventCount==osEvents.size(),"native unsupported input refuses before OS/state changes");++refusals;};refuse([&]{stack.initialize();});refuse([&]{stack.allocateUntracked(SIZE_MAX,true);});refuse([&]{stack.rewind(1024,false);});require(refusals==3,"native ownership/extent refusals");
#endif
 stack.close();modelCursor=modelCommitted=0;snapshotMemory(out,stack,15);require(phaseCount==16&&allocationsMade==9&&osEvents.size()==8&&!reservationLive,"complete real map memory operation profile");out.close();require(bool(out),"memory wire closes");
#ifndef _WIN64
 const auto finalOwnerState=stack.observation();image.verify();checkTracking(false);reinterpret_cast<void(__cdecl*)()>(uintptr_t(exitCallbacks[1]))();checkTracking(true);require(stack.observation()==finalOwnerState&&liveCount()==1,"actual control cleanup preserves retired owner and leaves CRT only");
 // Whole-image comparison permits only the independently checked owner/control
 // and actual pending head; all other mutable and executable bytes must match.
 auto finalExpected=imageBefore;std::memcpy(finalExpected.data()+0x6702e8,reinterpret_cast<void*>(memoryOwner),36);std::memcpy(finalExpected.data()+0x670310,reinterpret_cast<void*>(trackingControl),88);wr<uint32_t>(finalExpected.data(),0x6a7630,uint32_t(trackingControl));
 require(std::memcmp(finalExpected.data(),image.base,image.size)==0,"whole image outside independently checked memory/control state unchanged");
 const auto virtualAllocIAT=rd<uint32_t>(runtime.before.data(),0x31a138),virtualFreeIAT=rd<uint32_t>(runtime.before.data(),0x31a13c),systemInfoIAT=rd<uint32_t>(runtime.before.data(),0x31a160);
 wr<uint32_t>(image.base,0x31a138,virtualAllocIAT);wr<uint32_t>(image.base,0x31a13c,virtualFreeIAT);wr<uint32_t>(image.base,0x31a160,systemInfoIAT);
 auto retiredImage=runtime.stop();require(stack.observation()==finalOwnerState,"CRT cleanup preserves independently checked retired memory owner");checkTracking(true);std::memcpy(retiredImage.data()+0x6702e8,reinterpret_cast<void*>(memoryOwner),36);std::memcpy(retiredImage.data()+0x670310,reinterpret_cast<void*>(trackingControl),88);wr<uint32_t>(retiredImage.data(),0x6a7630,uint32_t(trackingControl));require(std::memcmp(retiredImage.data(),image.base,image.size)==0,"whole actual memory/control/CRT retirement image");image.verify();
#endif
 guards();require(liveCount()==0,"selected guarded storage balanced");std::cout<<"{\"passed\":true,\"snapshots\":16,\"allocations\":9,\"os_calls\":8,\"reserve_bytes\":50331648,\"initial_commit_bytes\":33554432}\n";
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
