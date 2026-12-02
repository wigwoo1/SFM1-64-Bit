// TEST ONLY: normal private tier0 load/setter/unload, never original SFM.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN64
#include "source_symbol_search_path_owner_candidate.h"
#else
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
template<class T>T read(const void* p,size_t off=0){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+off,sizeof(v));return v;}
template<class T>void put(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
void text(std::ostream& out,const std::string& s){put(out,uint32_t(s.size()));out.write(s.data(),s.size());}
struct LogicalPath {bool present=false,refresh=false;std::string value;};
struct Counts {unsigned allocations=0,frees=0,backendCalls=0,backendReturns=0,heapFrees=0,cleanupCalls=0,cleanupBackend=0,cleanupReturns=0;};
#ifndef _WIN64
struct PrivateTier {
 HMODULE module=nullptr;uint8_t* base=nullptr;std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 explicit PrivateTier(const std::filesystem::path& path){
  require(!GetModuleHandleW(L"tier0.dll"),"tier0 initially absent from disposable probe");
  module=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(module!=nullptr,"normal private tier0 initialization");base=reinterpret_cast<uint8_t*>(module);
  std::array<wchar_t,512> loaded{};require(GetModuleFileNameW(module,loaded.data(),DWORD(loaded.size()))>0&&std::filesystem::equivalent(path,loaded.data()),"exact private tier0 loaded");
  auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
  for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({base+s.VirtualAddress,std::vector<uint8_t>(base+s.VirtualAddress,base+s.VirtualAddress+s.Misc.VirtualSize)});}
 }
 void verify()const{for(const auto& row:code)require(std::memcmp(row.first,row.second.data(),row.second.size())==0,"all original executable bytes intact");}
 ~PrivateTier(){if(module)FreeLibrary(module);}
};
PrivateTier* provider=nullptr;LogicalPath wanted;Counts counts;const char* callerInput=nullptr;
uint32_t livePath=0,pendingFree=0,pendingReturn=0;bool unloading=false;
enum class Phase {Idle,Allocated,BackendReturn,HeapFree,HeapReturn,Freed,CleanupReturn};Phase phase=Phase::Idle;
uint32_t address(uint32_t rva){return uint32_t(uintptr_t(provider->base)+rva);}
void changeFourth(CONTEXT& c,uint32_t next){auto* f=PrivateX86BoundaryObserverFixture::active;require(f!=nullptr,"live current-thread observer");f->entries[3]=next;c.Dr3=next;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;}
std::array<uint8_t,76> predictedOwner(uint32_t path,bool refresh){
 std::array<uint8_t,76> bytes{};bytes[1]=uint8_t(refresh);
 auto store=[&](size_t offset,uint32_t value){std::memcpy(bytes.data()+offset,&value,4);};store(12,path);
 const std::array<uint32_t,13> callbacks{{0xe460,0x81e0,0xe440,0x7a60,0x7a40,0xe460,0xe460,0xe450,0xe460,0x8200,0x8200,0xe470,0xe480}};
 for(size_t i=0;i<callbacks.size();++i)store(24+i*4,address(callbacks[i]));return bytes;
}
void verifyOwner(bool freed=false){const auto bytes=predictedOwner(livePath,wanted.refresh);require(std::memcmp(provider->base+0x78760,bytes.data(),bytes.size())==0,"complete symbol owner equals independent prediction;mutex unheld,backend unavailable");if(livePath&&!freed)require(wanted.present&&std::strcmp(reinterpret_cast<const char*>(uintptr_t(livePath)),wanted.value.c_str())==0,"genuine stored independent path bytes");provider->verify();}
void observe(unsigned slot,CONTEXT& c){
 const auto* stack=reinterpret_cast<const uint32_t*>(c.Esp);
 if(slot==0){
  if(unloading){require(c.Eip==address(0x2e410)&&counts.cleanupCalls==0&&phase==Phase::Idle,"genuine registered cleanup entered once through FreeLibrary");verifyOwner();++counts.cleanupCalls;}
  else {require(stack[0]==address(0xe7eb)&&stack[1]==wanted.value.size()+1&&wanted.present&&!livePath&&phase==Phase::Idle,"actual setter allocation size/order");++counts.allocations;phase=Phase::Allocated;changeFourth(c,address(0xe7eb));}
 }else if(slot==1){
  if(stack[0]==address(unloading?0x2e43b:0xe7c6)){
   require(livePath&&stack[1]==livePath&&phase==Phase::Idle,"actual free exact previous symbol path owner once");pendingFree=livePath;pendingReturn=stack[0];
   require(HeapValidate(reinterpret_cast<HANDLE>(uintptr_t(read<uint32_t>(provider->base,0x7afb4))),0,reinterpret_cast<void*>(uintptr_t(pendingFree)))!=0,"path is live on actual tier0 CRT heap before free");
   phase=Phase::HeapFree;changeFourth(c,read<uint32_t>(provider->base,0x2f0b0));
  }
 }else if(slot==2){
  if(unloading){require(counts.cleanupCalls==1&&stack[0]==address(0x2e41c)&&stack[1]==0&&phase==Phase::Idle,"genuine compiled cleanup backend receiver");++counts.cleanupBackend;phase=Phase::CleanupReturn;changeFourth(c,address(0x2e41c));}
  else {require(stack[0]==address(0xe80b)&&stack[1]==0&&stack[2]==livePath&&livePath!=uintptr_t(callerInput)&&phase==Phase::BackendReturn,"actual compiled unavailable symbol backend receives owned copy and handle0");require(std::memcmp(reinterpret_cast<void*>(uintptr_t(livePath)),wanted.value.c_str(),wanted.value.size()+1)==0,"actual memcpy includes terminating NUL before backend call");require(read<uint32_t>(provider->base,0x78770)==GetCurrentThreadId()&&read<uint32_t>(provider->base,0x78774)==1,"actual setter mutex held during backend call");++counts.backendCalls;}
 }else{
  switch(phase){
   case Phase::Allocated:{require(c.Eax&&c.Eax!=uintptr_t(callerInput),"actual allocator returns distinct owner");livePath=c.Eax;const auto extent=HeapSize(reinterpret_cast<HANDLE>(uintptr_t(read<uint32_t>(provider->base,0x7afb4))),0,reinterpret_cast<void*>(uintptr_t(livePath)));require(extent!=SIZE_T(-1)&&extent>=wanted.value.size()+1,"actual CRT heap allocation extent");phase=Phase::BackendReturn;changeFourth(c,address(0xe80b));break;}
   case Phase::BackendReturn:require(c.Eax==0,"actual unavailable backend returned FALSE,not simulated success");++counts.backendReturns;phase=Phase::Idle;changeFourth(c,0);break;
   case Phase::HeapFree:if(stack[0]==address(0x1c67f)&&stack[3]==pendingFree){require(stack[1]==read<uint32_t>(provider->base,0x7afb4)&&stack[2]==0,"actual HeapFree receives original runtime heap and exact owner");phase=Phase::HeapReturn;changeFourth(c,address(0x1c67f));}break;
   case Phase::HeapReturn:require(c.Eax!=0,"real OS HeapFree succeeds");++counts.heapFrees;phase=Phase::Freed;changeFourth(c,pendingReturn);break;
   case Phase::Freed:require(read<uint32_t>(provider->base,0x7876c)==pendingFree,"actual original cleanup/free does not fabricate NULL publication");++counts.frees;if(unloading)verifyOwner(true);livePath=0;pendingFree=0;pendingReturn=0;phase=Phase::Idle;changeFourth(c,0);break;
   case Phase::CleanupReturn:require(c.Eax==1,"actual compiled cleanup fallback returned TRUE");++counts.cleanupReturns;verifyOwner();phase=Phase::Idle;changeFourth(c,0);break;
   default:require(false,"unexpected symbol observation phase");
  }
 }
 c.EFlags|=0x10000; // Resume every genuine instruction/call. Never returnCdecl.
}
#endif
int main(int argc,char** argv){try{
 require(argc==5,"private-tier0-or-dash/fixture-root/wire/lifetime-report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 const auto root=std::filesystem::canonical(argv[2]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated symbol fixture root");
 std::ofstream out(argv[3],std::ios::binary),report(argv[4],std::ios::binary);require(bool(out)&&bool(report),"symbol outputs");
 const std::string pathA=(root/"symbol-path-A").string(),pathB=(root/"symbol-path-B").string();require(pathA.size()<200&&pathB.size()<200,"bounded private symbol strings");
 const auto cwd=std::filesystem::current_path();
 for(unsigned profile=0;profile<2;++profile){
  LogicalPath state;
#ifndef _WIN64
  const auto dll=std::filesystem::canonical(argv[1]);require(dll.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private tier0 only");PrivateTier tier(dll);provider=&tier;wanted={};counts={};livePath=pendingFree=pendingReturn=0;unloading=false;phase=Phase::Idle;
  auto set=reinterpret_cast<void(__cdecl*)(const char*)>(GetProcAddress(tier.module,"SetStackTranslationSymbolSearchPath"));require(uintptr_t(set)==address(0xf380),"exact genuine symbol setter export");verifyOwner();
#else
  require(sizeof(void*)==8&&std::string(argv[1])=="-","native64 no original DLL input");SourceSymbolSearchPathOwnerCandidate owner;require(uintptr_t(&owner)>UINT32_MAX,"native symbol owner pointer width");
#endif
  for(unsigned stage=0;stage<10;++stage){
   std::array<uint8_t,288> input;input.fill(0xa5);auto expectedInput=input;char* value=reinterpret_cast<char*>(input.data()+16);bool invoke=true;
   if(stage==0||stage==3)invoke=false;
   const bool nullValue=stage==1||stage==6||stage==7||(stage==9&&profile==0);
   if(invoke){if(!nullValue){state.present=true;state.refresh=true;state.value=stage==4||stage==8?pathB:stage==5?"":pathA;std::memcpy(value,state.value.c_str(),state.value.size()+1);}else{state.present=false;state.value.clear();}expectedInput=input;
#ifndef _WIN64
    wanted=state;callerInput=nullValue?nullptr:value;
    {PrivateX86BoundaryObserverFixture observer{{address(0x1e482),address(0x1e4d9),address(0x7a40),0},observe};observer.configure(true);set(callerInput);observer.configure(false);}
    require(phase==Phase::Idle&&!pendingFree,"genuine setter observations complete");if(nullValue)livePath=0;verifyOwner();
#else
    owner.set(nullValue?nullptr:value);
#endif
   }
   // Caller bytes and guards must remain untouched by the setter.
   require(input==expectedInput,"setter preserves caller bytes and guards");
   // Destroy caller contents after every operation; the stored path must survive.
   std::memset(value,'!',240);
#ifndef _WIN64
   verifyOwner();const bool present=livePath!=0,refresh=read<uint8_t>(tier.base,0x78761)!=0;const std::string actual=present?reinterpret_cast<const char*>(uintptr_t(livePath)):"";
#else
   const auto snapshot=owner.snapshot();const bool present=snapshot.path.has_value(),refresh=snapshot.refreshPending;const std::string actual=present?*snapshot.path:"";if(present)require(uintptr_t(snapshot.path->data())>UINT32_MAX,"native string addresses preserve full pointer width");
#endif
   require(present==state.present&&refresh==state.refresh&&actual==state.value,"stored-path state matches independent input sequence");put(out,profile);put(out,stage);put(out,uint32_t(present));put(out,uint32_t(refresh));text(out,actual);
  }
#ifndef _WIN64
  unloading=true;{PrivateX86BoundaryObserverFixture observer{{address(0x2e410),address(0x1e4d9),address(0x81e0),0},observe};observer.configure(true);require(FreeLibrary(tier.module)!=0,"normal tier0 unload");tier.module=nullptr;observer.configure(false);}
  require(phase==Phase::Idle&&!livePath&&!pendingFree&&counts.allocations==counts.frees&&counts.frees==counts.heapFrees&&counts.backendCalls==counts.allocations&&counts.backendReturns==counts.allocations&&counts.cleanupCalls==1&&counts.cleanupBackend==1&&counts.cleanupReturns==1,"real normal cleanup balances every selected string owner");require(!GetModuleHandleW(L"tier0.dll"),"tier0 really unloaded");MEMORY_BASIC_INFORMATION memory{};require(VirtualQuery(tier.base,&memory,sizeof(memory))==sizeof(memory)&&memory.State==MEM_FREE,"actual private module memory unmapped after cleanup");
  put(report,profile);for(auto v:{counts.allocations,counts.frees,counts.backendCalls,counts.backendReturns,counts.heapFrees,counts.cleanupCalls,counts.cleanupBackend,counts.cleanupReturns})put(report,v);provider=nullptr;
#else
  // Each profile ends its actual native RAII owner at this scope boundary.
  SourceSymbolSearchPathOwnerCandidate independent;const auto empty=independent.snapshot();require(!empty.path&&!empty.refreshPending,"native owners do not share storage or sticky state");put(report,profile);
#endif
  require(std::filesystem::current_path()==cwd,"symbol path storage never changes CWD");
 }
 out.close();report.close();require(bool(out)&&bool(report),"symbol outputs close");std::cout<<"{\"passed\":true,\"profiles\":2,\"states\":20}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"SYMBOL_PATH_FAILED: "<<e.what()<<'\n';return 1;}}
