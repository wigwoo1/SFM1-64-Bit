// Private x86 reference only. Normal copied-provider initialization, no code
// replacement or original installation writes. Deliberately no model records.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "private_x86_boundary_observer_fixture.h"
void require(bool v,const char* m){if(!v){std::cerr<<"REFERENCE_ASSERTION: "<<m<<'\n';throw std::runtime_error(m);}}
template<class T>T rd(const void* p,size_t n){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+n,sizeof(v));return v;}
template<class T>void emit(std::ostream& s,T v){s.write(reinterpret_cast<const char*>(&v),sizeof(v));}
using Factory=void*(__cdecl*)(const char*,int*);
using Void=void(__thiscall*)(void*);
using Int=int(__thiscall*)(void*);
using Connect=bool(__thiscall*)(void*,Factory);
uintptr_t* vt(void* p){return *static_cast<uintptr_t**>(p);}
struct Module {
 HMODULE handle=nullptr;std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 Module(const std::filesystem::path& path){
  handle=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(handle!=nullptr,"normal private module load");
  std::array<wchar_t,32768> actual{};require(GetModuleFileNameW(handle,actual.data(),DWORD(actual.size()))!=0,"loaded module path");require(std::filesystem::equivalent(path,actual.data()),"actual module is the private copy");
  auto* b=reinterpret_cast<const uint8_t*>(handle);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
  require(nt->FileHeader.Machine==IMAGE_FILE_MACHINE_I386,"original reference module x86");
  for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& section=IMAGE_FIRST_SECTION(nt)[i];if(section.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({b+section.VirtualAddress,std::vector<uint8_t>(b+section.VirtualAddress,b+section.VirtualAddress+section.Misc.VirtualSize)});}
 }
 uintptr_t at(uint32_t preferred)const{return uintptr_t(handle)+preferred-0x10000000u;}
 Factory factory()const{auto f=reinterpret_cast<Factory>(GetProcAddress(handle,"CreateInterface"));require(f!=nullptr,"real provider factory export");return f;}
 void verify()const{for(const auto& c:code)require(std::memcmp(c.first,c.second.data(),c.second.size())==0,"original executable page changed");}
 void unload(){verify();require(FreeLibrary(handle)!=0,"normal provider unload");handle=nullptr;}
 ~Module(){if(handle&&!std::uncaught_exceptions())FreeLibrary(handle);}
};
std::array<Factory,2> factories{};
struct Query {std::string name;std::array<int,2> statuses{};int selected=-1;};
std::vector<Query> queries;
void* __cdecl services(const char* name,int* status){
 Query q;q.name=name;void* result=nullptr;
 for(unsigned i=0;i<factories.size();++i){int actual=-77;auto* found=factories[i](name,&actual);q.statuses[i]=actual;if(found){result=found;q.selected=int(i);break;}}
 queries.push_back(std::move(q));if(status)*status=result?0:1;return result;
}
struct Event {unsigned kind;uintptr_t receiver;std::array<uint32_t,4> args{};};
std::vector<Event> events;
void observe(unsigned slot,CONTEXT& c){
 require(events.size()<256,"bounded observation count");Event e{slot,c.Ecx,{}};
 if(slot==0){for(unsigned i=0;i<4;++i)e.args[i]=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4+i*4);}
 if(slot==3)e.args[0]=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);
 events.push_back(e);c.EFlags|=0x10000; // Resume the exact original instruction.
}
struct Section {void* object=nullptr;std::array<uintptr_t,6> frames{};};
std::array<Section,3> sections;
std::array<const char*,3> names{{"ModelData","ModelMesh","AnimBlock"}};
void snapshot(std::ostream& out,unsigned cycle,unsigned phase,void* data,void* mdl,unsigned thread){
 emit(out,uint32_t(cycle));emit(out,uint32_t(phase));emit(out,rd<uint8_t>(mdl,0xa0)&7u);emit(out,rd<uint32_t>(data,0x7c));
 for(unsigned n=0;n<3;++n){
  auto& s=sections[n];auto* p=s.object;require(p!=nullptr,"live real section");
  require(rd<uint32_t>(p,4)==0&&rd<uint32_t>(p,0xb4)==uintptr_t(mdl)+8&&rd<uint32_t>(p,8)==uintptr_t(data)+4&&rd<uint32_t>(p,0xbc)==uintptr_t(data),"genuine callback and backing owners");
  require(std::string(reinterpret_cast<const char*>(p)+0xc0)==names[n],"actual section name");
  for(unsigned i=0;i<4;++i)emit(out,rd<uint32_t>(p,0xa4+i*4));
  emit(out,rd<uint32_t>(p,0xb8));
  std::vector<uintptr_t> free;auto head=uintptr_t(rd<uint32_t>(p,0xd0));
  while(head){require(free.size()<6&&std::find(free.begin(),free.end(),head)==free.end(),"acyclic six-frame free list");free.push_back(head);head=rd<uint32_t>(reinterpret_cast<void*>(head),0);}
  emit(out,uint32_t(free.size()));for(auto f:free)emit(out,rd<uint32_t>(reinterpret_cast<void*>(f),8));
  const auto active=uintptr_t(rd<uint32_t>(p,0xc+thread*4));
  for(unsigned i=0;i<32;++i)if(i!=thread)require(rd<uint32_t>(p,0xc+i*4)==0,"no other active thread frames");
  emit(out,uint32_t(active!=0));if(active){require(std::find(free.begin(),free.end(),active)==free.end(),"active frame outside free list");emit(out,rd<uint32_t>(reinterpret_cast<void*>(active),0));emit(out,rd<uint32_t>(reinterpret_cast<void*>(active),8));require(rd<uint32_t>(reinterpret_cast<void*>(active),4)==0,"empty deferred record chain");}
  std::vector<unsigned> ids;for(auto f:free)ids.push_back(rd<uint32_t>(reinterpret_cast<void*>(f),8));if(active)ids.push_back(rd<uint32_t>(reinterpret_cast<void*>(active),8));std::sort(ids.begin(),ids.end());require(ids==std::vector<unsigned>({0,1,2,3,4,5}),"all six original frame identities accounted");
  require((rd<uint32_t>(p,0xd4)&0xffffu)==free.size(),"actual tagged-list count");
  require(rd<uint32_t>(data,0x50)==0&&rd<uint32_t>(data,0x54)==0,"backing resource mutex fully released");
 }
}
const char* stage="entry";
LONG CALLBACK fault(EXCEPTION_POINTERS* p){if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||p->ExceptionRecord->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){MEMORY_BASIC_INFORMATION m{};VirtualQuery(reinterpret_cast<void*>(p->ContextRecord->Eip),&m,sizeof(m));std::array<wchar_t,32768> file{};GetModuleFileNameW(static_cast<HMODULE>(m.AllocationBase),file.data(),DWORD(file.size()));std::cerr<<"PRIVATE_REFERENCE_FAULT stage="<<stage<<" ip="<<std::hex<<p->ContextRecord->Eip<<" ecx="<<p->ContextRecord->Ecx<<" base="<<uintptr_t(m.AllocationBase)<<" preferred="<<0x10000000u+p->ContextRecord->Eip-uintptr_t(m.AllocationBase)<<" address="<<p->ExceptionRecord->ExceptionInformation[1]<<'\n';std::wcerr<<file.data()<<'\n';ExitProcess(94);}return EXCEPTION_CONTINUE_SEARCH;}
int main(int argc,char** argv){try{
 require(argc==3,"private provider directory and output path");const auto directory=std::filesystem::canonical(argv[1]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private canonical provider root");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,fault);require(SetDllDirectoryW(directory.c_str())!=0,"private DLL search directory");
 stage="normal DLL initialization";Module tier(directory/"tier0.dll"),standard(directory/"vstdlib.dll"),cache(directory/"datacache.dll");factories={cache.factory(),standard.factory()};queries.reserve(256);events.reserve(256);
 int status=-77;auto* data=factories[0]("VDataCache003",&status);require(data&&status==0&&uintptr_t(data)==cache.at(0x1003e6a0)&&uintptr_t(vt(data))==cache.at(0x1002a5bc),"actual registered data cache singleton");
 auto* mdl=factories[0]("MDLCache004",&status);require(mdl&&status==0&&uintptr_t(mdl)==cache.at(0x1003ec68)&&uintptr_t(vt(mdl))==cache.at(0x1002acbc),"actual registered model cache singleton");
 auto* console=factories[1]("VEngineCvar007",&status);require(console&&status==0,"actual console interface");stage="console Connect";require(reinterpret_cast<Connect>(vt(console)[0])(console,services),"actual console Connect");
 require((rd<uint8_t>(mdl,0xa0)&7u)==0&&rd<uint32_t>(data,0x7c)==0,"fresh constructor state");
 stage="data Connect";require(reinterpret_cast<Connect>(vt(data)[0])(data,services),"actual data cache Connect");stage="model Connect";require(reinterpret_cast<Connect>(vt(mdl)[0])(mdl,services),"actual model cache Connect");
 require(rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003ff64)),0)==uintptr_t(data),"real acquired data cache global");
 // These services really are absent from this bounded provider set. No made-up
 // receiver, ready flag, filesystem, material or physics implementation exists.
 require(rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003fee8)),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003e7b8)),0)==0,"actual unavailable material/physics providers");
 stage="data Init";require(reinterpret_cast<Int>(vt(data)[3])(data)==1,"actual data cache Init return");
 auto threadObject=GetProcAddress(tier.handle,"?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A");auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(tier.handle,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));require(threadObject&&get,"real thread-local provider exports");const auto thread=unsigned(uintptr_t(get(threadObject)));require(thread<32,"supported real provider thread slot");
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output wire opens");
 PrivateX86BoundaryObserverFixture observer{{uint32_t(cache.at(0x10004c80)),uint32_t(cache.at(0x10001f10)),uint32_t(cache.at(0x10002080)),uint32_t(cache.at(0x1000f7e0))},observe};
 for(unsigned cycle=0;cycle<2;++cycle){
  stage="model Init";events.clear();observer.configure(true);require(reinterpret_cast<Int>(vt(mdl)[3])(mdl)==1,"actual model cache Init return");observer.configure(false);
  require(events.size()==3,"three genuine section creation calls");
  for(unsigned n=0;n<3;++n){const auto& e=events[n];require(e.kind==0&&e.receiver==uintptr_t(data)&&e.args[0]==uintptr_t(mdl)+8&&e.args[3]==0,"actual section factory call arguments");require(std::string(reinterpret_cast<const char*>(uintptr_t(e.args[1])))==names[n],"actual section factory order");
   auto* p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(mdl,0xc+n*4)));sections[n].object=p;require(p&&uintptr_t(vt(p))==cache.at(0x1002a434),"actual normal section owner");
   auto h=uintptr_t(rd<uint32_t>(p,0xd0));for(unsigned i=0;i<6;++i){require(h!=0,"six allocated frame records");const auto id=rd<uint32_t>(reinterpret_cast<void*>(h),8);require(id<6,"frame id");sections[n].frames[id]=h;h=rd<uint32_t>(reinterpret_cast<void*>(h),0);}require(h==0,"exact six-frame list");
  }
  stage="frame cycle";snapshot(out,cycle,0,data,mdl,thread);const auto identities=sections;
  events.clear();observer.configure(true);reinterpret_cast<Void>(vt(mdl)[0xc4/4])(mdl);reinterpret_cast<Void>(vt(mdl)[0x74/4])(mdl);observer.configure(false);snapshot(out,cycle,1,data,mdl,thread);
  observer.configure(true);reinterpret_cast<Void>(vt(mdl)[0x74/4])(mdl);observer.configure(false);snapshot(out,cycle,2,data,mdl,thread);
  observer.configure(true);reinterpret_cast<Void>(vt(mdl)[0x78/4])(mdl);observer.configure(false);snapshot(out,cycle,3,data,mdl,thread);
  observer.configure(true);reinterpret_cast<Void>(vt(mdl)[0x78/4])(mdl);reinterpret_cast<Void>(vt(mdl)[0xc8/4])(mdl);observer.configure(false);snapshot(out,cycle,4,data,mdl,thread);
  require(events.size()==12,"twelve actual nested section method calls");for(unsigned i=0;i<12;++i)require(events[i].kind==(i<6?1u:2u)&&events[i].receiver==uintptr_t(sections[i%3].object),"all genuine section call receiver order");
  for(unsigned n=0;n<3;++n){require(sections[n].object==identities[n].object&&sections[n].frames==identities[n].frames,"section/frame identity preserved");}
  stage="model Shutdown";events.clear();observer.configure(true);reinterpret_cast<Void>(vt(mdl)[4])(mdl);observer.configure(false);
  require(events.size()==21,"three sections and eighteen frames genuinely freed");std::vector<uintptr_t> expected,freed;
  for(const auto& s:sections){for(auto p:s.frames)expected.push_back(p);expected.push_back(uintptr_t(s.object));}
  for(const auto& e:events){require(e.kind==3,"only actual free calls during empty model shutdown");freed.push_back(e.args[0]);}
  std::sort(expected.begin(),expected.end());std::sort(freed.begin(),freed.end());require(expected==freed&&std::adjacent_find(freed.begin(),freed.end())==freed.end(),"all twenty-one exact owners freed once");
  require((rd<uint8_t>(mdl,0xa0)&7u)==2&&rd<uint32_t>(data,0x7c)==0,"normal empty shutdown state");
  for(unsigned n=0;n<3;++n){require(rd<uint32_t>(mdl,0xc+n*4)==0,"actual model section pointers retired");require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(vt(data)[0x38/4])(data,names[n])==nullptr,"actual section lookup after retirement");sections[n]={};}
  emit(out,uint32_t(cycle));emit(out,uint32_t(5));emit(out,uint32_t(2));emit(out,uint32_t(0));emit(out,uint32_t(21));
 }
 stage="data Shutdown";reinterpret_cast<Void>(vt(data)[4])(data);stage="model Disconnect";reinterpret_cast<Void>(vt(mdl)[1])(mdl);stage="data Disconnect";reinterpret_cast<Void>(vt(data)[1])(data);
 require(rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003ff64)),0)==0,"real data cache disconnect clears acquired global");
 // This installed method clears its connected bit only with a material
 // receiver. Observe the retained bit honestly; do not fake reconnect success.
 require((rd<uint8_t>(mdl,0xa0)&7u)==2,"actual absent-material disconnect retains connected bit");
 for(const auto& q:queries){if(q.name=="VMaterialSystem080"||q.name=="VPhysicsSurfaceProps001")require(q.selected==-1&&q.statuses==std::array<int,2>{{1,1}},"actual absent-provider query results");}
 require(std::any_of(queries.begin(),queries.end(),[](const Query& q){return q.name=="VPhysicsSurfaceProps001"&&q.selected==-1;}),"actual physics lookup observed");
 require(std::any_of(queries.begin(),queries.end(),[](const Query& q){return q.name=="VMaterialSystem080"&&q.selected==-1;}),"actual material lookup observed");
 require(std::any_of(queries.begin(),queries.end(),[](const Query& q){return q.name=="VDataCache003"&&q.selected==0;}),"actual cache factory acquisition observed");
 out.close();require(bool(out),"wire close succeeds");std::ofstream log(std::string(argv[2])+".queries.local.txt");for(const auto& q:queries)log<<q.name<<' '<<q.selected<<' '<<q.statuses[0]<<' '<<q.statuses[1]<<'\n';log.close();require(bool(log),"query provenance log close");
 stage="normal module unload";cache.verify();standard.verify();tier.verify();cache.unload();reinterpret_cast<Void>(vt(console)[1])(console);standard.unload();tier.unload();require(SetDllDirectoryW(nullptr)!=0,"restore DLL search");
 std::cout<<"{\"cycles\":2,\"sections_per_cycle\":3,\"frames_per_section\":6,\"nested_calls_per_cycle\":12,\"exact_frees_per_cycle\":21,\"original_code_intact\":true,\"model_records\":0}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"REFERENCE_FAILED: "<<e.what()<<'\n';std::cerr.flush();TerminateProcess(GetCurrentProcess(),1);return 1;}}
