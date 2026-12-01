#pragma once
// TEST ONLY accepted CRT lifetime with one observed strtok continuation word.
// That borrowed historical stack identity is compared, never dereferenced after
// the original helper returns. All other thread bytes retain their frozen check.
#ifndef _WIN64
struct MiddleRulesCRTTestFixture {
 RelocatedPrivateServerTestFixture& server;std::vector<uint8_t> before;
 size_t priorLive=0;void* thread=nullptr;bool running=false;uint32_t tokenizerContinuation=0;
 explicit MiddleRulesCRTTestFixture(RelocatedPrivateServerTestFixture& owner):server(owner){
  const std::pair<uint32_t,const char*> apis[]={{0x1043c0c8,"GetLastError"},{0x1043c084,"SetLastError"},{0x1043c088,"TlsFree"},{0x1043c08c,"TlsSetValue"},{0x1043c090,"TlsGetValue"},{0x1043c094,"TlsAlloc"},{0x1043c0a8,"GetModuleHandleW"},{0x1043c114,"GetProcAddress"},{0x1043c120,"GetCurrentThreadId"},{0x1043c068,"InitializeCriticalSectionAndSpinCount"},{0x1043c05c,"DeleteCriticalSection"},{0x1043c09c,"LeaveCriticalSection"},{0x1043c0a0,"EnterCriticalSection"},{0x1043c0bc,"InterlockedIncrement"},{0x1043c0c0,"InterlockedDecrement"}};
  auto kernel=GetModuleHandleA("kernel32.dll");require(kernel!=nullptr,"actual OS module");
  for(const auto& api:apis){auto p=GetProcAddress(kernel,api.second);require(p!=nullptr,"actual server CRT OS export");bind(api.first,uint32_t(uintptr_t(p)));}
  bind(0x1043c254,uint32_t(uintptr_t(&allocatorOwner)));
  require(rd<uint32_t>(server.at(0x1057c000),0)==uintptr_t(server.at(0x10001000))&&rd<uint32_t>(server.at(0x1057c004),0)==uintptr_t(server.at(0x10001000)),"genuine relocated CRT pointer identity hooks");
  require(rd<uint32_t>(server.at(0x105f98c4),0)==UINT32_MAX&&rd<uint32_t>(server.at(0x105f98c8),0)==UINT32_MAX,"genuine server CRT untouched key sentinels");
  before.assign(server.base,server.base+server.size);priorLive=liveCount();
  require(reinterpret_cast<int(__cdecl*)()>(server.at(0x103f738b))()==1&&liveCount()==priorLive+1,"whole original server CRT initialization");running=true;
  thread=reinterpret_cast<void*(__cdecl*)()>(server.at(0x103f715b))();checkThread();require(thread!=reinterpret_cast<void*(__cdecl*)()>(0x102ec7a3)()&&rd<uint32_t>(server.at(0x105f98c4),0)!=rd<uint32_t>(reinterpret_cast<void*>(0x10416228),0)&&rd<uint32_t>(server.at(0x105f98c8),0)!=rd<uint32_t>(reinterpret_cast<void*>(0x1041622c),0),"separate engine/server thread records andFLS/TLSkeys");
 }
 void bind(uint32_t preferred,uint32_t value){
  auto* p=server.at(preferred);MEMORY_BASIC_INFORMATION info{};require(VirtualQuery(p,&info,sizeof(info))==sizeof(info)&&!(info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)),"explicit data import binding cannot patch executable pages");
  DWORD old=0;require(VirtualProtect(p,4,PAGE_READWRITE,&old)!=0,"temporarily writable data import");wr<uint32_t>(p,0,value);DWORD ignored=0;require(VirtualProtect(p,4,old,&ignored)!=0,"restore data import protection");
 }
 void checkThread()const{
  require(thread&&live(thread)&&block(thread).size==532,"separate real server CRT thread owner");std::array<uint8_t,532> expected{};
  for(const auto& p:std::array<std::pair<size_t,uint32_t>,8>{{{0,GetCurrentThreadId()},{4,UINT32_MAX},{8,0},{0x14,1},{0x5c,uint32_t(uintptr_t(server.at(0x1054cf10)))},{0x68,uint32_t(uintptr_t(server.at(0x105f98e8)))},{0x6c,uint32_t(uintptr_t(server.at(0x105f9f78)))},{0x70,1}}})wr<uint32_t>(expected.data(),p.first,p.second);
  wr<uint32_t>(expected.data(),0x18,tokenizerContinuation);
  expected[0xc8]=expected[0x14b]=0x43;require(std::memcmp(thread,expected.data(),expected.size())==0,"all532genuine server thread fields/padding/locale");
 }
 std::vector<uint8_t> stop(){
  require(running,"live server CRT");checkThread();const auto otherLive=liveCount()-1;std::vector<bool> ownerLives;for(const auto& b:blocks)ownerLives.push_back(b.live);reinterpret_cast<void(__cdecl*)()>(server.at(0x103f706a))();running=false;
  require(liveCount()==otherLive&&!live(thread)&&blocks.size()==ownerLives.size(),"server CRT record retired without allocating or consuming engine owners");for(size_t i=0;i<blocks.size();++i)require(blocks[i].live==(blocks[i].bytes.get()+32==thread?false:ownerLives[i]),"every separate allocation owner preserved");guards();
  require(rd<uint32_t>(server.at(0x105f98c4),0)==UINT32_MAX&&rd<uint32_t>(server.at(0x105f98c8),0)==UINT32_MAX,"actual server CRT key retirement");
  auto expected=before;auto kernel=GetModuleHandleA("kernel32.dll");const char* names[]={"FlsAlloc","FlsGetValue","FlsSetValue","FlsFree"};
  for(unsigned i=0;i<4;++i){auto p=GetProcAddress(kernel,names[i]);require(p&&rd<uint32_t>(server.at(0x1070af00+4*i),0)==uintptr_t(p),"genuine server FLS callback selection");wr<uint32_t>(expected.data(),0x70af00+4*i,uint32_t(uintptr_t(p)));}
  wr<uint32_t>(expected.data(),0x70af2c,uint32_t(uintptr_t(server.at(0x103f9ab3))));
  unsigned reserved=0;for(unsigned i=0;i<36;++i){const auto offset=0x5fa0e0+8*i;require(rd<uint32_t>(server.base,offset+4)==rd<uint32_t>(before.data(),offset+4),"unchanged CRT lock class");if(rd<uint32_t>(before.data(),offset+4)==1){auto rva=0x70b038+24*reserved;require(rd<uint32_t>(server.base,offset)==uintptr_t(server.base+rva),"genuine server static lock owner");wr<uint32_t>(expected.data(),offset,uint32_t(uintptr_t(server.base+rva)));std::memcpy(expected.data()+rva,server.base+rva,24);++reserved;}}
  require(reserved==14,"exact14real server OS lock records");server.verify();return expected;
 }
};
#endif
