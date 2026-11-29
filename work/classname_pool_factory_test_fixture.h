#pragma once
// Exact accepted classname-pool pre-main fixture; allocator services only.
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
