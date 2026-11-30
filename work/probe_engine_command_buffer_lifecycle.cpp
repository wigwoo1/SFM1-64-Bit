#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include <iostream>

#ifdef _WIN64
#error This probe executes the installed x86 engine only from its private rebased test image.
#endif

uint32_t capturedCleanup=0;unsigned cleanupRegistrations=0;
void captureCleanup(unsigned slot,CONTEXT& c){
 require(slot==0&&++cleanupRegistrations==1,"one command-buffer cleanup registration");
 capturedCleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);
 require(capturedCleanup==0x10316ff0,"actual command-buffer cleanup identity");
 PrivateX86BoundaryObserverFixture::returnCdecl(c);
}

LONG CALLBACK detailFault(EXCEPTION_POINTERS* p){
 if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||p->ExceptionRecord->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){
  const auto* c=p->ContextRecord;
  std::cerr<<"DETAIL_FAULT ip="<<std::hex<<c->Eip<<" ecx="<<c->Ecx<<" eax="<<c->Eax<<" edx="<<c->Edx;
  if(p->ExceptionRecord->NumberParameters>=2)std::cerr<<" access="<<p->ExceptionRecord->ExceptionInformation[0]<<" address="<<p->ExceptionRecord->ExceptionInformation[1];
  std::cerr<<'\n';
  const auto* stack=reinterpret_cast<const uint32_t*>(c->Esp);
  for(unsigned i=0;i<16;++i)std::cerr<<"STACK["<<i<<"]="<<std::hex<<stack[i]<<'\n';
 }
 return EXCEPTION_CONTINUE_SEARCH;
}

int main(int argc,char** argv){
 try{
  require(argc==3,"private engine image path and output path");
  SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
  AddVectoredExceptionHandler(1,detailFault);
  AddVectoredExceptionHandler(0,diagnostic);
  NativePrivateWorldImageFixture image(argv[1]);
  image.seal();
  EngineCRTReferenceFixture runtime(image);
  require(table[1]==uintptr_t(&allocateBoundary)&&table[3]==uintptr_t(&resizeBoundary)&&table[5]==uintptr_t(&releaseBoundary),"actual host allocator vtable slots remain installed");
  require(*reinterpret_cast<uint32_t*>(0x1031a4e8)==uint32_t(uintptr_t(&allocatorOwner)),"engine allocator import retains exact owner-indirection");
  const auto before=liveCount();
  require(before==1,"only the actual CRT thread state is live before Cbuf init");
  const std::vector<uint8_t> startImage(image.base,image.base+image.size);
  using Init=void(__cdecl*)();
  using Destroy=void(__cdecl*)();
  {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},captureCleanup};observer.configure(true);
   reinterpret_cast<Init>(0x1030c900)();observer.configure(false);}
  reinterpret_cast<Init>(0x1030c930)();
  std::array<uint32_t,5> allocations{};
  for(unsigned i=0;i<5;++i){
   const uintptr_t address=0x106297b0u+i*0x2554u;
   auto* object=reinterpret_cast<void*>(address);
   const uint32_t storage=rd<uint32_t>(object,0x2008);
   require(storage!=0&&live(reinterpret_cast<void*>(uintptr_t(storage))),"each actual command-buffer storage allocation is live");
   require(std::find(allocations.begin(),allocations.begin()+i,storage)==allocations.begin()+i,"command-buffer storage allocations are unique");
   allocations[i]=storage;
   require(rd<uint32_t>(object,0x200c)==32&&rd<uint32_t>(object,0x2010)==32,"fresh command-list capacity/growth");
   require(rd<uint32_t>(object,0x2014)==0&&rd<uint32_t>(object,0x2018)==0&&rd<uint32_t>(object,0x2028)==0,"fresh command-buffer queue state");
   require(rd<uint32_t>(object,0x202c)==UINT32_MAX&&rd<uint32_t>(object,0x2034)==0,"fresh command-buffer bounds/text state");
   require(rd<uint32_t>(object,0x2038)==UINT32_MAX&&rd<uint32_t>(object,0x203c)==1,"actual initialized flags");
   require(rd<uint32_t>(object,0x2044)==0x2000,"actual per-buffer limit");
  }
  require(liveCount()>before,"real allocator observes storage for all five command buffers");
  require(liveCount()==before+5,"exact five backing allocations");
  auto predict=[&](std::vector<uint8_t>& expected,bool retired){
   for(unsigned i=0;i<5;++i){
    const size_t at=0x6297b0u+i*0x2554u;
    for(const auto& field:std::array<std::pair<size_t,uint32_t>,8>{{
      {0x2008,retired?0u:allocations[i]},{0x200c,retired?0u:32u},{0x2010,32},
      {0x202c,UINT32_MAX},{0x2038,UINT32_MAX},{0x203c,1},{0x2044,0x2000},{0x2028,0}}})
     wr<uint32_t>(expected.data(),at+field.first,field.second);
   }
   wr<uint8_t>(expected.data(),0x6a763d,1);
   const auto* separators=reinterpret_cast<const unsigned char*>(0x1035114c);
   for(size_t i=0;separators[i];++i)wr<uint8_t>(expected.data(),0x6a7530+separators[i],1);
  };
  auto expectedLive=startImage;predict(expectedLive,false);
  require(std::memcmp(image.base,expectedLive.data(),image.size)==0,"whole initialized image matches independently predicted buffer fields/token table");
  for(auto address:allocations){
   auto* p=reinterpret_cast<void*>(uintptr_t(address));require(block(p).size==648,"exact backing extent");
   std::array<uint8_t,648> expected;expected.fill(0xa5);wr<uint32_t>(expected.data(),0,0);wr<uint32_t>(expected.data(),4,32);
   require(std::memcmp(p,expected.data(),expected.size())==0,"all initialized backing bytes/header/unused poison");
  }
  require(rd<uint32_t>(reinterpret_cast<void*>(0x10635254),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x10635258),0)==0,"actual queue lock state reset");
  require(cleanupRegistrations==1&&capturedCleanup==0x10316ff0,"captured actual cleanup before retirement");
  reinterpret_cast<Destroy>(uintptr_t(capturedCleanup))();
  for(auto storage:allocations)require(!live(reinterpret_cast<void*>(uintptr_t(storage))),"actual registered cleanup releases each command-buffer storage owner");
  require(liveCount()==before,"command-buffer cleanup balances its genuine allocations");
  auto expectedRetired=startImage;predict(expectedRetired,true);
  require(std::memcmp(image.base,expectedRetired.data(),image.size)==0,"whole retired image changes only predicted owners/fields");
  auto expected=runtime.stop();
  predict(expected,true);
  require(std::memcmp(image.base,expected.data(),image.size)==0,"whole final image after actual CRT retirement");
  image.verify();
  std::ofstream out(argv[2],std::ios::binary|std::ios::trunc);
  require(bool(out),"result output opens");
  out.write(reinterpret_cast<const char*>(expected.data()),std::streamsize(expected.size()));
  out.close();
  require(bool(out),"result output closes");
  guards();
  std::cout<<"{\"passed\":true,\"command_buffers\":5,\"actual_init\":\"0x1030c900\",\"actual_retire\":\"0x10316ff0\"}\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
