#include "classname_pool_factory_test_fixture.h"
#include "source_empty_event_manager_candidate.h"
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
constexpr size_t span=0xa8;
unsigned exitRegistrations=0,resetEntries=0;
#ifndef _WIN64
void boundary(unsigned slot,CONTEXT& c){
 if(slot==0){require(*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10317540,"actual registered cleanup");++exitRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
 require(slot==1&&c.Ecx==0x106443c8,"actual reset receiver");require(*reinterpret_cast<uint32_t*>(0x10644464)==0&&*reinterpret_cast<uint32_t*>(0x10644468)==0,"reset entry unlocked manager");++resetEntries;c.EFlags|=0x10000;
}
void __fastcall forbiddenContention(void*,void*,uint32_t,uint32_t){throw std::runtime_error("contention excluded from single-thread fixture");}
#else
struct SymbolNode{uint16_t links[4];uintptr_t text;};
struct Storage{
 struct Guarded{std::array<uint64_t,4> before;std::array<SymbolNode,16> data;std::array<uint64_t,4> after;};
 std::unique_ptr<Guarded> backing;SymbolNode* nodes=nullptr;bool allocated=false,released=false;
 SymbolNode* allocateSymbolNodes(size_t count){require(count==16&&!allocated,"initial symbol allocation");backing=std::make_unique<Guarded>();backing->before.fill(0xafaeadacabaaa9a8ull);backing->after.fill(0xafaeadacabaaa9a8ull);nodes=backing->data.data();require(uintptr_t(nodes)>UINT32_MAX,"native64 symbol storage above4GiB");allocated=true;return nodes;}
 uint64_t identity(SymbolNode* p){require(p==nodes,"typed symbol identity");return 1;}
 void releaseSymbolNodes(SymbolNode* p){require(allocated&&!released&&p==nodes,"typed symbol retirement");std::memset(backing->data.data(),0xdd,sizeof(backing->data));nodes=nullptr;released=true;}
 void verify(){require(backing!=nullptr,"typed retained block");for(auto v:backing->before)require(v==0xafaeadacabaaa9a8ull,"typed prefix guard");for(auto v:backing->after)require(v==0xafaeadacabaaa9a8ull,"typed suffix guard");if(released){auto* p=reinterpret_cast<const uint8_t*>(backing->data.data());for(size_t i=0;i<sizeof(backing->data);++i)require(p[i]==0xdd,"typed retired storage guard");}}
} storage;
SourceEmptyEventManagerCandidate state;
#endif
void snapshot(std::ofstream& out,unsigned step){std::array<uint8_t,span> wire{};
#ifndef _WIN64
 const auto* p=reinterpret_cast<const uint8_t*>(0x106443c8);std::memcpy(wire.data(),p,span);const auto v=get<uint32_t>(p,0);require(v==(step==4?0x1033e76cu:0x103555acu),"actual lifecycle interface");put<uint32_t>(wire.data(),0,step==4?2:1);
 require(get<uint32_t>(p,0x78)==0x1000ce30,"actual event name comparator");put<uint32_t>(wire.data(),0x78,0xe200);
 require(blocks.size()==1&&blocks[0].size==192&&!blocks[0].live,"actual symbol allocate/free lifecycle");require(get<uint32_t>(p,0x44)==uintptr_t(blocks[0].bytes.get()+32),"retired symbol cursor identity");put<uint32_t>(wire.data(),0x44,0xe100);
#else
 storage.verify();require(storage.allocated&&storage.released&&!storage.nodes,"owned symbol storage balanced");put<uint32_t>(wire.data(),0,state.phase==SourceEmptyEventManagerCandidate::Phase::Retired?2:1);put<uint32_t>(wire.data(),0x3c,state.symbolRoot);put<uint32_t>(wire.data(),0x40,state.symbolLast);require(state.retiredSymbolAllocation==1,"owned retired allocation ID");put<uint32_t>(wire.data(),0x44,0xe100);put<uint32_t>(wire.data(),0x58,state.symbolGrowth);put<uint32_t>(wire.data(),0x78,0xe200);put<uint32_t>(wire.data(),0x88,state.dictionaryRoot);put<uint32_t>(wire.data(),0x90,state.dictionaryFree);put<uint32_t>(wire.data(),0x94,state.dictionaryLast);wire[0xa4]=state.changed?1:0;
#endif
 out.write(reinterpret_cast<const char*>(&step),4);out.write(reinterpret_cast<const char*>(wire.data()),wire.size());require(bool(out),"snapshot output");guards();
}
int main(int argc,char** argv){try{
 require(argc==3,"engine or -, output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x644470);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1031a4e8)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x1031a210)=uint32_t(uintptr_t(&GetCurrentThreadId));*reinterpret_cast<uint32_t*>(0x1031a4c0)=uint32_t(uintptr_t(&forbiddenContention));
 const std::vector<uint8_t> before(image.base,image.base+image.size);PrivateX86BoundaryObserverFixture observer{{0x102de494,0x10175030,0,0},boundary};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030d430)();observer.configure(false);require(exitRegistrations==1&&resetEntries==1,"actual initializer/reset entry counts");
#else
 state.construct(storage);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");snapshot(out,0);
 for(unsigned step=1;step<=3;++step){
#ifndef _WIN64
 observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(0x10175030)(reinterpret_cast<void*>(0x106443c8));observer.configure(false);
#else
 state.reset();
#endif
 snapshot(out,step);}
#ifndef _WIN64
 observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10317540)();observer.configure(false);require(resetEntries==5&&exitRegistrations==1,"whole initializer/repeated reset/registered destructor");
 auto expected=before;std::memcpy(expected.data()+0x6443c8,image.base+0x6443c8,span);
 // Actual generic tree's one-time empty-node sentinel, not an arbitrary image exemption.
 require(get<uint32_t>(image.base,0x42c64c)==UINT32_MAX&&get<uint32_t>(image.base,0x42c650)==UINT32_MAX&&get<uint32_t>(image.base,0x42c654)==UINT32_MAX&&get<uint32_t>(image.base,0x42c658)==1&&get<uint32_t>(image.base,0x42c65c)==1,"actual lazy tree sentinel");
 for(size_t at=0x42c64c;at<=0x42c65c;at+=4)put<uint32_t>(expected.data(),at,at<0x42c658?UINT32_MAX:1);
 require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated engine image changed");image.verify();require(liveCount()==0,"native allocations balanced");
#else
 state.retire();
#endif
 snapshot(out,4);out.close();require(bool(out),"close");std::cout<<"{\"snapshots\":5,\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
