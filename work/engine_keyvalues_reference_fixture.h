#pragma once
// Shared test services promoted from the verified node-lifetime probe.
// The frozen checkpoint probe stays unchanged; no original machine code here.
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
