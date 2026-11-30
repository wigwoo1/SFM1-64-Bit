// Private x86 reference test only. No engine bytes or original file writes.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
std::vector<uint32_t> recorderCleanups;
std::array<unsigned,4> recorderCalls{};
void captureRecorderCleanup(unsigned slot,CONTEXT& c){
 require(slot==0&&recorderCleanups.size()<2,"bounded authentic cleanup capture");
 recorderCleanups.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));
 PrivateX86BoundaryObserverFixture::returnCdecl(c);
}
void observeRecorder(unsigned slot,CONTEXT& c){
 require(slot<4,"recorder observation slot");++recorderCalls[slot];c.EFlags|=0x10000;
}
int main(int argc,char** argv){try{
 require(argc==3,"read-only engine and private providers");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);
 auto clock=GetProcAddress(providers.tier,"Plat_FloatTime");require(clock!=nullptr,"real provider clock");
 wr<uint32_t>(image.base,0x31a530,uint32_t(uintptr_t(clock)));
 require(rd<uint32_t>(image.base,0x4b62ac)==0&&rd<uint32_t>(image.base,0x4b56dc)==0,"uninitialized original BSS roots");
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},captureRecorderCleanup};capture.configure(true);
  reinterpret_cast<void(__cdecl*)()>(0x10306750)();
  reinterpret_cast<void(__cdecl*)()>(0x103065f0)();capture.configure(false);}
 require(recorderCleanups==std::vector<uint32_t>{0x10314840,0x10314960},"actual overlay and recorder cleanup identities");
 reinterpret_cast<void(__cdecl*)()>(0x10306610)();
 auto* recorder=reinterpret_cast<void*>(0x103fe6b8);auto* control=reinterpret_cast<void*>(0x104b6290);
 require(rd<uint32_t>(image.base,0x4b56dc)==uintptr_t(recorder),"actual recorder binding initializer");
 require(rd<uint32_t>(control,0x1c)==uintptr_t(control)&&rd<float>(control,0x2c)==0.0f&&rd<int>(control,0x30)==0,"actual overlay parent and default caches");
 require(rd<uint32_t>(image.base,0x6a7630)==uintptr_t(control),"actual pending control registration");
 require(rd<uint32_t>(recorder,0)==0x10326ba4&&rd<uint32_t>(recorder,4+0x534)==0&&rd<uint8_t>(recorder,0x646)==0,"real inactive recorder and closed file");
 require(rd<uint32_t>(recorder,0x650)==0&&rd<uint32_t>(recorder,0x658)==UINT32_MAX,"real empty nested container");
 const auto owners=liveCount();require(owners==2,"CRT owner and authentic default string owner only");
 std::array<uint8_t,0x668> recorderBefore{};std::memcpy(recorderBefore.data(),recorder,recorderBefore.size());
 std::array<uint8_t,88> controlBefore{};std::memcpy(controlBefore.data(),control,controlBefore.size());
 {PrivateX86BoundaryObserverFixture observer{{0x10063540,0x10063880,0x10062360,0x100acd50},observeRecorder};observer.configure(true);
  const char* texts[]={"owned_observe alpha","",nullptr,"exec owned.cfg"};
  for(const char* text:texts){
   reinterpret_cast<void(__thiscall*)(void*,const char*)>(0x10063540)(recorder,text);
   require(std::memcmp(recorder,recorderBefore.data(),recorderBefore.size())==0,"all recorder bytes unchanged by inactive command hook");
   require(std::memcmp(control,controlBefore.data(),controlBefore.size())==0,"all control bytes unchanged");
   require(rd<uint8_t>(image.base,0x4b56d4)==0&&rd<uint32_t>(image.base,0x4b56d8)==0,"overlay reentrancy guard restored and disabled state preserved");
   require(liveCount()==owners,"no command recording allocation");guards();image.verify();providers.verify();
  }observer.configure(false);}
 require(recorderCalls[0]==4&&recorderCalls[1]==4&&recorderCalls[3]==0,"actual four hook/predicate calls and no demo writer call");
 require(recorderCalls[2]<=4,"at most one overlay refresh per command");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[1]))();
 require(rd<uint32_t>(recorder,0)==0x103265ac&&rd<uint32_t>(recorder,4+0x534)==0,"real inactive recorder retirement");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[0]))();
 require(rd<uint32_t>(control,0x24)==0&&liveCount()==1,"authentic default string retired");
 runtime.stop();require(liveCount()==0,"all guarded owners retired");guards();image.verify();providers.verify();
 std::cout<<"{\"passed\":true,\"hook_calls\":"<<recorderCalls[0]<<",\"predicate_calls\":"<<recorderCalls[1]<<",\"overlay_refreshes\":"<<recorderCalls[2]<<",\"demo_writer_calls\":"<<recorderCalls[3]<<"}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
