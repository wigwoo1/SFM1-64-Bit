#pragma once
// Test-only composition of the accepted genuine CRT lifetime probe. Include
// engine_keyvalues_reference_fixture.h first. No original machine-code arrays.
#ifndef _WIN64
struct EngineCRTReferenceFixture {
 NativePrivateWorldImageFixture& image;HMODULE kernel=nullptr;std::vector<uint8_t> before;bool running=false;
 explicit EngineCRTReferenceFixture(NativePrivateWorldImageFixture& im):image(im){
  table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1031a4e8)=uint32_t(uintptr_t(&allocatorOwner));
  const std::pair<uint32_t,const char*> apis[]={{0x1031a230,"GetLastError"},{0x1031a074,"SetLastError"},{0x1031a078,"TlsFree"},{0x1031a07c,"TlsSetValue"},{0x1031a080,"TlsGetValue"},{0x1031a084,"TlsAlloc"},{0x1031a0ec,"GetModuleHandleW"},{0x1031a228,"GetProcAddress"},{0x1031a210,"GetCurrentThreadId"},{0x1031a05c,"InitializeCriticalSectionAndSpinCount"},{0x1031a050,"DeleteCriticalSection"},{0x1031a0f4,"LeaveCriticalSection"},{0x1031a0f8,"EnterCriticalSection"},{0x1031a0dc,"InterlockedIncrement"},{0x1031a0e0,"InterlockedDecrement"}};
  kernel=GetModuleHandleA("kernel32.dll");require(kernel!=nullptr,"existing OS module");for(const auto& a:apis){auto p=GetProcAddress(kernel,a.second);require(p!=nullptr,"authenticated OS service export");*reinterpret_cast<uint32_t*>(a.first)=uint32_t(uintptr_t(p));}
  require(*reinterpret_cast<uint32_t*>(0x103fc000)==0x10001000&&*reinterpret_cast<uint32_t*>(0x103fc004)==0x10001000,"original identity callbacks");before.assign(image.base,image.base+image.size);using Init=int(__cdecl*)();require(reinterpret_cast<Init>(0x102ec9d3)()==1&&liveCount()==1,"whole original CRT initialization");running=true;
 }
 int* errorSlot(){using F=int*(__cdecl*)();return reinterpret_cast<F>(0x102e8735)();}
 std::vector<uint8_t> stop(){require(running,"live original CRT");using Shutdown=void(__cdecl*)();reinterpret_cast<Shutdown>(0x102ec6b2)();running=false;require(liveCount()==0,"whole CRT and parser allocations balanced");guards();require(*reinterpret_cast<uint32_t*>(0x10416228)==UINT32_MAX&&*reinterpret_cast<uint32_t*>(0x1041622c)==UINT32_MAX,"retired CRT indices");auto expected=before;
  const char* names[]={"FlsAlloc","FlsGetValue","FlsSetValue","FlsFree"};for(unsigned i=0;i<4;++i){auto p=GetProcAddress(kernel,names[i]);require(p&&rd<uint32_t>(image.base,0x6c0de4+i*4)==uintptr_t(p),"real FLS callback");wr<uint32_t>(expected.data(),0x6c0de4+i*4,uint32_t(uintptr_t(p)));}wr<uint32_t>(expected.data(),0x6c0df4,0x102ecb4e);
  unsigned reserved=0;for(unsigned i=0;i<36;++i){auto at=0x416af0+i*8;require(rd<uint32_t>(image.base,at+4)==rd<uint32_t>(before.data(),at+4),"original lock class");if(rd<uint32_t>(before.data(),at+4)==1){auto address=0x106c0e18+reserved*24;require(rd<uint32_t>(image.base,at)==address,"original static lock slot");wr<uint32_t>(expected.data(),at,address);std::memcpy(expected.data()+address-0x10000000,image.base+address-0x10000000,24);++reserved;}}require(reserved==14,"exact OS critical-section count");image.verify();return expected;
 }
};
#endif
