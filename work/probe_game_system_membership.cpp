#include "classname_pool_factory_test_fixture.h"
#include "source_game_system_membership_candidate.h"
template<class T>T get(const uint8_t* p,size_t n){T v;std::memcpy(&v,p+n,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t n,T v){std::memcpy(p+n,&v,sizeof(v));}
std::array<std::array<uint8_t,80>,3> objects{};
std::array<const char*,3> names{"alpha","beta","gamma"};
std::vector<uint32_t> timing;
uint8_t* objectAt(size_t i){return objects[i].data()+32;}
uint32_t token(uintptr_t p){if(!p)return 0;for(unsigned i=0;i<3;++i)if(p==uintptr_t(objectAt(i)))return i+1;throw std::runtime_error("unknown system identity");}
#ifndef _WIN64
unsigned exits=0;
void setup(unsigned slot,CONTEXT& c){require(slot==0,"setup slot");auto p=*reinterpret_cast<uint32_t*>(c.Esp+4);require(p==0x10434260||p==0x10434270,"actual collection destructor registration");++exits;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
std::array<uintptr_t,51> timerTable{};Allocator timer{timerTable.data()};
void __fastcall t0(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(0);}
void __fastcall t1(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(1);}
void __fastcall t2(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(2);}
void __fastcall t3(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(3);}
#else
SourceGameSystemMembershipCandidate membership;
std::array<SourceRootGameSystemCandidate,3> logical;
#endif
void snapshot(std::ofstream& out){std::array<uint32_t,28> wire{};
#ifndef _WIN64
 auto* a=reinterpret_cast<const uint8_t*>(0x105b33c8);auto* b=reinterpret_cast<const uint8_t*>(0x105b33dc);
 require(get<uint32_t>(a,4)==4&&get<uint32_t>(a,8)==0&&get<uint32_t>(a,16)==get<uint32_t>(a,0),"real primary collection layout");require(get<uint32_t>(b,4)==4&&get<uint32_t>(b,8)==0&&get<uint32_t>(b,16)==get<uint32_t>(b,0),"real per-frame collection");
 wire[20]=get<uint32_t>(b,12);wire[0]=get<uint32_t>(a,12);wire[1]=*reinterpret_cast<uint8_t*>(0x10638a34);wire[2]=token(*reinterpret_cast<uint32_t*>(0x10638a48));require(*reinterpret_cast<uint32_t*>(0x10638a44)==0,"unrelated deferred head");
 for(unsigned j=0;j<4;++j){const auto value=reinterpret_cast<const uint32_t*>(get<uint32_t>(a,0))[j];wire[3+j]=value==0xa5a5a5a5?0xa5a5a5a5:token(value);const auto other=reinterpret_cast<const uint32_t*>(get<uint32_t>(b,0))[j];wire[21+j]=other==0xa5a5a5a5?0xa5a5a5a5:token(other);}
 for(unsigned i=0;i<3;++i){const auto* p=objectAt(i);const auto v=get<uint32_t>(p,0);wire[7+4*i]=v==0x1049cc34?1:v==0x1044644c?2:0;require(wire[7+4*i]!=0,"authenticated complete root vtable transition");wire[8+4*i]=get<uint32_t>(p,4)==0xa5a5a5a5?0xa5a5a5a5:token(get<uint32_t>(p,4));wire[9+4*i]=get<uint32_t>(p,8)==uintptr_t(names[i])?i+1:0;wire[10+4*i]=get<uint32_t>(p,12);}
#else
 wire[20]=membership.perFrameCount;for(unsigned j=0;j<4;++j)wire[21+j]=membership.perFrame[j]==0xa5a5a5a5?0xa5a5a5a5:token(membership.perFrame[j]);wire[0]=membership.count;wire[1]=membership.started;wire[2]=token(membership.deferred);
 for(unsigned j=0;j<4;++j)wire[3+j]=membership.slots[j]==0xa5a5a5a5?0xa5a5a5a5:token(membership.slots[j]);
 for(unsigned i=0;i<3;++i){const auto& s=logical[i];wire[7+4*i]=s.stage;wire[8+4*i]=s.next==0xa5a5a5a5?0xa5a5a5a5:token(s.next);wire[9+4*i]=s.name==uintptr_t(names[i])?i+1:0;wire[10+4*i]=0xa5a5a5a5;}
#endif
 wire[19]=uint32_t(timing.size());out.write(reinterpret_cast<const char*>(wire.data()),sizeof(wire));out.write(reinterpret_cast<const char*>(timing.data()),std::streamsize(timing.size()*4));require(bool(out),"snapshot output");guards();
}
int main(int argc,char** argv){try{
 require(argc==4,"server or -, output, scenario0..11");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x638a4c);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));timerTable[0xc4/4]=uintptr_t(&t0);timerTable[0x74/4]=uintptr_t(&t1);timerTable[0x78/4]=uintptr_t(&t2);timerTable[0xc8/4]=uintptr_t(&t3);*reinterpret_cast<uint32_t*>(0x106de26c)=uint32_t(uintptr_t(&timer));
 PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0,0,0},setup};
#else
 require(uintptr_t(objectAt(0))>UINT32_MAX,"native64 root storage above4GiB");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");const unsigned selected=unsigned(std::stoul(argv[3]));require(selected<12,"scenario range");unsigned ordinal=0,cases=0;std::array<unsigned,3> removal{0,1,2};
 do{for(unsigned immediate=0;immediate<2;++immediate){if(ordinal++!=selected)continue;timing.clear();for(auto& o:objects)o.fill(0xa5);
#ifndef _WIN64
 *reinterpret_cast<uint8_t*>(0x10638a34)=0;*reinterpret_cast<uint32_t*>(0x10638a44)=0;*reinterpret_cast<uint32_t*>(0x10638a48)=0;observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041dc50)();reinterpret_cast<void(__cdecl*)()>(0x1041dc80)();observer.configure(false);
 if(immediate)require(reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"actual empty startup");
#else
 membership={};membership.slots.fill(0xa5a5a5a5);for(auto& s:logical){s={};s.next=0xa5a5a5a5;}
 membership.slots.fill(0xa5a5a5a5);membership.perFrame.fill(0xa5a5a5a5);if(immediate)membership.start([](uintptr_t)->SourceRootGameSystemCandidate&{throw std::runtime_error("unexpected lookup");},[](unsigned p){timing.push_back(p);});
#endif
 const std::array<uint32_t,4> header{immediate,removal[0],removal[1],removal[2]};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
 for(unsigned i=0;i<3;++i){
#ifndef _WIN64
 require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101639f0)(objectAt(i),names[i])==objectAt(i),"actual root constructor");
#else
 membership.construct(logical[i],uintptr_t(objectAt(i)),uintptr_t(names[i]));
#endif
 }
 snapshot(out);
#ifndef _WIN64
 if(!immediate)require(reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"actual deferred drain");const std::vector<uint8_t> before(image.base,image.base+image.size);
#else
 if(!immediate)membership.start([](uintptr_t p)->SourceRootGameSystemCandidate&{return logical[token(p)-1];},[](unsigned p){timing.push_back(p);});
#endif
 snapshot(out);
 for(unsigned i:removal){
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x10163640)(objectAt(i));
#else
 membership.retire(logical[i]);
#endif
 snapshot(out);}
#ifndef _WIN64
 auto expected=before;std::memcpy(expected.data()+0x5b33c8,reinterpret_cast<const void*>(0x105b33c8),40);require(std::memcmp(image.base,expected.data(),image.size)==0,"root retirement changed unrelated image state");reinterpret_cast<void(__cdecl*)()>(0x10434260)();reinterpret_cast<void(__cdecl*)()>(0x10434270)();
#endif
 for(const auto& o:objects)for(size_t j=0;j<o.size();++j)if(j<32||j>=44)require(o[j]==0xa5,"root object/neighbor guard");require(liveCount()==0,"collection provider balanced");++cases;
 }}while(std::next_permutation(removal.begin(),removal.end()));out.close();require(bool(out),"close");
#ifndef _WIN64
 image.verify();require(exits==2,"two actual registrations per case");
#endif
 std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
