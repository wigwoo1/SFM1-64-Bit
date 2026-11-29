#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include "source_entity_list_initialize_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
constexpr size_t span=0x20038;
unsigned streamMode=0,requests=0,registrations=0;uint32_t rng=0x12345678;
std::vector<std::array<uint32_t,3>> randomTrace;
int __cdecl randomService(int low,int high){
 require(low==0&&high==32767,"actual imported RandomInt arguments");uint32_t value=0;
 switch(streamMode){case 0:break;case 1:value=32767;break;case 2:value=requests&1?32767:0;break;case 3:value=(requests*17u+123u)&0x7fff;break;
 default:rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;value=rng&0x7fff;break;}
 randomTrace.push_back({uint32_t(low),uint32_t(high),value});++requests;return int(value);
}
std::array<uint8_t,span> wire{};
#ifndef _WIN64
uint8_t* owner=reinterpret_cast<uint8_t*>(0x1060eeb8);
void registration(unsigned slot,CONTEXT& c){require(slot==0&&*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10432ea0&&++registrations==1,"global owner destructor registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
uint32_t indexOf(uint32_t pointer){if(!pointer)return UINT32_MAX;const uintptr_t base=uintptr_t(owner)+4;require(pointer>=base&&pointer<base+8192*16&&(pointer-base)%16==0,"native slot link range/alignment");return uint32_t((pointer-base)/16);}
#else
SourceEntityListInitialStateCandidate logical;
#endif
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x638000);image.seal();*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));
 PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0,0,0},registration};observer.configure(true);
#else
 static_assert(sizeof(uintptr_t)==8,"native64 owner identities");sourceEntityListInitializeCandidate(logical,0x100000001ull,false,[](int,int){return 0;});require(logical.interfaceIdentity==0x100000001ull,"full-width owner interface");logical.slots[0].entity=0x200000002ull;require(logical.slots[0].entity==0x200000002ull,"full-width future entity binding");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 const std::array<unsigned,8> globalOffsets{0x20014,0x20018,0x2001c,0x20024,0x20028,0x2002c,0x20030,0x20034};
 for(unsigned mode=0;mode<2;++mode)for(unsigned stream=0;stream<5;++stream)for(unsigned poison:{0u,0xa5u}){
  streamMode=stream;requests=registrations=0;rng=0x12345678;randomTrace.clear();wire.fill(uint8_t(poison));
#ifndef _WIN64
  std::memset(owner,int(poison),span);const std::vector<uint8_t> before(image.base,image.base+image.size);
  if(mode)reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();else require(reinterpret_cast<void*(__thiscall*)(void*)>(0x10111680)(owner)==owner,"base owner returns this");
  const size_t start=size_t(owner-image.base);require(std::memcmp(image.base,before.data(),start)==0&&std::memcmp(owner+span,before.data()+start+span,image.size-start-span)==0,"initializer modified private image outside declared write span");
  require(get<uint32_t>(owner,0)==(mode?0x1047d4d0u:0x1047d600u),"actual owner class identity");std::memcpy(wire.data(),owner,span);
  for(unsigned i=0;i<8192;++i){const size_t at=4+16*i;require(get<uint32_t>(owner,at)==0&&get<uint32_t>(owner,at+4)==randomTrace.at(i)[2],"actual entity/serial assignment");put(wire.data(),at+8,indexOf(get<uint32_t>(owner,at+8)));put(wire.data(),at+12,indexOf(get<uint32_t>(owner,at+12)));}
  for(size_t at=0x20004;at<=0x20010;at+=4)put(wire.data(),at,indexOf(get<uint32_t>(owner,at)));
#else
  for(auto& slot:logical.slots){slot.entity=0xa5a5a5a5a5a5a5a5ull;slot.serial=UINT32_MAX;slot.previous=slot.next=-2;}
  logical.globalWords.fill(poison?0xa5a5a5a5u:0);logical.globalFlag=uint8_t(poison);
  sourceEntityListInitializeCandidate(logical,mode?uintptr_t(0xe102):uintptr_t(0xe101),mode!=0,randomService);
  require(logical.interfaceIdentity==(mode?0xe102u:0xe101u),"owned interface identity");
  for(unsigned i=0;i<8192;++i){const auto& slot=logical.slots[i];require(slot.entity==0&&slot.serial==randomTrace.at(i)[2],"owned full-width entity/serial assignment");const size_t at=4+16*i;put<uint32_t>(wire.data(),at,0);put<uint32_t>(wire.data(),at+4,slot.serial);put<uint32_t>(wire.data(),at+8,uint32_t(slot.previous));put<uint32_t>(wire.data(),at+12,uint32_t(slot.next));}
  put<uint32_t>(wire.data(),0x20004,uint32_t(logical.activeHead));put<uint32_t>(wire.data(),0x20008,uint32_t(logical.activeTail));put<uint32_t>(wire.data(),0x2000c,uint32_t(logical.freeHead));put<uint32_t>(wire.data(),0x20010,uint32_t(logical.freeTail));
  for(size_t i=0;i<8;++i)put<uint32_t>(wire.data(),globalOffsets[i],logical.globalWords[i]);wire[0x20020]=logical.globalFlag;
  registrations=mode;
#endif
  require(requests==8192&&randomTrace.size()==8192&&registrations==mode,"one random request per slot and correct startup registration");put<uint32_t>(wire.data(),0,mode?0xe102u:0xe101u);
  // Check complete reciprocal linkage, empty active list and exact membership.
  require(get<uint32_t>(wire.data(),0x20004)==UINT32_MAX&&get<uint32_t>(wire.data(),0x20008)==UINT32_MAX&&get<uint32_t>(wire.data(),0x2000c)==2049&&get<uint32_t>(wire.data(),0x20010)==8191,"list heads/tails");
  std::array<bool,8192> seen{};uint32_t at=2049,previous=UINT32_MAX;unsigned count=0;
  while(at!=UINT32_MAX){require(at<8192&&!seen[at],"free list range/cycle/duplicate");seen[at]=true;require(get<uint32_t>(wire.data(),4+16*at+8)==previous,"reciprocal previous link");previous=at;at=get<uint32_t>(wire.data(),4+16*at+12);++count;}
  require(count==6143&&previous==8191,"complete free membership");
  for(unsigned i=0;i<8192;++i){require(seen[i]==(i>=2049),"exact reserved/free partition");if(i<2049)require(get<uint32_t>(wire.data(),4+16*i+8)==i&&get<uint32_t>(wire.data(),4+16*i+12)==i,"reserved slots self-linked");}
  if(mode){for(unsigned offset:globalOffsets)require(get<uint32_t>(wire.data(),offset)==0,"global numeric tail initialized");require(wire[0x20020]==0,"global byte initialized");}else {for(unsigned offset:globalOffsets)require(get<uint32_t>(wire.data(),offset)==(poison?0xa5a5a5a5u:0),"base preserves subclass tail");require(wire[0x20020]==poison,"base preserves subclass flag");}
  require(wire[0x20021]==poison&&wire[0x20022]==poison&&wire[0x20023]==poison,"tail padding preserved");
  const std::array<uint32_t,5> row{mode,stream,poison,requests,registrations};out.write(reinterpret_cast<const char*>(row.data()),sizeof(row));out.write(reinterpret_cast<const char*>(wire.data()),wire.size());out.write(reinterpret_cast<const char*>(randomTrace.data()),std::streamsize(randomTrace.size()*sizeof(randomTrace[0])));require(bool(out),"write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"random_requests\":"<<cases*8192<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
