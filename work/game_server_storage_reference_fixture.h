// Checked original-only helper prefix. Frozen parent unchanged.
// TEST ONLY actual global server constructor/captured cleanup, not map startup.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include <filesystem>

constexpr uintptr_t serverAddress=0x1060d4e8;
// Observation window through the last constructor field plus its alignment.
// This is not an independently established sizeof(CGameServer).
constexpr size_t serverWindowBytes=0x14284,serverBufferBytes=0x5000;
void* serverObject=reinterpret_cast<void*>(serverAddress);
void* serverBuffer=nullptr;unsigned serverAllocations=0,serverFrees=0;
uintptr_t serverExit=0;unsigned serverRegistrations=0;

void* __fastcall serverAllocate(void* self,void* unused,uint32_t bytes){
 require(self==&allocator&&bytes==serverBufferBytes&&!serverBuffer&&serverAllocations==0,"one genuine server buffer allocation");
 auto* result=allocateBoundary(self,unused,bytes);require(result&&live(result)&&block(result).size==serverBufferBytes,"real backed server buffer");
 serverBuffer=result;++serverAllocations;return result;
}
void __fastcall serverRelease(void* self,void* unused,void* pointer){
 require(self==&allocator&&pointer==serverBuffer&&live(pointer)&&serverAllocations==1&&serverFrees==0,"one genuine server buffer retirement");
 require(rd<uint32_t>(serverObject,0)==0x1034c104&&rd<uint32_t>(serverObject,0x12c)==uintptr_t(pointer)&&rd<uint32_t>(serverObject,0x13c)==uintptr_t(pointer)&&rd<uint32_t>(serverObject,0x130)==1024&&rd<uint32_t>(serverObject,0x138)==0,"base destructor owns actual buffer until allocator release");
 releaseBoundary(self,unused,pointer);++serverFrees;
}
void captureServerExit(unsigned slot,CONTEXT& context){
 require(slot==0&&serverRegistrations==0&&rd<uint32_t>(reinterpret_cast<void*>(context.Esp),4)==0x10316a00,"actual server cleanup registration");
 serverExit=0x10316a00;++serverRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(context);
}
uint8_t clientByte(size_t index){return uint8_t((index*29u+11u)^(index>>4));}
void verifyOutside(const NativePrivateWorldImageFixture& image,const std::vector<uint8_t>& before){
 const auto offset=serverAddress-uintptr_t(image.base);
 require(std::memcmp(image.base,before.data(),offset)==0&&std::memcmp(image.base+offset+serverWindowBytes,before.data()+offset+serverWindowBytes,image.size-offset-serverWindowBytes)==0,"every image byte outside observed server window unchanged");image.verify();
}
void snapshotServer(std::ostream& out,unsigned phase){
 std::vector<uint8_t> state(static_cast<uint8_t*>(serverObject),static_cast<uint8_t*>(serverObject)+serverWindowBytes);
 for(auto offset:{0x12cu,0x13cu}){const auto pointer=rd<uint32_t>(state.data(),offset);require(!pointer||pointer==uintptr_t(serverBuffer),"actual server buffer alias");wr<uint32_t>(state.data(),offset,pointer?1u:0u);}
 emit(out,uint32_t(phase));emit(out,uint32_t(serverWindowBytes));out.write(reinterpret_cast<const char*>(state.data()),state.size());
 emit(out,uint32_t(serverAllocations));emit(out,uint32_t(serverFrees));emit(out,uint32_t(serverRegistrations));emit(out,uint32_t(serverBuffer&&live(serverBuffer)));
 if(serverBuffer){require(block(serverBuffer).size==serverBufferBytes,"server buffer extent");out.write(static_cast<const char*>(serverBuffer),serverBufferBytes);}
 require(bool(out),"server snapshot write");guards();
}
