#include "classname_pool_factory_test_fixture.h"
#include <cerrno>
#include <thread>

template<class T>T get(const void* p,size_t o){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+o,sizeof(v));return v;}
template<class T>void put(void* p,size_t o,T v){std::memcpy(static_cast<uint8_t*>(p)+o,&v,sizeof(v));}
template<class T>void emit(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
std::ofstream records;DWORD mainThread=0;int* mainError=nullptr;unsigned captures=0;
#ifndef _WIN64
int* errorSlot(){using F=int*(__cdecl*)();return reinterpret_cast<F>(0x102e8735)();}
void record(unsigned who,int* error){auto* data=reinterpret_cast<uint8_t*>(error)-8;require(live(data)&&block(data).size==0x214,"genuine guarded thread allocation");require(get<uint32_t>(data,0)==GetCurrentThreadId(),"real thread identity");require(get<uint32_t>(data,4)==UINT32_MAX,"initial thread handle");require(get<uint32_t>(data,0x5c)==0x103e3f98&&get<uint32_t>(data,0x68)==0x10416230&&get<uint32_t>(data,0x6c)==0x104168c0,"genuine default runtime references");std::array<uint8_t,0x214> wire{};std::memcpy(wire.data(),data,wire.size());put<uint32_t>(wire.data(),0,who);put<uint32_t>(wire.data(),0x5c,0xe101);put<uint32_t>(wire.data(),0x68,0xe102);put<uint32_t>(wire.data(),0x6c,0xe103);emit(records,uint32_t(who));records.write(reinterpret_cast<const char*>(wire.data()),wire.size());guards();}
#else
int* errorSlot(){return _errno();}
void record(unsigned,int* p){require(uintptr_t(p)>UINT32_MAX,"native64 thread-local error storage");}
#endif
void capture(std::ostream& out,unsigned who,unsigned stage,int expected){SetLastError(0x6a530000u+who);auto* p=errorSlot();require(GetLastError()==0x6a530000u+who,"errno lookup preserves OS last error");require(*p==expected,"independent per-thread errno value");require((who==0)==(GetCurrentThreadId()==mainThread),"worker thread identity");require((who==0)==(p==mainError),"thread-local errno isolation");require(*mainError==17||stage==0,"main errno unchanged by worker");record(who,p);emit(out,uint32_t(who));emit(out,uint32_t(stage));emit(out,uint32_t(*p));emit(out,uint32_t(*mainError));++captures;}
int main(int argc,char** argv){try{require(argc==3,"engine or -, output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);mainThread=GetCurrentThreadId();
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1031a4e8)=uint32_t(uintptr_t(&allocatorOwner));
 const std::pair<uint32_t,const char*> apis[]={{0x1031a230,"GetLastError"},{0x1031a074,"SetLastError"},{0x1031a078,"TlsFree"},{0x1031a07c,"TlsSetValue"},{0x1031a080,"TlsGetValue"},{0x1031a084,"TlsAlloc"},{0x1031a0ec,"GetModuleHandleW"},{0x1031a228,"GetProcAddress"},{0x1031a210,"GetCurrentThreadId"},{0x1031a05c,"InitializeCriticalSectionAndSpinCount"},{0x1031a050,"DeleteCriticalSection"},{0x1031a0f4,"LeaveCriticalSection"},{0x1031a0f8,"EnterCriticalSection"},{0x1031a0dc,"InterlockedIncrement"},{0x1031a0e0,"InterlockedDecrement"}};
 auto kernel=GetModuleHandleA("kernel32.dll");require(kernel!=nullptr,"existing OS module");for(const auto& a:apis){auto p=GetProcAddress(kernel,a.second);require(p!=nullptr,"authenticated OS service export");*reinterpret_cast<uint32_t*>(a.first)=uint32_t(uintptr_t(p));}
 require(*reinterpret_cast<uint32_t*>(0x103fc000)==0x10001000&&*reinterpret_cast<uint32_t*>(0x103fc004)==0x10001000,"actual identity callbacks");const std::vector<uint8_t> before(image.base,image.base+image.size);records.open(std::string(argv[2])+".records",std::ios::binary);require(bool(records),"record stream");using Init=int(__cdecl*)();require(reinterpret_cast<Init>(0x102ec9d3)()==1,"whole CRT thread initializer");require(liveCount()==1,"initial thread record allocated by CRT");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output stream");mainError=errorSlot();capture(out,0,0,0);*mainError=17;capture(out,0,1,17);
 for(unsigned who=1;who<=2;++who){std::exception_ptr failure;std::thread worker([&]{try{capture(out,who,2,0);*errorSlot()=int(30+who);capture(out,who,3,int(30+who));}catch(...){failure=std::current_exception();}});worker.join();if(failure)std::rethrow_exception(failure);
#ifndef _WIN64
  require(liveCount()==1&&blocks.size()==size_t(who+1),"worker FLS callback retired its real record");guards();
#endif
 }
 capture(out,0,4,17);
#ifndef _WIN64
 using Shutdown=void(__cdecl*)();reinterpret_cast<Shutdown>(0x102ec6b2)();require(liveCount()==0&&blocks.size()==3,"whole CRT shutdown balanced records");guards();require(*reinterpret_cast<uint32_t*>(0x10416228)==UINT32_MAX&&*reinterpret_cast<uint32_t*>(0x1041622c)==UINT32_MAX,"CRT indices retired");
 auto expected=before;const char* functions[]={"FlsAlloc","FlsGetValue","FlsSetValue","FlsFree"};for(unsigned i=0;i<4;++i){auto p=GetProcAddress(kernel,functions[i]);require(p&&get<uint32_t>(image.base,0x6c0de4+i*4)==uintptr_t(p),"real FLS callback routing");put<uint32_t>(expected.data(),0x6c0de4+i*4,uint32_t(uintptr_t(p)));}put<uint32_t>(expected.data(),0x6c0df4,0x102ecb4e);
 unsigned reserved=0;for(unsigned i=0;i<36;++i){const auto at=0x416af0+i*8;require(get<uint32_t>(image.base,at+4)==get<uint32_t>(before.data(),at+4),"original lock class");if(get<uint32_t>(before.data(),at+4)==1){const auto address=0x106c0e18+reserved*24;require(get<uint32_t>(image.base,at)==address,"genuine static critical section slot");put<uint32_t>(expected.data(),at,address);std::memcpy(expected.data()+address-0x10000000,image.base+address-0x10000000,24);++reserved;}}require(reserved==14,"exact OS-owned critical section count");require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated image or locale refs changed");image.verify();records.close();require(bool(records),"record close");
#endif
 require(captures==7,"runtime capture count");out.close();require(bool(out),"output close");std::cout<<"{\"captures\":7,\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
