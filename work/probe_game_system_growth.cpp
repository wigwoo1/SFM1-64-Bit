#include "classname_pool_factory_test_fixture.h"
#include "source_game_system_growth_candidate.h"
template<class T>T get(const uint8_t* p,size_t n){T v;std::memcpy(&v,p+n,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t n,T v){std::memcpy(p+n,&v,sizeof(v));}
constexpr unsigned maximum=17;unsigned total=0;
std::array<std::array<uint8_t,80>,maximum> objects{};
std::array<std::string,maximum> nameText;std::array<const char*,maximum> names{};
std::vector<uint32_t> timing;
uint8_t* objectAt(size_t i){return objects[i].data()+32;}
uint32_t token(uintptr_t p){if(!p)return 0;for(unsigned i=0;i<total;++i)if(p==uintptr_t(objectAt(i)))return i+1;throw std::runtime_error("unknown system identity");}
#ifndef _WIN64
unsigned exits=0;
void setup(unsigned slot,CONTEXT& c){require(slot==0,"setup slot");auto p=*reinterpret_cast<uint32_t*>(c.Esp+4);require(p==0x10434260||p==0x10434270,"actual collection destructor registration");++exits;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
std::array<uintptr_t,51> timerTable{};Allocator timer{timerTable.data()};
void __fastcall t0(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(0);}
void __fastcall t1(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(1);}
void __fastcall t2(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(2);}
void __fastcall t3(void* self,void*){require(self==&timer,"timing receiver");timing.push_back(3);}
#else
constexpr uintptr_t marker=uintptr_t(-1)/255*165;
struct TypedBlock{std::unique_ptr<uintptr_t[]> data;size_t count;bool active=true;};
struct TypedAllocator{
 std::vector<TypedBlock> entries;
 uintptr_t* allocate(size_t bytes){size_t n=bytes/sizeof(uintptr_t);require(n>0&&bytes==n*sizeof(uintptr_t),"typed extent");auto p=std::make_unique<uintptr_t[]>(n+8);std::fill(p.get(),p.get()+n+8,uintptr_t(0xaf));std::fill(p.get()+4,p.get()+4+n,marker);auto* result=p.get()+4;entries.push_back({std::move(p),n,true});return result;}
 TypedBlock& find(uintptr_t* p){for(auto& b:entries)if(b.data.get()+4==p){require(b.active,"typed live storage");return b;}throw std::runtime_error("typed allocation identity");}
 void release(uintptr_t* p){auto& b=find(p);b.active=false;std::fill(p,p+b.count,uintptr_t(0xdd));}
 uintptr_t* reallocate(uintptr_t* p,size_t bytes){auto n=find(p).count;auto* result=allocate(bytes);std::copy(p,p+n,result);release(p);return result;}
 void check(){for(auto& b:entries){for(size_t i=0;i<4;++i)require(b.data[i]==0xaf&&b.data[i+4+b.count]==0xaf,"typed guards");if(!b.active)for(size_t i=0;i<b.count;++i)require(b.data[4+i]==0xdd,"typed retired storage");}}
} typed;
std::unique_ptr<SourceGameSystemGrowingMembershipCandidate<TypedAllocator>> owned;
std::array<SourceRootGameSystemCandidate,maximum> logical;
#endif
void snapshot(std::ofstream& out){std::vector<uint32_t> wire;
 auto emit=[&](uintptr_t value){wire.push_back(value==uintptr_t(-1)/255*165||value==0xa5a5a5a5?0xa5a5a5a5:token(value));};
#ifndef _WIN64
 auto* a=reinterpret_cast<const uint8_t*>(0x105b33c8);auto* b=reinterpret_cast<const uint8_t*>(0x105b33dc);
 require(get<uint32_t>(a,8)==0&&get<uint32_t>(b,8)==0&&get<uint32_t>(a,16)==get<uint32_t>(a,0)&&get<uint32_t>(b,16)==get<uint32_t>(b,0),"actual collection bindings");
 wire={get<uint32_t>(a,12),get<uint32_t>(a,4),get<uint32_t>(b,12),get<uint32_t>(b,4),*reinterpret_cast<uint8_t*>(0x10638a34),token(*reinterpret_cast<uint32_t*>(0x10638a48))};
 require(*reinterpret_cast<uint32_t*>(0x10638a44)==0,"other deferred head");
 for(auto* owner:{a,b}){auto* data=reinterpret_cast<const uint32_t*>(get<uint32_t>(owner,0));require(live(data)&&block(const_cast<uint32_t*>(data)).size==get<uint32_t>(owner,4)*4,"actual retained vector extent");for(unsigned j=0;j<get<uint32_t>(owner,4);++j)emit(data[j]);}
 for(unsigned i=0;i<total;++i){auto* p=objectAt(i);auto v=get<uint32_t>(p,0);wire.push_back(v==0x1049cc34?1:v==0x1044644c?2:v==0xa5a5a5a5?0:99);emit(get<uint32_t>(p,4));wire.push_back(get<uint32_t>(p,8)==uintptr_t(names[i])?i+1:get<uint32_t>(p,8)==0xa5a5a5a5?0:99);require(get<uint32_t>(p,12)==0xa5a5a5a5,"object tail");}
#else
 auto& m=*owned;wire={m.count,uint32_t(m.capacity),m.perFrameCount,uint32_t(m.perFrameCapacity),m.started?1u:0u,token(m.deferred)};
 require(uintptr_t(m.slots)>UINT32_MAX&&uintptr_t(m.perFrame)>UINT32_MAX,"native64 retained pointer vectors");
 for(auto x:{std::pair<uintptr_t*,int32_t>{m.slots,m.capacity},{m.perFrame,m.perFrameCapacity}})for(int32_t j=0;j<x.second;++j)emit(x.first[j]);
 for(unsigned i=0;i<total;++i){wire.push_back(logical[i].stage);emit(logical[i].next);wire.push_back(logical[i].name==uintptr_t(names[i])?i+1:0);}typed.check();
#endif
 const uint32_t length=uint32_t(wire.size());out.write(reinterpret_cast<const char*>(&length),4);out.write(reinterpret_cast<const char*>(wire.data()),std::streamsize(wire.size()*4));const uint32_t events=uint32_t(timing.size());out.write(reinterpret_cast<const char*>(&events),4);out.write(reinterpret_cast<const char*>(timing.data()),std::streamsize(timing.size()*4));require(bool(out),"snapshot");guards();
}
int main(int argc,char** argv){try{
 require(argc==4,"server or -, output, scenario0..17");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x638a4c);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));timerTable[0xc4/4]=uintptr_t(&t0);timerTable[0x74/4]=uintptr_t(&t1);timerTable[0x78/4]=uintptr_t(&t2);timerTable[0xc8/4]=uintptr_t(&t3);*reinterpret_cast<uint32_t*>(0x106de26c)=uint32_t(uintptr_t(&timer));
 PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0,0,0},setup};
#else
 require(uintptr_t(objectAt(0))>UINT32_MAX,"native64 root storage above4GiB");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");const unsigned selected=unsigned(std::stoul(argv[3]));require(selected<18,"scenario range");unsigned cases=0;total=std::array<unsigned,3>{5,9,17}[selected/6];for(unsigned i=0;i<total;++i){nameText[i]="system-"+std::to_string(i);names[i]=nameText[i].c_str();}
 const unsigned immediate=(selected/3)%2,policy=selected%3;std::vector<unsigned> removal;std::vector<unsigned> remain;for(unsigned i=0;i<total;++i)remain.push_back(i);while(!remain.empty()){size_t at=policy==0?0:policy==1?remain.size()-1:remain.size()/2;removal.push_back(remain[at]);remain.erase(remain.begin()+at);}
 timing.clear();for(auto& o:objects)o.fill(0xa5);
#ifndef _WIN64
 *reinterpret_cast<uint8_t*>(0x10638a34)=0;*reinterpret_cast<uint32_t*>(0x10638a44)=0;*reinterpret_cast<uint32_t*>(0x10638a48)=0;observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041dc50)();reinterpret_cast<void(__cdecl*)()>(0x1041dc80)();observer.configure(false);
 if(immediate)require(reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"actual empty startup");
#else
 owned=std::make_unique<SourceGameSystemGrowingMembershipCandidate<TypedAllocator>>(typed);for(auto& s:logical){s={};s.next=0xa5a5a5a5;}if(immediate)owned->start([](uintptr_t p)->SourceRootGameSystemCandidate&{require(token(p)>0,"live deferred identity");return logical[token(p)-1];},[](unsigned p){timing.push_back(p);});
#endif
 const std::array<uint32_t,3> header{total,immediate,policy};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
 for(unsigned i=0;i<total;++i){
#ifndef _WIN64
 require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101639f0)(objectAt(i),names[i])==objectAt(i),"actual root constructor");
#else
 owned->construct(logical[i],uintptr_t(objectAt(i)),uintptr_t(names[i]));
#endif
 snapshot(out);}
 snapshot(out);
#ifndef _WIN64
 if(!immediate)require(reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"actual deferred drain");const std::vector<uint8_t> before(image.base,image.base+image.size);
#else
 if(!immediate)owned->start([](uintptr_t p)->SourceRootGameSystemCandidate&{return logical[token(p)-1];},[](unsigned p){timing.push_back(p);});
#endif
 snapshot(out);
 for(unsigned i:removal){
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x10163640)(objectAt(i));
#else
 owned->retire(logical[i]);
#endif
 snapshot(out);}
#ifndef _WIN64
 auto expected=before;std::memcpy(expected.data()+0x5b33c8,reinterpret_cast<const void*>(0x105b33c8),40);require(std::memcmp(image.base,expected.data(),image.size)==0,"root retirement changed unrelated image state");reinterpret_cast<void(__cdecl*)()>(0x10434260)();reinterpret_cast<void(__cdecl*)()>(0x10434270)();
#else
 owned->clearStorage();typed.check();for(auto& b:typed.entries)require(!b.active,"typed balanced");
#endif
 for(const auto& o:objects)for(size_t j=0;j<o.size();++j)if(j<32||j>=44)require(o[j]==0xa5,"root object/neighbor guard");require(liveCount()==0,"collection provider balanced");++cases;
 out.close();require(bool(out),"close");
#ifndef _WIN64
 image.verify();require(exits==2,"two actual registrations per case");
#endif
 std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
