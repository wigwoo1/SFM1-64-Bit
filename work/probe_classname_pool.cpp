#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "source_classname_pool_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
struct Block {std::unique_ptr<uint8_t[]> bytes;size_t size;bool live=true;};
std::vector<Block> blocks;unsigned reallocations=0;
uint8_t* allocate(size_t size){
 require(size>0&&size<0x400000,"allocation extent");auto memory=std::make_unique<uint8_t[]>(size+64);std::memset(memory.get(),0xaf,size+64);std::memset(memory.get()+32,0xa5,size);auto* result=memory.get()+32;blocks.push_back({std::move(memory),size,true});return result;
}
Block& block(void* p){for(auto& b:blocks)if(b.bytes.get()+32==p)return b;throw std::runtime_error("unknown allocation");}
bool live(const void* p){for(const auto& b:blocks)if(b.bytes.get()+32==p)return b.live;return false;}
void release(void* p){if(!p)return;auto& b=block(p);require(b.live,"double release");b.live=false;std::memset(b.bytes.get()+32,0xdd,b.size);}
void* resize(void* p,size_t size){if(!p)return allocate(size);const size_t oldSize=block(p).size;require(block(p).live,"resize live block");auto* result=allocate(size);std::memcpy(result,p,std::min(oldSize,size));release(p);++reallocations;return result;}
size_t liveCount(){size_t n=0;for(const auto& b:blocks)n+=b.live;return n;}
void guards(){for(const auto& b:blocks){for(size_t j=0;j<32;++j)require(b.bytes[j]==0xaf&&b.bytes[32+b.size+j]==0xaf,"allocator guard modified");if(!b.live)for(size_t j=0;j<b.size;++j)require(b.bytes[32+j]==0xdd,"retired block modified");}}
#ifndef _WIN64
std::array<uintptr_t,6> table{};struct Allocator{uintptr_t* table;};Allocator allocator{table.data()};Allocator* allocatorOwner=&allocator;unsigned registrations=0;
void* __fastcall allocateBoundary(void* self,void*,uint32_t size){require(self==&allocator,"allocation owner");return allocate(size);}
void* __fastcall resizeBoundary(void* self,void*,void* p,uint32_t size){require(self==&allocator,"resize owner");return resize(p,size);}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator,"release owner");release(p);}
void registration(unsigned slot,CONTEXT& c){require(slot==0&&*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10434090&&++registrations==1,"pool shutdown registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
LONG CALLBACK diagnostic(EXCEPTION_POINTERS* p){if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||p->ExceptionRecord->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){std::cerr<<"PRIVATE_REFERENCE_FAULT ip="<<std::hex<<p->ContextRecord->Eip<<" ecx="<<p->ContextRecord->Ecx<<'\n';ExitProcess(94);}return EXCEPTION_CONTINUE_SEARCH;}
#else
struct Host{char* allocateString(size_t size){return reinterpret_cast<char*>(allocate(size));}void releaseString(char* p){release(p);}};
#endif
int main(int argc,char** argv){try{
 require(argc==4,"server or -, input, output required");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x638000);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));
 PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0,0,0},registration};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041d6d0)();observer.configure(false);
 require(registrations==1&&*reinterpret_cast<uint32_t*>(0x10637ed8)==0x1038ba70&&*reinterpret_cast<uint32_t*>(0x10637ee0)==256&&liveCount()==1,"actual global initializer and compare mode");
 reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(liveCount()==1&&*reinterpret_cast<uint16_t*>(0x10637eea)==0,"initial empty clear");
#else
 Host host;auto pool=std::make_unique<SourceClassnamePoolCandidate<Host>>(host);
 pool->clear();require(pool->size()==0&&liveCount()==0,"initial owned empty clear");
#endif
 std::ifstream input(argv[2],std::ios::binary);std::ofstream out(argv[3],std::ios::binary);require(bool(input)&&bool(out),"streams");
 auto read=[&](auto& v){input.read(reinterpret_cast<char*>(&v),sizeof(v));require(bool(input),"input read");};
 uint32_t epochs;read(epochs);require(epochs==2,"two lifetime epochs");unsigned calls=0,nextIdentity=1;std::map<const char*,unsigned> identities;
 for(unsigned epoch=0;epoch<epochs;++epoch){uint32_t count;read(count);require(count<10000,"corpus count");std::vector<std::pair<const char*,std::string>> retained;
#ifndef _WIN64
  const unsigned startResize=reallocations;
#endif
  for(unsigned index=0;index<count;++index){int32_t length;read(length);require(length>=-1&&length<4096,"token length");std::vector<char> caller(size_t(std::max(length,0))+1,0);if(length>0)input.read(caller.data(),length);require(bool(input),"token read");const char* value=length<0?nullptr:caller.data();const char* result;
#ifndef _WIN64
   uint32_t output=0xcccccccc;require(reinterpret_cast<uint32_t*(__cdecl*)(uint32_t*,const char*)>(0x10155830)(&output,value)==&output,"actual wrapper result identity");result=reinterpret_cast<const char*>(output);const unsigned size=*reinterpret_cast<uint16_t*>(0x10637eea);
#else
   result=pool->intern(value);const unsigned size=unsigned(pool->size());
#endif
   unsigned id=0;std::string spelling;
   if(result){require(result!=value&&live(result),"interned string owns retained independent storage");spelling=result;auto found=identities.find(result);if(found==identities.end()){id=nextIdentity++;identities.emplace(result,id);retained.push_back({result,spelling});}else id=found->second;}
   else require(length<=0,"nonempty successful corpus unexpectedly null");
   std::fill(caller.begin(),caller.end(),'!');for(const auto& old:retained)require(live(old.first)&&std::strcmp(old.first,old.second.c_str())==0,"caller mutation/node movement changed retained string");guards();
   const std::array<uint32_t,6> row{1,epoch,index,id,size,uint32_t(spelling.size())};out.write(reinterpret_cast<const char*>(row.data()),sizeof(row));out.write(spelling.data(),std::streamsize(spelling.size()));require(bool(out),"result write");++calls;
  }
  const unsigned unique=unsigned(retained.size());
#ifndef _WIN64
  const unsigned beforeResize=reallocations;
#endif
#ifndef _WIN64
  require(liveCount()==retained.size()+1,"native strings plus retained tree storage");reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(*reinterpret_cast<uint16_t*>(0x10637eea)==0&&liveCount()==1,"actual clear releases strings and retains node storage");reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(liveCount()==1,"repeated empty clear");
#else
  require(liveCount()==retained.size(),"owned string storage count");pool->clear();pool->clear();require(pool->size()==0&&liveCount()==0,"owned clear releases strings");
#endif
  for(const auto& old:retained)require(!live(old.first),"clear left string allocated");guards();
  const std::array<uint32_t,4> row{2,epoch,unique,0};out.write(reinterpret_cast<const char*>(row.data()),sizeof(row));require(bool(out),"clear write");
#ifndef _WIN64
  if(epoch==0)require(beforeResize>startResize,"actual growth beyond initial256 nodes");else require(beforeResize==startResize,"clear reuses retained tree capacity");require(beforeResize==reallocations,"clear does not reallocate");
#endif
 }
 require(input.peek()==std::char_traits<char>::eof(),"trailing input");
 // Leave a live string for actual destructor cleanup, rather than testing
 // destruction only on an already empty pool.
#ifndef _WIN64
 uint32_t last=0;reinterpret_cast<uint32_t*(__cdecl*)(uint32_t*,const char*)>(0x10155830)(&last,"destructor-owned-name");require(last&&live(reinterpret_cast<void*>(last)),"destructor live string");reinterpret_cast<void(__thiscall*)(void*)>(0x1038bbd0)(reinterpret_cast<void*>(0x10637ed8));require(!live(reinterpret_cast<void*>(last))&&*reinterpret_cast<uint32_t*>(0x10637edc)==0&&*reinterpret_cast<uint32_t*>(0x10637ee0)==0&&*reinterpret_cast<uint16_t*>(0x10637eea)==0,"actual pool destructor released string and nodes");image.verify();
#else
 const char* last=pool->intern("destructor-owned-name");require(last&&live(last),"owned destructor live string");pool.reset();require(!live(last),"owned destructor released string");
#endif
 require(liveCount()==0,"all pool storage released");guards();out.close();require(bool(out),"close");std::cout<<"{\"calls\":"<<calls<<",\"epochs\":2,\"passed\":true,\"node_reallocations\":"<<reallocations<<"}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
