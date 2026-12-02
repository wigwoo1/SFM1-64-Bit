// TEST ONLY: whole original nonterminating CRT exit route,not full DLL attach.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_process_environment_lifetime_reference_fixture.h"
#include <filesystem>
#ifdef _WIN64
#include "source_process_environment_snapshot_candidate.h"
#endif
uint32_t word(std::istream& in){uint32_t value=0;require(bool(in.read(reinterpret_cast<char*>(&value),4)),"input word");return value;}
std::string inputText(std::istream& in){const auto n=word(in);require(n<32767,"input string extent");std::string value(n,'\0');require(bool(in.read(value.data(),n)),"input text");return value;}
#ifndef _WIN64
unsigned exitEntries=0,preTerminators=0,stdioRetirements=0,forbiddenProcessExit=0;
void observeExit(unsigned slot,CONTEXT& c){if(slot==0){auto* stack=reinterpret_cast<void*>(c.Esp);require(!rd<uint32_t>(stack,4)&&!rd<uint32_t>(stack,8)&&rd<uint32_t>(stack,12)==1,"real nonterminating CRT exit arguments");++exitEntries;}else if(slot==1)++preTerminators;else if(slot==2)++stdioRetirements;else{++forbiddenProcessExit;require(false,"nonterminating cleanup must never call ExitProcess");}c.EFlags|=0x10000;}
#else
std::vector<std::string> nativeEntries(){auto* block=GetEnvironmentStringsA();require(block!=nullptr,"real native OS environment");std::vector<std::string> result;for(auto* p=block;*p;p+=std::strlen(p)+1)result.emplace_back(p);require(FreeEnvironmentStringsA(block)!=FALSE,"native real OS block released");return result;}
#endif
int main(int argc,char** argv){try{
 require(argc==6,"engine-or-dash/imports-or-dash/input/wire/report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream input(argv[3],std::ios::binary);require(bool(input),"input");std::vector<std::string> entries,keys;auto n=word(input);require(n>0&&n<64,"environment entry count");for(unsigned i=0;i<n;++i)entries.push_back(inputText(input));n=word(input);require(n>0&&n<64,"query count");for(unsigned i=0;i<n;++i)keys.push_back(inputText(input));require(input.peek()==std::char_traits<char>::eof(),"input complete");
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"wire");std::vector<const char*> borrowed;size_t retained=0;bool originalExit=false,imageUnmapped=false;
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);const auto path=std::filesystem::canonical(argv[1]);require(path.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private engine only");NativePrivateWorldImageFixture image(argv[1]);image.seal();auto* kernel=GetModuleHandleW(L"kernel32.dll");std::ifstream imports(argv[2]);uint32_t at;std::string symbol;unsigned bound=0;while(imports>>std::hex>>at>>symbol){auto* f=GetProcAddress(kernel,symbol.c_str());require(f!=nullptr,"real authenticated kernel service");wr<uint32_t>(image.base,at-0x10000000,uint32_t(uintptr_t(f)));++bound;}require(bound>50,"complete authenticated kernel imports");EngineCRTReferenceFixture runtime(image);EngineProcessEnvironmentLifetimeReferenceFixture environment(image,entries);
 require(reinterpret_cast<int(__cdecl*)()>(0x102f11a2)()==0,"genuine lowIO initialization");auto* low=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1120)));require(live(low)&&block(low).size==2048,"exact lowIO owner");require(reinterpret_cast<int(__cdecl*)()>(0x102e2e45)()==0,"genuine stdio initialization");auto* streams=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1244)));require(live(streams)&&block(streams).size==2048,"exact stdio table owner");require(!rd<uint32_t>(image.base,0x6c1234)&&!rd<uint32_t>(image.base,0x6c1238)&&!rd<uint32_t>(image.base,0x6c0464)&&!rd<uint32_t>(image.base,0x6c0468),"genuine untouched empty registered-exit profile;no fake attach count");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native no original runtime input");auto actual=nativeEntries(),expected=entries;std::sort(actual.begin(),actual.end());std::sort(expected.begin(),expected.end());require(actual==expected,"native OS block matches every independent child input");SourceProcessEnvironmentSnapshotCandidate environment(nativeEntries());require(uintptr_t(&environment)>UINT32_MAX,"native fullwidth environment owner");
#endif
 for(unsigned phase=0;phase<3;++phase){
  if(phase==1){require(SetEnvironmentVariableA("VMOD","changed-after-capture")!=FALSE,"real child OS mutation");
#ifndef _WIN64
   {PrivateX86BoundaryObserverFixture observer{{0x102e42b5,0x10302b89,0x102e2ef6,uint32_t(uintptr_t(GetProcAddress(kernel,"ExitProcess")))},observeExit};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x102e4421)();observer.configure(false);}
   require(exitEntries==1&&preTerminators==1&&stdioRetirements==1&&!forbiddenProcessExit&&!live(streams)&&rd<uint32_t>(image.base,0x6c0464)==1&&rd<uint8_t>(image.base,0x6c0460)==1&&!rd<uint32_t>(image.base,0x6c0468),"actual whole exit callback/terminator flow returns without ending process");originalExit=true;environment.checkStorage();require(live(low),"lowIO correctly survives exit callbacks until following detach step");reinterpret_cast<void(__cdecl*)()>(0x102f13e7)();require(!live(low),"genuine following lowIO cleanup");for(unsigned i=0;i<64;++i)require(!rd<uint32_t>(image.base,0x6c1120+i*4),"every lowIO publication genuinely cleared");
#endif
  }
  if(phase==2){
#ifndef _WIN64
   reinterpret_cast<void(__cdecl*)()>(0x102ec6b2)();runtime.running=false;require(rd<uint32_t>(image.base,0x416228)==UINT32_MAX&&rd<uint32_t>(image.base,0x41622c)==UINT32_MAX,"actual thread/TLS cleanup retired indices");environment.checkAfterThread();retained=liveCount();bool rejected=false;try{environment.query("SystemRoot");}catch(const std::runtime_error&){rejected=true;}require(rejected,"fixture rejects getter after actual thread retirement without recreating CRT state");environment.checkAfterThread();
#endif
  }
  emit(out,phase);emit(out,uint32_t(keys.size()));
  for(size_t i=0;i<keys.size();++i){
#ifndef _WIN64
   // After thread shutdown,only the previously authenticated borrowed values
   // are read. Never call getenv and silently recreate the retired CRT thread.
   const auto* value=phase==2?borrowed[i]:environment.query(keys[i]);if(!phase)borrowed.push_back(value);else if(phase==1)require(value==borrowed[i],"exit callbacks preserve exact borrowed suffix identity");
#else
   const auto found=environment.find(keys[i]);const auto* value=found?found->data():nullptr;if(!phase)borrowed.push_back(value);else require(value==borrowed[i],"native snapshot retains exact borrowed identity");if(value)require(uintptr_t(value)>UINT32_MAX,"native fullwidth borrowed view");
#endif
   emit(out,uint32_t(value!=nullptr));if(value)text(out,value);
  }
#ifndef _WIN64
  if(phase<2)environment.checkStorage();else environment.checkAfterThread();
#endif
 }
#ifndef _WIN64
 environment.retireImageAndFixtureStorage();imageUnmapped=true;
#endif
 out.close();require(bool(out),"wire closes");std::ofstream report(argv[5]);report<<"{\"passed\":true,\"queries\":"<<keys.size()<<",\"phases\":3,\"entries\":"<<entries.size()<<",\"original_exit_route\":"<<(originalExit?"true":"false")<<",\"original_retained_owners\":"<<retained<<",\"private_image_unmapped_before_fixture_disposal\":"<<(imageUnmapped?"true":"false")<<",\"normal_original_environment_shutdown_verified\":false}\n";report.close();require(bool(report),"report closes");std::cout<<"{\"passed\":true,\"queries\":"<<keys.size()<<",\"phases\":3}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"ENVIRONMENT_EXIT_LIFETIME_FAILED: "<<e.what()<<'\n';return 1;}}
