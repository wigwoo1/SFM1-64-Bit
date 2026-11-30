#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
std::vector<uint32_t> callbacks;
void registrationsForExecutor(unsigned slot,CONTEXT& c){require(slot==0&&callbacks.size()<2,"bounded real cleanup registration");callbacks.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));PrivateX86BoundaryObserverFixture::returnCdecl(c);}
int main(int argc,char** argv){try{
 require(argc==3,"original engine/private providers");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);
 for(const auto& a:std::vector<std::pair<uint32_t,const char*>>{{0x1031a610,"ThreadInMainThread"},{0x1031a488,"Plat_IsInDebugSession"},{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4e4,"Warning"},{0x1031a670,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"},{0x1031a674,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"},{0x1031a678,"??0CThreadLocalBase@GenericThreadLocals@@QAE@XZ"},{0x1031a67c,"??1CThreadLocalBase@GenericThreadLocals@@QAE@XZ"}}){auto f=GetProcAddress(providers.tier,a.second);require(f!=nullptr,"actual tier service");wr<uint32_t>(image.base,a.first-0x10000000,uint32_t(uintptr_t(f)));}
 require(reinterpret_cast<bool(__cdecl*)()>(GetProcAddress(providers.tier,"ThreadInMainThread"))(),"actual provider recognizes main thread");
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},registrationsForExecutor};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c900)();reinterpret_cast<void(__cdecl*)()>(0x10307560)();observer.configure(false);}
 require(callbacks==std::vector<uint32_t>{0x10316ff0,0x10314d90},"actual buffer and TLS callbacks");reinterpret_cast<void(__cdecl*)()>(0x1030c930)();
 auto* split=reinterpret_cast<void*>(0x103ffaa0);require(reinterpret_cast<int(__thiscall*)(void*)>(0x10083550)(split)==0,"actual lazy TLS slot zero");
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(providers.tier,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto set=reinterpret_cast<void(__thiscall*)(void*,void*)>(GetProcAddress(providers.tier,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"));
 auto* tls=get(reinterpret_cast<void*>(0x103ffab8));require(tls&&live(tls)&&block(tls).size==4,"genuine guarded TLS payload");std::array<uint8_t,4> tlsBefore;std::memcpy(tlsBefore.data(),tls,4);
 auto expected=std::vector<uint8_t>(image.base,image.base+image.size);
 reinterpret_cast<void(__cdecl*)()>(0x10144d50)();
 for(unsigned i=0;i<5;++i){wr<uint32_t>(expected.data(),0x6297b0+i*0x2554+0x2034,1);wr<uint32_t>(expected.data(),0x6297b0+i*0x2554+0x2038,0);}
 require(std::memcmp(image.base,expected.data(),image.size)==0,"whole empty executor image/tick prediction");require(std::memcmp(tls,tlsBefore.data(),4)==0,"split slot and flags restored exactly");require(liveCount()==7,"no hidden empty executor allocations");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[0]))();set(reinterpret_cast<void*>(0x103ffab8),nullptr);release(tls);reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[1]))();runtime.stop();require(liveCount()==0,"all owners retired");providers.verify();image.verify();guards();
 std::cout<<"{\"passed\":true,\"empty_executor_calls\":1,\"commands_dispatched\":0}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
