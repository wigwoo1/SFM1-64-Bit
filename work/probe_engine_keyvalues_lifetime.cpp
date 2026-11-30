#include "classname_pool_factory_test_fixture.h"
#include "source_material_patch_policy_candidate.h"

template<class T>T rd(const void* p,size_t off){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+off,sizeof(v));return v;}
template<class T>void wr(void* p,size_t off,T v){std::memcpy(static_cast<uint8_t*>(p)+off,&v,sizeof(v));}
template<class T>void emit(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
void text(std::ostream& out,const std::string& s){emit(out,uint32_t(s.size()));out.write(s.data(),s.size());}
unsigned snapshots=0;uint8_t poison=0xa5;
#ifndef _WIN64
struct Symbol {std::string name;uint32_t ci,cs;};std::vector<Symbol> symbols;
void* realSystem=nullptr;uintptr_t* realTable=nullptr;std::array<uintptr_t,10> kvTable{};
struct KVProxy{uintptr_t* table;};KVProxy kvProxy{kvTable.data()};
void* __cdecl keyValuesSystem(){return &kvProxy;}
void* __fastcall kvAllocate(void* self,void*,uint32_t n){require(self==&kvProxy&&n==36,"KeyValues node allocation contract");auto* p=allocate(n);std::memset(p,poison,n);return p;}
void __fastcall kvFree(void* self,void*,void* p){require(self==&kvProxy,"KeyValues node free owner");release(p);}
uint32_t __fastcall ciSymbol(void* self,void*,const char* name,bool create){require(self==&kvProxy,"CI symbol receiver");using F=uint32_t(__thiscall*)(void*,const char*,bool);return reinterpret_cast<F>(realTable[3])(realSystem,name,create);}
const char* __fastcall csName(void* self,void*,uint32_t symbol){require(self==&kvProxy,"name symbol receiver");using F=const char*(__thiscall*)(void*,uint32_t);return reinterpret_cast<F>(realTable[4])(realSystem,symbol);}
uint32_t __fastcall combinedSymbol(void* self,void*,uint32_t* ci,const char* name,bool create){require(self==&kvProxy&&create,"combined symbol receiver");using F=uint32_t(__thiscall*)(void*,uint32_t*,const char*,bool);auto cs=reinterpret_cast<F>(realTable[9])(realSystem,ci,name,create);symbols.push_back({name,*ci,cs});return cs;}
void __fastcall unsupported(void*,void*){throw std::runtime_error("unexpected KeyValues service slot");}
struct Providers {
 HMODULE tier=nullptr,standard=nullptr;std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 explicit Providers(const char* dir){require(SetDllDirectoryA(dir)!=0,"private DLL directory");std::string d=dir;tier=LoadLibraryExA((d+"\\tier0.dll").c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);standard=LoadLibraryExA((d+"\\vstdlib.dll").c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(tier&&standard,"normal private provider initialization");using Getter=void*(__cdecl*)();auto f=reinterpret_cast<Getter>(GetProcAddress(standard,"KeyValuesSystem"));require(f!=nullptr,"real KeyValuesSystem export");realSystem=f();require(realSystem!=nullptr,"real symbol system");realTable=*static_cast<uintptr_t**>(realSystem);for(auto m:{tier,standard}){auto* b=reinterpret_cast<const uint8_t*>(m);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({b+s.VirtualAddress,std::vector<uint8_t>(b+s.VirtualAddress,b+s.VirtualAddress+s.Misc.VirtualSize)});}}}
 void verify(){for(const auto& p:code)require(std::memcmp(p.first,p.second.data(),p.second.size())==0,"provider executable bytes changed");}
 ~Providers(){if(standard)FreeLibrary(standard);if(tier)FreeLibrary(tier);SetDllDirectoryA(nullptr);}
};
using Node=void*;
Node make(const char* name){using A=void*(__cdecl*)(uint32_t);using C=void*(__thiscall*)(void*,const char*);return reinterpret_cast<C>(0x10252950)(reinterpret_cast<A>(0x10252880)(36),name);}
Node find(Node p,const char* name,bool create){using F=void*(__thiscall*)(void*,const char*,bool);return reinterpret_cast<F>(0x102531f0)(p,name,create);}
void set(Node p,const char* name,uint32_t value){using F=void(__thiscall*)(void*,const char*,uint32_t);reinterpret_cast<F>(0x102537a0)(p,name,value);}
void append(Node p,Node child){using F=void(__thiscall*)(void*,void*);reinterpret_cast<F>(0x10253370)(p,child);}
std::string name(Node p){using F=const char*(__thiscall*)(void*);return reinterpret_cast<F>(0x102523a0)(p);}
Node child(Node p){return reinterpret_cast<Node>(uintptr_t(rd<uint32_t>(p,24)));}
Node peer(Node p){return reinterpret_cast<Node>(uintptr_t(rd<uint32_t>(p,20)));}
void dispose(Node p){using F=void(__thiscall*)(void*);reinterpret_cast<F>(0x10253a70)(p);}
#else
using Node=SourceMaterialPatchNodeCandidate*;
struct OwnedGuarded {std::array<uint64_t,4> before;SourceMaterialPatchNodeCandidate node;std::array<uint64_t,4> after;};
std::unique_ptr<OwnedGuarded> owned;
Node make(const char* n){owned=std::make_unique<OwnedGuarded>();owned->before.fill(0xf1e2d3c4b5a69788ull);owned->after.fill(0xf1e2d3c4b5a69788ull);owned->node.key=n;return &owned->node;}
Node find(Node p,const char* n,bool create){if(!p)return nullptr;return sourceMaterialPatchFindCandidate(*p,n?n:"",create);}
void set(Node p,const char* n,uint32_t value){auto* q=find(p,n,true);if(q){q->kind=2;q->bits=value;}}
void verifyOwned(){require(owned!=nullptr,"owned root lifetime");for(auto v:owned->before)require(v==0xf1e2d3c4b5a69788ull,"owned root prefix");for(auto v:owned->after)require(v==0xf1e2d3c4b5a69788ull,"owned root suffix");}
#endif
void snapshot(std::ostream& out,Node root,unsigned scenario,unsigned step){
 emit(out,uint32_t(scenario));emit(out,uint32_t(step));std::vector<Node> nodes;
#ifndef _WIN64
 auto visit=[&](auto&& self,Node p)->void{require(p&&live(p),"live reference node");require(std::find(nodes.begin(),nodes.end(),p)==nodes.end(),"reference cycle/alias");nodes.push_back(p);for(auto c=child(p);c;c=peer(c))self(self,c);};visit(visit,root);require(nodes.size()==liveCount(),"all nodes reachable");
 auto index=[&](Node p){if(!p)return uint32_t(0);auto it=std::find(nodes.begin(),nodes.end(),p);require(it!=nodes.end(),"reference link target");return uint32_t(it-nodes.begin()+1);};
#else
 verifyOwned();auto visit=[&](auto&& self,Node p)->void{require(uintptr_t(p)>UINT32_MAX,"typed owned node above4GiB");nodes.push_back(p);for(auto& c:p->children)self(self,&c);};visit(visit,root);
#endif
 emit(out,uint32_t(nodes.size()));for(auto p:nodes){std::array<uint8_t,36> wire{};
#ifndef _WIN64
 const auto n=name(p);auto it=std::find_if(symbols.begin(),symbols.end(),[&](const Symbol& s){return s.name==n&&(rd<uint32_t>(p,0)&0xffffff)==s.ci&&p!=nullptr;});require(it!=symbols.end(),"real symbols establish name/CI binding");require(rd<uint8_t>(p,3)==uint8_t(it->cs)&&rd<uint16_t>(p,18)==uint16_t(it->cs>>8),"packed case-sensitive symbol binding");std::memcpy(wire.data(),p,wire.size());wr<uint32_t>(wire.data(),0,0);wr<uint16_t>(wire.data(),18,0);wr<uint32_t>(wire.data(),20,index(peer(p)));wr<uint32_t>(wire.data(),24,index(child(p)));
#else
 const auto& n=p->key;wr<uint32_t>(wire.data(),12,p->bits);wire[16]=uint8_t(p->kind);wr<uint32_t>(wire.data(),32,uint32_t(poison)*0x01010101u);auto index=[&](Node q){return uint32_t(std::find(nodes.begin(),nodes.end(),q)-nodes.begin()+1);};if(!p->children.empty())wr<uint32_t>(wire.data(),24,index(&p->children[0]));for(auto parent:nodes)for(size_t i=0;i+1<parent->children.size();++i)if(&parent->children[i]==p)wr<uint32_t>(wire.data(),20,index(&parent->children[i+1]));
#endif
 text(out,n);out.write(reinterpret_cast<const char*>(wire.data()),wire.size());}
 guards();require(bool(out),"snapshot output");++snapshots;
}
int main(int argc,char** argv){try{require(argc==4,"engine/private providers/output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1031a6a0)=uint32_t(uintptr_t(&keyValuesSystem));*reinterpret_cast<uint32_t*>(0x1031a4e8)=uint32_t(uintptr_t(&allocatorOwner));const std::vector<uint8_t> before(image.base,image.base+image.size);
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output stream");for(unsigned scenario=0;scenario<4;++scenario){poison=scenario&1?0:0xa5;Node root=make(scenario<2?"Root":"root");snapshot(out,root,scenario,0);
 set(root,"Alpha",7);snapshot(out,root,scenario,1);set(root,"alpha",9);snapshot(out,root,scenario,2);set(root,"Beta",0x80000000u);snapshot(out,root,scenario,3);
 auto group=find(root,"Group",true);snapshot(out,root,scenario,4);set(group,"Leaf",0x7fffffffu);snapshot(out,root,scenario,5);set(group,nullptr,0xfffffffeu);snapshot(out,root,scenario,6);set(group,"Other",22);snapshot(out,root,scenario,7);
#ifndef _WIN64
 auto duplicate=make("ALPHA");set(duplicate,nullptr,5);append(root,duplicate);
#else
 SourceMaterialPatchNodeCandidate duplicate;duplicate.key="ALPHA";duplicate.kind=2;duplicate.bits=5;root->children.push_back(std::move(duplicate));
#endif
 snapshot(out,root,scenario,8);require(find(root,"Missing",false)==nullptr,"missing lookup");snapshot(out,root,scenario,9);set(root,"Group/Leaf",123);snapshot(out,root,scenario,10);set(root,nullptr,100);snapshot(out,root,scenario,11);require(find(nullptr,"Anything",false)==nullptr,"null receiver");snapshot(out,root,scenario,12);
#ifndef _WIN64
 dispose(root);require(liveCount()==0,"whole node cleanup balanced");
#else
 verifyOwned();owned.reset();
#endif
 guards();emit(out,uint32_t(scenario));emit(out,uint32_t(13));emit(out,uint32_t(0));++snapshots;}
#ifndef _WIN64
 image.verify();providers.verify();require(std::memcmp(image.base,before.data(),image.size)==0,"unrelated engine state changed");require(blocks.size()==28,"actual node allocation count");
#endif
 out.close();require(bool(out),"output close");std::cout<<"{\"snapshots\":"<<snapshots<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
