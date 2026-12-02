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
int main(int argc,char** argv){try{
 require(sizeof(void*)==4&&argc==3,"x86 private reference input and disposable output required");
 const auto input=std::filesystem::canonical(argv[1]),output=std::filesystem::absolute(argv[2]);
 require(input.generic_string().rfind("D:/SFM64-development-tests/",0)==0&&output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated private D input/output only");
 auto* faultHandler=AddVectoredExceptionHandler(0,&diagnostic);require(faultHandler!=nullptr,"private diagnostic handler");
 NativePrivateWorldImageFixture image(input.string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);
 require(liveCount()==1&&blocks.size()==1,"genuine CRT storage before server construction");
 for(size_t i=0;i<serverWindowBytes;++i)require(static_cast<uint8_t*>(serverObject)[i]==0,"fresh actual global PE zero fill");
 const std::vector<uint8_t> before(image.base,image.base+image.size);std::ofstream out(output,std::ios::binary);require(bool(out),"server wire opens");snapshotServer(out,0);
 require(table[1]==uintptr_t(&allocateBoundary)&&table[5]==uintptr_t(&releaseBoundary),"actual existing guarded allocator entries");table[1]=uintptr_t(&serverAllocate);table[5]=uintptr_t(&serverRelease);
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},captureServerExit};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b400)();capture.configure(false);require(capture.hits==1,"sole captured exit registration");}
 require(serverExit&&serverRegistrations==1&&serverAllocations==1&&serverFrees==0&&liveCount()==2&&blocks.size()==2,"real global server construction and separate buffer/CRT owners");
 require(rd<uint32_t>(serverObject,0x214)==0&&rd<uint32_t>(serverObject,0x218)==0&&rd<uint32_t>(serverObject,0x21c)==0&&rd<uint32_t>(serverObject,0x220)==0,"constructor does not manufacture map edict backing/counts");
 using Clients=int(__thiscall*)(void*);using Clock=float(__thiscall*)(void*);
 require(reinterpret_cast<Clients>(0x1012dbe0)(serverObject)==0,"genuine constructor client-limit getter");
 const float clock=reinterpret_cast<Clock>(0x1012d870)(serverObject);require(rd<uint32_t>(&clock,0)==0,"genuine fresh tick clock is positive zero");
 for(size_t i=0;i<serverBufferBytes;++i)require(static_cast<uint8_t*>(serverBuffer)[i]==0xa5,"constructor retains entire uninitialized allocated payload");verifyOutside(image,before);snapshotServer(out,1);
 // Authored client bytes exercise real owned storage, without inventing live
 // container entries, edicts, counts, service pointers or clock values.
 for(size_t i=0;i<serverBufferBytes;++i)static_cast<uint8_t*>(serverBuffer)[i]=clientByte(i);verifyOutside(image,before);snapshotServer(out,2);
 reinterpret_cast<void(__cdecl*)()>(serverExit)();require(serverFrees==1&&!live(serverBuffer)&&liveCount()==1,"actual registered cleanup retires only server storage");verifyOutside(image,before);snapshotServer(out,3);
 table[1]=uintptr_t(&allocateBoundary);table[5]=uintptr_t(&releaseBoundary);out.close();require(bool(out),"server wire closes");
 auto expected=runtime.stop();std::memcpy(expected.data()+serverAddress-uintptr_t(image.base),serverObject,serverWindowBytes);
 require(std::memcmp(expected.data(),image.base,image.size)==0,"entire engine image equals genuine CRT retirement plus independently checked server window");guards();image.verify();require(liveCount()==0&&serverAllocations==1&&serverFrees==1,"selected storage balanced");
 require(RemoveVectoredExceptionHandler(faultHandler)!=0,"private diagnostic removal");
 std::cout<<"{\"passed\":true,\"snapshots\":4,\"observed_server_bytes\":82564,\"owned_buffer_bytes\":20480,\"allocations\":1,\"frees\":1,\"exit_registrations\":1,\"max_clients\":0,\"clock_bits\":0}\n";
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
