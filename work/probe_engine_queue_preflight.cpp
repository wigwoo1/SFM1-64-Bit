// Exploratory queue admission only; never invokes command execution.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
int main(int argc,char** argv){try{
 require(argc==2,"read-only engine image");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();EngineCRTReferenceFixture runtime(image);
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},captureCleanup};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c900)();observer.configure(false);}
 reinterpret_cast<void(__cdecl*)()>(0x1030c930)();
 auto* object=reinterpret_cast<void*>(0x10402a1c);auto* vt=*reinterpret_cast<uintptr_t**>(object);
 require(vt[0x94/4]==0x1012a980,"actual VEngineServer enqueue target");
 const std::string input="exec authored_queue_probe.cfg\n";
 reinterpret_cast<void(__thiscall*)(void*,const char*)>(vt[0x94/4])(object,input.c_str());
 require(input=="exec authored_queue_probe.cfg\n","caller command unchanged");
 auto* buffer=reinterpret_cast<void*>(0x106297b0u+4u*0x2554u);
 require(std::string(static_cast<const char*>(buffer))=="exec authored_queue_probe.cfg","queue owns exact command copy without terminator");
 require(rd<uint32_t>(buffer,0x2004)==input.size(),"stored text extent includes NUL");
 require(rd<uint32_t>(buffer,0x2020)==1,"one actual linked command");
 require(rd<uint32_t>(reinterpret_cast<void*>(0x10635254),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x10635258),0)==0,"queue lock released");
 require(liveCount()==6,"only CRT plus five backing owners remain after insertion");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(capturedCleanup))();require(liveCount()==1,"all five queue owners retired");
 runtime.stop();image.verify();guards();
 std::cout<<"{\"passed\":true,\"queued\":\"exec authored_queue_probe.cfg\",\"executed\":false}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
