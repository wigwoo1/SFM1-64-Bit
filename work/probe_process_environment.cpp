// TEST ONLY genuine environment acquisition/init/query,owned64 snapshot.
// Original process-lifetime owners deliberately remain through thread teardown;
// the host fixture retires them ONLY AFTER discarding its private engine image.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#ifdef _WIN64
#include "source_process_environment_snapshot_candidate.h"
#endif
template<class T>T envScalar(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string envText(std::istream& in){auto n=envScalar<uint32_t>(in);require(n<32767,"query extent");std::string s(n,'\0');require(bool(in.read(s.data(),n)),"query text");return s;}
#ifndef _WIN64
unsigned osAcquire=0,osFree=0,conversions=0;uintptr_t osBlock=0;
void observeEnvironment(unsigned slot,CONTEXT& c){auto* stack=reinterpret_cast<void*>(c.Esp);
 if(slot==0)++osAcquire;
 else if(slot==1){require(osBlock&&rd<uint32_t>(stack,4)==osBlock,"actual acquired wide OS block freed");++osFree;}
 else if(slot==2){require(rd<uint32_t>(stack,4)==0&&rd<uint32_t>(stack,8)==0,"actual ACP conversion arguments");auto source=rd<uint32_t>(stack,12);if(!osBlock)osBlock=source;require(source==osBlock,"same actual wide source");if(!conversions)require(rd<uint32_t>(stack,20)==0&&rd<uint32_t>(stack,24)==0,"real conversion length pass");else{auto* destination=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(stack,20)));require(live(destination)&&block(destination).size==rd<uint32_t>(stack,24),"exact acquired conversion owner");}++conversions;}c.EFlags|=0x10000;
}
#else
std::vector<std::string> nativeEnvironmentEntries(){auto* block=GetEnvironmentStringsA();require(block!=nullptr,"actual native OS environment");struct Retire{char* p;~Retire(){if(p)FreeEnvironmentStringsA(p);}}retire{block};std::vector<std::string> result;for(auto* p=block;*p;p+=std::strlen(p)+1)result.emplace_back(p);require(FreeEnvironmentStringsA(block)!=FALSE,"native OS block released after copying");retire.p=nullptr;return result;}
#endif
int main(int argc,char** argv){try{
 require(argc==6,"engine/imports/queries/wire/report or dash/dash/queries/wire/report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream input(argv[3],std::ios::binary);require(bool(input),"queries input");auto count=envScalar<uint32_t>(input);require(count>0&&count<256,"query count");std::vector<std::string> keys;for(unsigned i=0;i<count;++i)keys.push_back(envText(input));require(input.peek()==std::char_traits<char>::eof(),"query tail");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");size_t entryCount=0,retainedCount=0;std::vector<void*> retained;
#ifndef _WIN64
 {AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();auto kernel=GetModuleHandleW(L"kernel32.dll");std::ifstream imports(argv[2]);uint32_t at;std::string symbol;unsigned bound=0;while(imports>>std::hex>>at>>symbol){auto f=GetProcAddress(kernel,symbol.c_str());require(f,"real kernel import");wr<uint32_t>(image.base,at-0x10000000,uint32_t(uintptr_t(f)));++bound;}require(bound>50,"authenticated OS import set");EngineCRTReferenceFixture runtime(image);
 auto query=reinterpret_cast<char*(__cdecl*)(const char*)>(0x102e269f);require(rd<uint32_t>(image.base,0x6c1230)==0&&rd<uint32_t>(image.base,0x6c0448)==0,"original environment not ready");for(const auto& key:keys)require(query(key.c_str())==nullptr,"not-ready table cannot prove actual OS absence");
 void* source;
 {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(GetProcAddress(kernel,"GetEnvironmentStringsW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"FreeEnvironmentStringsW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"WideCharToMultiByte"))),0},observeEnvironment};observer.configure(true);source=reinterpret_cast<void*(__cdecl*)()>(0x102f7994)();observer.configure(false);}
 require(osAcquire==1&&osFree==1&&conversions==2&&source&&live(source),"whole actual OS acquisition and conversion");
 // Exact publication performed by original caller102E4497:only the genuine
 // acquired block pointer,never a fabricated table/selected variable value.
 require(rd<uint32_t>(image.base,0x6c0470)==0,"original acquisition publication initially empty");wr<uint32_t>(image.base,0x6c0470,uint32_t(uintptr_t(source)));
 require(reinterpret_cast<int(__cdecl*)()>(0x102f7663)()==0,"whole environment initializer");require(!live(source)&&rd<uint32_t>(image.base,0x6c0470)==0&&rd<uint32_t>(image.base,0x6c1230)==1,"initializer consumes packed source and publishes readiness");
 auto* tableOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c0448)));require(live(tableOwner),"actual environment pointer owner");std::vector<void*> strings;std::vector<std::string> originals;
 for(size_t i=0;;++i){require((i+1)*4<=block(tableOwner).size,"bounded terminated environment table");auto* p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(tableOwner,i*4)));if(!p)break;require(live(p)&&std::find(strings.begin(),strings.end(),p)==strings.end(),"exclusive live environment string");auto length=std::strlen(static_cast<const char*>(p));require(block(p).size==length+1&&length>0&&static_cast<const char*>(p)[0]!='=',"exact environment string owner");strings.push_back(p);originals.emplace_back(static_cast<const char*>(p));}
 entryCount=strings.size();require(block(tableOwner).size==(entryCount+1)*4,"complete pointer-table extent");
 for(unsigned pass=0;pass<2;++pass){if(pass)require(SetEnvironmentVariableA("VMOD","changed-after-capture")!=FALSE,"child OS environment mutation");emit(out,pass);emit(out,count);
  for(const auto& key:keys){auto* value=query(key.c_str());emit(out,uint32_t(value!=nullptr));if(value){auto found=std::find_if(strings.begin(),strings.end(),[&](void* p){auto* begin=static_cast<const char*>(p);return uintptr_t(value)>=uintptr_t(begin)&&uintptr_t(value)<uintptr_t(begin)+block(p).size;});require(found!=strings.end(),"query borrows inside a current environment string");require(value==static_cast<const char*>(*found)+key.size()+1,"query suffix identity");text(out,value);}}
  for(size_t i=0;i<strings.size();++i)require(std::string(static_cast<const char*>(strings[i]))==originals[i],"immutable initialized snapshot across OS mutation");}
 auto* multibyte=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x416658)));require(live(multibyte)&&block(multibyte).size==544,"genuine persistent multibyte global owner");
 reinterpret_cast<void(__cdecl*)()>(0x102ec6b2)();runtime.running=false;require(rd<uint32_t>(multibyte,0)==1,"one persistent code-page reference after thread retirement");require(liveCount()==strings.size()+2,"only process-lifetime environment and code-page owners remain");
 retained=strings;retained.push_back(tableOwner);retained.push_back(multibyte);retainedCount=retained.size();for(const auto& b:blocks)if(b.live)require(std::find(retained.begin(),retained.end(),b.bytes.get()+32)!=retained.end(),"all retained process owners identified");guards();image.verify();
 } // No engine/CRT borrow survives:private image is retired BEFORE host storage.
 for(auto* p:retained)release(p);require(liveCount()==0,"host fixture releases all retained storage after image retirement");guards();
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native independent of original runtime inputs");SourceProcessEnvironmentSnapshotCandidate snapshot(nativeEnvironmentEntries());auto environmentSnapshot=std::move(snapshot);entryCount=environmentSnapshot.size();require(uintptr_t(&environmentSnapshot)>UINT32_MAX,"native snapshot fullwidth owner");
 for(unsigned pass=0;pass<2;++pass){if(pass)require(SetEnvironmentVariableA("VMOD","changed-after-capture")!=FALSE,"native child OS environment mutation");emit(out,pass);emit(out,count);for(const auto& key:keys){auto value=environmentSnapshot.find(key);emit(out,uint32_t(value.has_value()));if(value){require(uintptr_t(value->data())>UINT32_MAX,"native owned borrowed value fullwidth");text(out,std::string(*value));}}}
#endif
 out.close();require(bool(out),"wire closes");std::ofstream report(argv[5]);report<<"{\"passed\":true,\"queries\":"<<count<<",\"entries\":"<<entryCount<<",\"process_owners_at_thread_retirement\":"<<retainedCount<<",\"original_environment_shutdown_verified\":false}\n";report.close();require(bool(report),"report closes");std::cout<<"{\"passed\":true,\"queries\":"<<count<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"PROCESS_ENVIRONMENT_FAILED: "<<e.what()<<'\n';return 1;}}
