#include "classname_pool_factory_test_fixture.h"
#include "source_base_game_rules_candidate.h"
#include <new>
#include "source_rules_skill_candidate.h"
template<class T>T rd(const void*p,size_t o=0){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+o,sizeof(v));return v;}
template<class T>void wr(void*p,size_t o,T v){std::memcpy(static_cast<uint8_t*>(p)+o,&v,sizeof(v));}
constexpr size_t referenceSize=0x90c;
std::array<uint8_t,96> clockInput{};
std::ofstream output;std::vector<uint32_t> phases;
uint8_t* raw=nullptr;
uintptr_t rulesIdentity=0,nameIdentity=0,bufferIdentity=0,serviceIdentity=0;
std::array<uint8_t,96> clockBefore{};
void emit(const void*p,size_t n){output.write(static_cast<const char*>(p),std::streamsize(n));require(bool(output),"output write");}
void word(uint32_t x){emit(&x,4);}
void clockCheck(){require(clockInput==clockBefore,"borrowed clock and guards unchanged");}
uint32_t id(uintptr_t p){if(!p)return 0;require(p==rulesIdentity,"known rules identity");return 1;}
#ifndef _WIN64
unsigned exits=0;std::array<uintptr_t,51> timingTable{};Allocator timer{timingTable.data()};
void __fastcall unexpectedTiming(void*,void*){throw std::runtime_error("unverified nonempty startup callback");}
void registerExit(unsigned slot,CONTEXT&c){require(slot==0,"registration slot");const auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(p==(exits==0?0x10434260u:0x10434270u)&&exits<2,"exact destructor registration order");++exits;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void snapshot(unsigned phase){
 phases.push_back(phase);word(phase);
 auto copy=std::array<uint8_t,referenceSize>{};std::memcpy(copy.data(),raw,copy.size());auto vt=rd<uint32_t>(raw);
 require(vt==0x1049683c||vt==0x1044644c,"actual base/live or root/retired vptr");wr(copy.data(),0,vt==0x1049683c?1u:2u);require(rd<uint32_t>(raw,4)==0&&rd<uint32_t>(raw,8)==nameIdentity,"root next and borrowed ROM name");wr(copy.data(),8,1u);emit(copy.data(),copy.size());
 auto*s=reinterpret_cast<uint8_t*>(0x105e46d0);require(rd<uint32_t>(s)==serviceIdentity,"service header identity");word(1);word(rd<uint32_t>(s,4));word(rd<uint32_t>(s,8)?(require(rd<uint32_t>(s,8)==bufferIdentity,"borrowed buffer pointer"),1u):0u);word(rd<uint32_t>(s,12));
 emit(reinterpret_cast<void*>(0x105da668),84);word(id(rd<uint32_t>(reinterpret_cast<void*>(0x10636664))));
 for(uintptr_t a:{0x105b33c8u,0x105b33dcu}){auto*p=reinterpret_cast<uint8_t*>(a);auto data=rd<uint32_t>(p),cap=rd<uint32_t>(p,4),grow=rd<uint32_t>(p,8),count=rd<uint32_t>(p,12),cached=rd<uint32_t>(p,16);require(grow==0&&cached==data&&cap==4&&count<=1,"all five actual owner controls");require(live(reinterpret_cast<void*>(data))&&block(reinterpret_cast<void*>(data)).size==16,"actual retained vector extent");for(auto x:{1u,cap,grow,count,1u})word(x);for(unsigned j=0;j<cap;++j){auto x=rd<uint32_t>(reinterpret_cast<void*>(data),j*4);word(x==0xa5a5a5a5?x:id(x));}}
 word(rd<uint8_t>(reinterpret_cast<void*>(0x10638a34)));word(rd<uint32_t>(reinterpret_cast<void*>(0x10638a44)));word(rd<uint32_t>(reinterpret_cast<void*>(0x10638a48)));guards();clockCheck();
}
void resumeLeaf(unsigned slot,CONTEXT&c){require(slot<3,"leaf observation slot");require(rd<uint32_t>(reinterpret_cast<void*>(0x10636664))==rulesIdentity,"publication before actual leaves");if(slot<2){require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==bufferIdentity&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),8)==rd<uint32_t>(clockInput.data()+32,0x14),"actual preserved two caller arguments");if(slot==1)require(c.Ecx==0x105e46d0,"actual service getter return receiver");}snapshot(slot);c.EFlags|=0x10000;}
#else
constexpr uintptr_t marker=uintptr_t(-1)/255*165;
struct TypedBlock{std::unique_ptr<uintptr_t[]> bytes;size_t count;bool active=true;};
struct TypedAllocator{
 std::vector<TypedBlock> blocks;
 uintptr_t* allocate(size_t bytes){require(bytes>0&&bytes%sizeof(uintptr_t)==0,"typed extent");size_t n=bytes/sizeof(uintptr_t);auto p=std::make_unique<uintptr_t[]>(n+8);std::fill(p.get(),p.get()+n+8,uintptr_t(0xaf));std::fill(p.get()+4,p.get()+4+n,marker);auto*r=p.get()+4;require(uintptr_t(r)>UINT32_MAX,"native width vector storage");blocks.push_back({std::move(p),n,true});return r;}
 TypedBlock& find(uintptr_t*p){for(auto&b:blocks)if(b.bytes.get()+4==p){require(b.active,"live typed storage");return b;}throw std::runtime_error("typed owner");}
 void release(uintptr_t*p){auto&b=find(p);b.active=false;std::fill(p,p+b.count,uintptr_t(0xdd));}
 uintptr_t* reallocate(uintptr_t*p,size_t bytes){auto n=find(p).count;auto*r=allocate(bytes);std::copy(p,p+n,r);release(p);return r;}
 void check(){for(const auto&b:blocks){for(size_t j=0;j<4;++j)require(b.bytes[j]==0xaf&&b.bytes[4+b.count+j]==0xaf,"typed guards");if(!b.active)for(size_t j=0;j<b.count;++j)require(b.bytes[4+j]==0xdd,"retired vector poison");}}
} typed;
using Systems=SourceGameSystemGrowingMembershipCandidate<TypedAllocator>;
SourceBaseGameRulesCandidate* rules=nullptr;SourceBaseRulesContextCandidate context;
Systems* systems=nullptr;std::array<uint8_t,referenceSize-12> unusedInput{};
std::array<uint8_t,16> borrowedBuffer{};const char borrowedName[]="CGameRules";uint32_t headerIdentity=7;
void snapshot(unsigned phase){
 phases.push_back(phase);word(phase);require(rules->root.identity==rulesIdentity&&rules->root.next==0&&rules->root.name==nameIdentity,"owned root bindings");word(rules->root.stage);word(0);word(1);emit(unusedInput.data(),unusedInput.size());
 require(context.service.header==serviceIdentity,"owned borrowed header");word(1);word(context.service.reserved);word(context.service.buffer?(require(context.service.buffer==bufferIdentity,"native width buffer binding"),1u):0u);word(uint32_t(context.service.limit));emit(context.bounds.data(),84);word(id(context.currentRules));
 for(unsigned owner=0;owner<2;++owner){auto*data=owner?systems->perFrame:systems->slots;const auto cap=owner?systems->perFrameCapacity:systems->capacity;const auto count=owner?systems->perFrameCount:systems->count;require(cap==4&&count<=1&&typed.find(data).count==size_t(cap),"owned controls and extent");for(auto x:{1u,uint32_t(cap),0u,count,1u})word(x);for(int32_t j=0;j<cap;++j)word(data[j]==marker?0xa5a5a5a5:id(data[j]));}word(systems->started?1u:0u);word(0);word(id(systems->deferred));typed.check();guards();clockCheck();
}
#endif
std::ofstream skillOutput;
std::vector<int32_t> skillChanges;
#ifndef _WIN64
void observeSkill(unsigned slot,CONTEXT& c){
 require(slot==0&&c.Ecx==rulesIdentity,"actual skill callback receiver");
 auto value=int32_t(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));require(rd<int32_t>(reinterpret_cast<void*>(0x106383bc))==value,"original skill stored before callback");skillChanges.push_back(value);
 c.EFlags|=0x10000;
}
#endif
void exerciseSkill(){
 const int32_t requests[]={0,1,2,3,4,INT32_MIN,INT32_MAX,-1,1,3};
#ifndef _WIN64
 auto*vt=*reinterpret_cast<uint32_t**>(raw);
 require(vt[47]==0x10150950&&vt[48]==0x10325e30&&vt[49]==0x10150960,"real base skill virtual targets");
 auto getSkill=reinterpret_cast<int32_t(__thiscall*)(void*)>(vt[47]);
 auto setSkill=reinterpret_cast<void(__thiscall*)(void*,int32_t)>(vt[49]);
 require(getSkill(raw)==0,"genuine initial skill global");
 PrivateX86BoundaryObserverFixture observer{{0x10325e30,0,0,0},observeSkill};observer.configure(true);
#else
 SourceRulesSkillCandidate skill;
#endif
 for(auto request:requests){
#ifndef _WIN64
 setSkill(raw,request);auto value=getSkill(raw);
#else
 skill.set(request,[&](int32_t value){require(skill.get()==value,"owned skill stored before callback");skillChanges.push_back(value);});auto value=skill.get();
#endif
 const uint32_t record[]={uint32_t(request),uint32_t(value),uint32_t(skillChanges.size())};skillOutput.write(reinterpret_cast<const char*>(record),sizeof(record));
 snapshot(3);
 }
#ifndef _WIN64
 observer.configure(false);require(observer.hits==7,"exact actual changed callback count");
#endif
 require(skillChanges==std::vector<int32_t>{1,2,3,1,3,1,3},"exact change callback sequence");
 skillOutput.close();require(bool(skillOutput),"skill output close");
}
int main(int argc,char**argv){try{
 require(argc==4,"reference image or -, output, case0..15");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);unsigned selected=unsigned(std::stoul(argv[3]));require(selected<16,"case range");const int32_t limits[]={-1,0,1,32,33,34,INT32_MIN,INT32_MAX};int32_t maxClients=limits[selected%8];std::array<uint32_t,3> origin=selected/8?std::array<uint32_t,3>{0x3fa00000,0xc0200000,0x40700000}:std::array<uint32_t,3>{0,0,0};uint32_t preserved=0x5a7c9012u+selected;
 clockInput.fill(0xaf);std::fill(clockInput.begin()+32,clockInput.begin()+64,uint8_t(0xa5));wr(clockInput.data()+32,0x14,uint32_t(maxClients));clockBefore=clockInput;
 output.open(argv[2],std::ios::binary);require(bool(output),"open output");word(selected);skillOutput.open(std::string(argv[2])+".skill",std::ios::binary);require(bool(skillOutput),"open skill output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x6de6b8);image.seal();table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);wr(image.base,0x43c254,uint32_t(uintptr_t(&allocatorOwner)));
 for(unsigned i:{0xc4u/4,0x74u/4,0x78u/4,0xc8u/4})timingTable[i]=uintptr_t(&unexpectedTiming);wr(image.base,0x6de26c,uint32_t(uintptr_t(&timer)));
 require(rd<uint8_t>(image.base,0x638a34)==0&&rd<uint32_t>(image.base,0x638a44)==0&&rd<uint32_t>(image.base,0x638a48)==0,"genuine pristine startup globals");
 {PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0,0,0},registerExit};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041dc50)();reinterpret_cast<void(__cdecl*)()>(0x1041dc80)();observer.configure(false);}
 require(exits==2&&reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"two initialized owners and actual empty startup");
 require(rd<uint32_t>(image.base,0x5ec668)==0x105ec7b0&&rd<uint32_t>(image.base,0x5e46d0)==0x104e9014&&rd<uint32_t>(image.base,0x5e46d4)==0&&rd<uint32_t>(image.base,0x5e46d8)==0&&rd<uint32_t>(image.base,0x5e46dc)==0&&rd<uint32_t>(image.base,0x636664)==0,"genuine initial service and global");
 wr(image.base,0x635ca0,uint32_t(uintptr_t(clockInput.data()+32)));std::memcpy(image.base+0x6de6ac,origin.data(),12);std::memset(image.base+0x5da668,0xa5,84);wr(image.base,0x5da6ac,preserved);
 raw=allocate(referenceSize);std::memset(raw,0,referenceSize);rulesIdentity=uintptr_t(raw);nameIdentity=0x10496a70;bufferIdentity=0x105ec7b0;serviceIdentity=0x104e9014;require(std::strcmp(reinterpret_cast<char*>(nameIdentity),"CGameRules")==0,"actual borrowed ROM name");const std::vector<uint8_t> before(image.base,image.base+image.size);
 {PrivateX86BoundaryObserverFixture observer{{0x10272f50,0x10272f60,0x102321d0,0},resumeLeaf};observer.configure(true);auto*r=reinterpret_cast<void*(__thiscall*)(void*)>(0x10150b60)(raw);observer.configure(false);require(r==raw,"whole base constructor returns actual this");}
 snapshot(3);exerciseSkill();reinterpret_cast<void(__thiscall*)(void*)>(0x101508f0)(raw);snapshot(4);
 auto expected=before;wr(expected.data(),0x6383bc,3u);std::memcpy(expected.data()+0x5b33c8,image.base+0x5b33c8,40);wr(expected.data(),0x5e46d8,uint32_t(bufferIdentity));wr(expected.data(),0x5e46dc,uint32_t(std::min(maxClients,33)));for(unsigned i=0;i<9;++i)wr(expected.data(),0x5da668+i*4,origin[i%3]);for(unsigned i:{9u,10u,11u,18u,20u})wr(expected.data(),0x5da668+i*4,UINT32_MAX);for(unsigned i:{12u,13u,15u,16u,19u})wr(expected.data(),0x5da668+i*4,0u);wr(expected.data(),0x5da6a0,0x7f7fffffu);
 require(std::memcmp(image.base,expected.data(),image.size)==0,"whole image after constructor and base retirement");
 reinterpret_cast<void(__cdecl*)()>(0x10434260)();reinterpret_cast<void(__cdecl*)()>(0x10434270)();for(unsigned off:{0x5b33c8u,0x5b33dcu}){auto*p=image.base+off;require(rd<uint32_t>(p)==0&&rd<uint32_t>(p,4)==0&&rd<uint32_t>(p,8)==0&&rd<uint32_t>(p,12)==0&&rd<uint32_t>(p,16)==0,"all retired owner fields");std::memset(expected.data()+off,0,20);}require(std::memcmp(image.base,expected.data(),image.size)==0,"whole image after collection retirement");release(raw);require(liveCount()==0,"balanced retained allocations");guards();image.verify();
#else
 require(std::string(argv[1])=="-","owned run accepts no original runtime");raw=allocate(sizeof(SourceBaseGameRulesCandidate));rules=new(raw) SourceBaseGameRulesCandidate;rulesIdentity=uintptr_t(rules);nameIdentity=uintptr_t(borrowedName);bufferIdentity=uintptr_t(borrowedBuffer.data());serviceIdentity=uintptr_t(&headerIdentity);for(auto x:{rulesIdentity,nameIdentity,bufferIdentity,serviceIdentity,uintptr_t(&context),uintptr_t(clockInput.data())})require(x>UINT32_MAX,"native64 borrowed/owned identities");
 Systems owner(typed);systems=&owner;SourceRootGameSystemCandidate unused;owner.start([&](uintptr_t p)->SourceRootGameSystemCandidate&{require(p==0,"unexpected deferred root");return unused;},[](unsigned phase){require(phase==UINT32_MAX,"unexpected startup callback");});context.service.header=serviceIdentity;context.bounds.fill(0xa5a5a5a5);context.bounds[17]=preserved;
 rules->construct(owner,context,rulesIdentity,nameIdentity,bufferIdentity,maxClients,origin,[](unsigned phase){snapshot(phase);});snapshot(3);exerciseSkill();rules->destroy(owner,context);snapshot(4);owner.clearStorage();typed.check();for(const auto&b:typed.blocks)require(!b.active,"all vector owners retired");rules->~SourceBaseGameRulesCandidate();release(raw);require(liveCount()==0,"owned retained allocation balanced");guards();require(std::string(borrowedName)=="CGameRules"&&borrowedBuffer==std::array<uint8_t,16>{}&&headerIdentity==7,"borrowed input values unchanged");
#endif
 clockCheck();std::vector<uint32_t> want{0,1,2,3};want.insert(want.end(),10,3);want.push_back(4);require(phases==want,"exact leaf/constructor/skill/destructor history");output.close();require(bool(output),"close output");std::cout<<"{\"cases\":1,\"snapshots\":15,\"passed\":true}\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
