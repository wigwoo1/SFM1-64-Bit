// TEST ONLY typed native server storage versus actual constructed original.
#ifndef _WIN64
#include "game_server_storage_reference_fixture.h"
#else
#include "engine_keyvalues_reference_fixture.h"
#include <filesystem>
constexpr size_t serverBufferBytes=0x5000;
void* serverBuffer=nullptr;unsigned serverAllocations=0,serverFrees=0;
uint8_t clientByte(size_t i){return uint8_t((i*29u+11u)^(i>>4));}
#endif
#include "source_game_server_storage_candidate.h"
std::array<void*,4> borrowed{};constexpr std::array<unsigned,4> kinds{{1,3,2,4}};
constexpr std::array<size_t,4> counts{{1024,512,8192,512}};
#ifndef _WIN64
constexpr std::array<size_t,4> offsets{{0x26c,0x226c,0x326c,0x1326c}};
void* item(unsigned group,size_t index){require(group<4&&index<counts[group],"actual precache array index");return static_cast<uint8_t*>(serverObject)+offsets[group]+8*index;}
void bind(unsigned group,size_t index,unsigned kind,void* payload){const std::array<uintptr_t,4> methods{{0x101b1ab0,0x101b1af0,0x101b1ad0,0x101b1b10}};reinterpret_cast<void(__thiscall*)(void*,void*)>(methods.at(kind-1))(item(group,index),payload);}
void* fetch(unsigned group,size_t index){return reinterpret_cast<void*(__thiscall*)(void*)>(0x101b1a90)(item(group,index));}
uint32_t uses(unsigned group,size_t index){return reinterpret_cast<uint32_t(__thiscall*)(void*)>(0x101b1b40)(item(group,index));}
#else
struct ServerMemory;
using Owner=SourceGameServerStorageCandidate<ServerMemory>;Owner* nativeOwner=nullptr;
struct ServerMemory {
 void* allocate(size_t bytes){require(bytes==serverBufferBytes&&serverAllocations==0,"one native server backing allocation");serverBuffer=::allocate(bytes);++serverAllocations;require(uintptr_t(serverBuffer)>UINT32_MAX,"native fullwidth actual backing");return serverBuffer;}
 void release(void* p){require(p==serverBuffer&&live(p)&&nativeOwner&&nativeOwner->lifetime()==Owner::Life::Releasing&&nativeOwner->allocation()==p&&nativeOwner->entries()==p&&nativeOwner->capacity()==1024&&nativeOwner->liveEntries()==0,"single native owner retains both aliases until allocator release");++serverFrees;::release(p);}
};
void bind(unsigned group,size_t index,unsigned kind,void* payload){nativeOwner->entry(group,index).bind(kind,payload);}
void* fetch(unsigned group,size_t index){return nativeOwner->entry(group,index).fetch();}
uint32_t uses(unsigned group,size_t index){return nativeOwner->entryView(group,index).uses();}
#endif
unsigned identity(const void* p){if(!p)return 0;for(unsigned i=0;i<4;++i)if(p==borrowed[i])return i+1;throw std::runtime_error("unknown actual borrowed resource");}
void checkBorrowed(){for(unsigned n=0;n<4;++n){require(live(borrowed[n])&&block(borrowed[n]).size==64,"borrowed resources are not owned/retired by server storage");for(unsigned i=0;i<64;++i)require(static_cast<uint8_t*>(borrowed[n])[i]==uint8_t(n*37+i),"all borrowed payload bytes retained");}}
void snapshotStorage(std::ostream& out,unsigned phase){
#ifndef _WIN64
 const bool constructed=serverRegistrations!=0,retired=rd<uint32_t>(serverObject,0)==0x103234b0;
#else
 const bool constructed=nativeOwner!=nullptr,retired=constructed&&nativeOwner->lifetime()==Owner::Life::Retired;
#endif
 emit(out,uint32_t(phase));emit(out,uint32_t(!constructed?0:retired?2:1));
#ifndef _WIN64
 const auto capacity=rd<uint32_t>(serverObject,0x130),count=rd<uint32_t>(serverObject,0x138);const auto first=rd<uint32_t>(serverObject,0x12c),second=rd<uint32_t>(serverObject,0x13c);
 require((!first||first==uintptr_t(serverBuffer))&&first==second,"actual original sole backing/two alias identity");
#else
 const auto capacity=constructed?nativeOwner->capacity():0,count=constructed?nativeOwner->liveEntries():0;const auto first=constructed?nativeOwner->allocation():nullptr,second=constructed?nativeOwner->entries():nullptr;require(first==second&&(!first||first==serverBuffer),"actual native sole backing/two alias identity");
#endif
 for(auto value:{capacity,count,uint32_t(first!=0),uint32_t(second!=0),uint32_t(serverAllocations),uint32_t(serverFrees),uint32_t(serverBuffer&&live(serverBuffer))})emit(out,value);
 for(unsigned group=0;group<4;++group){emit(out,uint32_t(constructed?counts[group]:0));if(constructed)for(size_t i=0;i<counts[group];++i){
#ifndef _WIN64
  const auto flags=rd<uint32_t>(item(group,i),0);const auto pointer=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(item(group,i),4)));const auto useCount=retired?flags>>3:uses(group,i);
#else
  const auto& e=nativeOwner->entryView(group,i);const auto flags=e.flagsAndUses;const auto pointer=e.payload;const auto useCount=e.uses();if(pointer)require(uintptr_t(pointer)>UINT32_MAX,"native fullwidth borrowed entry pointer");
#endif
  emit(out,flags);emit(out,uint32_t(identity(pointer)));emit(out,useCount);
 }}
 if(serverBuffer){require(block(serverBuffer).size==serverBufferBytes,"actual server backing extent");out.write(static_cast<const char*>(serverBuffer),serverBufferBytes);}
 require(bool(out),"complete semantic server storage stream");checkBorrowed();guards();
}
int main(int argc,char** argv){try{
 require(argc==3,"private input or dash plus disposable output");const auto output=std::filesystem::absolute(argv[2]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated private D output");
#ifndef _WIN64
 const auto input=std::filesystem::canonical(argv[1]);require(input.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private copied original input");AddVectoredExceptionHandler(0,&diagnostic);NativePrivateWorldImageFixture image(input.string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);const std::vector<uint8_t> before(image.base,image.base+image.size);std::ofstream reference(output.string()+".original.bin",std::ios::binary);
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-","native64 without original runtime inputs");ServerMemory memory;void* ownerStorage=nullptr;
#endif
 for(unsigned n=0;n<4;++n){borrowed[n]=allocate(64);for(unsigned i=0;i<64;++i)static_cast<uint8_t*>(borrowed[n])[i]=uint8_t(n*37+i);}
 std::ofstream wire(output,std::ios::binary);require(bool(wire),"server storage wire opens");snapshotStorage(wire,0);
#ifndef _WIN64
 snapshotServer(reference,0);table[1]=uintptr_t(&serverAllocate);table[5]=uintptr_t(&serverRelease);{PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},captureServerExit};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b400)();observer.configure(false);require(observer.hits==1,"actual server exit registration capture");}
#else
 ownerStorage=allocate(sizeof(Owner));require(uintptr_t(ownerStorage)>UINT32_MAX,"actual native owner storage");nativeOwner=new(ownerStorage)Owner(memory);
#endif
 auto snapshot=[&](unsigned phase){snapshotStorage(wire,phase);
#ifndef _WIN64
  snapshotServer(reference,phase);verifyOutside(image,before);if(phase<6){require(reinterpret_cast<int(__thiscall*)(void*)>(0x1012dbe0)(serverObject)==0,"actual fresh original client getter");const float time=reinterpret_cast<float(__thiscall*)(void*)>(0x1012d870)(serverObject);require(rd<uint32_t>(&time,0)==0,"actual fresh original clock remains positive zero");}
#endif
 };
 snapshot(1);for(size_t i=0;i<serverBufferBytes;++i)static_cast<uint8_t*>(serverBuffer)[i]=clientByte(i);
 for(unsigned g=0;g<4;++g)for(size_t index:{size_t(0),counts[g]-1}){bind(g,index,kinds[g],borrowed[g]);for(unsigned n=0;n<3;++n)require(fetch(g,index)==borrowed[g],"actual populated entry returns borrowed payload");require(uses(g,index)==3,"actual entry use count increments");}snapshot(2);
 for(unsigned g=0;g<4;++g)bind(g,0,kinds[g],nullptr);snapshot(3);for(unsigned g=0;g<4;++g)require(!fetch(g,0)&&uses(g,0)==3,"null binding/fetch retains previous upper counter");snapshot(4);
 for(unsigned g=0;g<4;++g){bind(g,0,kinds[(g+1)%4],borrowed[(g+1)%4]);require(uses(g,0)==0&&fetch(g,0)==borrowed[(g+1)%4]&&uses(g,0)==1,"rebind changes kind/pointer and resets nonnull use count");}snapshot(5);
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(serverExit)();require(serverFrees==1&&!live(serverBuffer),"genuine server destructor consumes owned buffer once");
#else
 nativeOwner->close();bool refused=false;try{nativeOwner->entry(0,0);}catch(const std::invalid_argument&){refused=true;}require(refused,"retired native storage cannot mutate entries");
#endif
 snapshot(6);checkBorrowed();for(auto* p:borrowed)release(p);require(serverAllocations==1&&serverFrees==1,"exact one owned server buffer lifetime");
#ifndef _WIN64
 table[1]=uintptr_t(&allocateBoundary);table[5]=uintptr_t(&releaseBoundary);reference.close();require(bool(reference),"original complete-state wire closes");const std::vector<uint8_t> retiredServer(static_cast<uint8_t*>(serverObject),static_cast<uint8_t*>(serverObject)+serverWindowBytes);auto expected=runtime.stop();require(std::memcmp(serverObject,retiredServer.data(),serverWindowBytes)==0,"CRT cleanup preserves independently checked complete retired server window");std::memcpy(expected.data()+serverAddress-uintptr_t(image.base),retiredServer.data(),serverWindowBytes);require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine image after composed server and actual CRT retirement");image.verify();
#else
 nativeOwner->~Owner();release(ownerStorage);nativeOwner=nullptr;
#endif
 guards();require(liveCount()==0,"all owned/caller/CRT storage balanced");wire.close();require(bool(wire),"semantic storage wire closes");std::cout<<"{\"passed\":true,\"states\":7,\"precache_entries\":10240,\"populated_endpoints\":8,\"owned_bytes\":20480,\"borrowed_resources\":4,\"allocations\":1,\"frees\":1}\n";
 }catch(const std::exception& e){std::cerr<<"SERVER_STORAGE_FAILED: "<<e.what()<<'\n';return 1;}}
