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
#include "source_entity_reserved_registration_candidate.h"
#include "source_entity_zero_storage_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
constexpr size_t span=0x20038,count=5;
constexpr std::array<std::array<uint32_t,count>,2> orders{{{{0,2048,1,1024,17}},{{2048,17,1024,1,0}}}};
alignas(16) std::array<std::array<uint8_t,0x500>,count> arenas{};
alignas(16) std::array<std::array<uint8_t,0x40>,count> records{};
std::array<uint8_t,0x80> clockData{};
unsigned mode=0,stream=0,step=0,order=0,randomRequests=0,shutdownRegistrations=0,allocations=0,releases=0;
uint8_t* current=nullptr;uint32_t output=0;std::array<bool,count> attached{};
std::vector<std::array<uint32_t,14>> events;
uint8_t* entityAt(size_t i){return arenas[i].data()+64;}
uint8_t* recordAt(size_t i){return records[i].data()+16;}
uint32_t entityToken(size_t i){return 0xe200u+uint32_t(i);}
uint32_t recordToken(size_t i){return 0xe300u+uint32_t(i);}
int __cdecl randomService(int low,int high){require(low==0&&high==32767,"RandomInt bounds");const auto i=randomRequests++;return int(stream==0?0:stream==1?32767:(i*17+123)&32767);}
int32_t serialFor(unsigned plan,unsigned i){constexpr std::array<int32_t,count> mixed{-1,1,1023,1024,0x1234};return plan==0?-1:plan==1?0:plan==2?32767:mixed[i];}
#ifndef _WIN64
uint8_t* owner=reinterpret_cast<uint8_t*>(0x1060eeb8);
std::array<uintptr_t,6> allocatorTable{};
struct Interface{uintptr_t* table;};Interface allocator{allocatorTable.data()};Interface* allocatorOwner=&allocator;
void* __fastcall allocateBoundary(void* self,void*,uint32_t bytes){require(self==&allocator&&bytes==0x3c8,"entity allocation");++allocations;return current;}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator&&p==current,"entity release");++releases;}
uint32_t indexOf(uint32_t p){if(!p)return UINT32_MAX;const uintptr_t base=uintptr_t(owner)+4;require(p>=base&&p<base+8192*16&&(p-base)%16==0,"owner pointer range/alignment");return uint32_t((p-base)/16);}
void shutdownRegistration(unsigned slot,CONTEXT& c){require(slot==0&&*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10432ea0&&++shutdownRegistrations==1,"owner shutdown registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void observe(unsigned stage){const auto index=orders[order][step];const size_t at=4+16*index;events.push_back({stage,step,index,get<uint32_t>(owner,at+4),output,get<uint32_t>(current,0x354),attached[step]?get<uint32_t>(recordAt(step),4):UINT32_MAX,indexOf(get<uint32_t>(owner,0x20004)),indexOf(get<uint32_t>(owner,0x20008)),get<uint32_t>(owner,0x20014),get<uint32_t>(owner,0x20018),get<uint32_t>(owner,0x2001c),get<uint32_t>(current,0x40),attached[step]?1u:0u});}
void observer(unsigned slot,CONTEXT& c){
 const auto index=orders[order][step];const auto node=uintptr_t(owner)+4+16*index;
 if(slot==0)require(c.Ecx==uintptr_t(owner)+0x20004&&*reinterpret_cast<uint32_t*>(c.Esp+4)==node&&get<uint32_t>(owner,4+16*index)==uintptr_t(current),"actual link helper arguments");
 if(slot==1)require(c.Ecx==uintptr_t(current)&&*reinterpret_cast<uint32_t*>(c.Esp+4)==uintptr_t(&output),"actual setter arguments");
 if(slot==2)require(c.Ecx==uintptr_t(owner)&&*reinterpret_cast<uint32_t*>(c.Esp+4)==uintptr_t(current)&&*reinterpret_cast<uint32_t*>(c.Esp+8)==output,"actual owner OnAdd arguments");
 if(slot==3)require(mode&&c.Ecx==uintptr_t(current),"actual base identity getter receiver");
 observe(slot);c.EFlags|=0x10000; // Observe and resume; every original body executes.
}
#else
#include "base_entity_reference_wire_fixture.h"
SourceEntityListInitialStateCandidate logical;
std::array<SourceBaseEntityInitialStateCandidate,count> entities;
std::array<SourceServerEdictStateCandidate,count> edicts;
struct Host{
 uint8_t* allocate(size_t n){require(n==0x3c8,"owned storage extent");++allocations;return current;}
 SourceServerEdictStateCandidate* createEdict(int32_t){throw std::runtime_error("unexpected engine record allocation");}
};
void observe(unsigned stage){const auto index=orders[order][step];const auto& e=entities[step];events.push_back({stage,step,index,logical.slots[index].serial,output,e.references[size_t(SourceBaseEntityInitialReferenceCandidate::Slot354)],attached[step]?edicts[step].serial:UINT32_MAX,uint32_t(logical.activeHead),uint32_t(logical.activeTail),logical.globalWords[0],logical.globalWords[1],logical.globalWords[2],e.network.referenceHandle,attached[step]?1u:0u});}
#endif
std::array<uint8_t,span> ownerWire(){std::array<uint8_t,span> wire{};
#ifndef _WIN64
 std::memcpy(wire.data(),owner,span);require(get<uint32_t>(owner,0)==(mode?0x1047d4d0u:0x1047d600u),"actual owner vptr");
 for(unsigned i=0;i<8192;++i){const size_t at=4+16*i;const auto p=get<uint32_t>(owner,at);uint32_t token=0;if(p){bool found=false;for(size_t j=0;j<count;++j)if(p==uintptr_t(entityAt(j))){token=entityToken(j);found=true;break;}require(found,"native active entity identity");}put(wire.data(),at,token);put(wire.data(),at+8,indexOf(get<uint32_t>(owner,at+8)));put(wire.data(),at+12,indexOf(get<uint32_t>(owner,at+12)));}
 for(size_t at=0x20004;at<=0x20010;at+=4)put(wire.data(),at,indexOf(get<uint32_t>(owner,at)));
#else
 wire.fill(0xa5);for(unsigned i=0;i<8192;++i){const auto& s=logical.slots[i];uint32_t token=0;if(s.entity){bool found=false;for(size_t j=0;j<count;++j)if(s.entity==uintptr_t(entityAt(j))){token=entityToken(j);found=true;break;}require(found,"owned full-width active entity identity");}const size_t at=4+16*i;put(wire.data(),at,token);put(wire.data(),at+4,s.serial);put(wire.data(),at+8,uint32_t(s.previous));put(wire.data(),at+12,uint32_t(s.next));}
 put(wire.data(),0x20004,uint32_t(logical.activeHead));put(wire.data(),0x20008,uint32_t(logical.activeTail));put(wire.data(),0x2000c,uint32_t(logical.freeHead));put(wire.data(),0x20010,uint32_t(logical.freeTail));
 constexpr std::array<unsigned,8> offsets{0x20014,0x20018,0x2001c,0x20024,0x20028,0x2002c,0x20030,0x20034};for(size_t i=0;i<8;++i)put(wire.data(),offsets[i],logical.globalWords[i]);wire[0x20020]=logical.globalFlag;if(!mode)wire[0x20021]=wire[0x20022]=wire[0x20023]=0;
#endif
 put<uint32_t>(wire.data(),0,mode?0xe102:0xe101);return wire;}
void checkLinks(const std::array<uint8_t,span>& wire,unsigned n){
 std::array<bool,8192> seen{};uint32_t p=get<uint32_t>(wire.data(),0x20004),previous=UINT32_MAX;unsigned k=0;
 while(p!=UINT32_MAX){require(p<2049&&!seen[p]&&k<n&&p==orders[order][k],"exact active membership/order");seen[p]=true;require(get<uint32_t>(wire.data(),4+16*p+8)==previous,"active reciprocal links");previous=p;p=get<uint32_t>(wire.data(),4+16*p+12);++k;}
 require(k==n&&get<uint32_t>(wire.data(),0x20008)==previous,"active count/tail");
 for(unsigned i=0;i<8192;++i){const size_t at=4+16*i;if(i>=2049)require(get<uint32_t>(wire.data(),at)==0&&get<uint32_t>(wire.data(),at+8)==(i==2049?UINT32_MAX:i-1)&&get<uint32_t>(wire.data(),at+12)==(i==8191?UINT32_MAX:i+1),"free slots wholly preserved");else if(!seen[i])require(get<uint32_t>(wire.data(),at)==0&&get<uint32_t>(wire.data(),at+8)==i&&get<uint32_t>(wire.data(),at+12)==i,"unregistered reserved slots preserved");}
 require(get<uint32_t>(wire.data(),0x2000c)==2049&&get<uint32_t>(wire.data(),0x20010)==8191,"free heads preserved");
}
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);
 *reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockData.data()));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));
 std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},shutdownRegistration};
#else
 static_assert(sizeof(uintptr_t)==8,"native x64 identities");require(uintptr_t(entityAt(0))>UINT32_MAX,"actual above4GiB entity storage");Host host;
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0,totalRegistrations=0;
 for(mode=0;mode<2;++mode)for(stream=0;stream<3;++stream)for(unsigned plan=0;plan<4;++plan)for(order=0;order<2;++order)for(unsigned pattern=0;pattern<2;++pattern){
  randomRequests=shutdownRegistrations=allocations=releases=0;events.clear();clockData.fill(0xe7);put<uint32_t>(clockData.data(),0x18,120);const auto beforeClock=clockData;
#ifndef _WIN64
  std::memset(owner,0xa5,span);bp.entries={0x103ebfce,0,0,0};bp.observe=shutdownRegistration;bp.configure(true);
  if(mode)reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();else reinterpret_cast<void*(__thiscall*)(void*)>(0x10111680)(owner);bp.configure(false);
  // Base-class tail belongs to no subclass; use explicit zero counters only for
  // comparison/event storage. Base no-op callback must leave them unchanged.
  if(!mode)std::memset(owner+0x20014,0,span-0x20014);
#else
  logical.globalWords.fill(0);logical.globalFlag=0;sourceEntityListInitializeCandidate(logical,mode?0xe102:0xe101,mode!=0,randomService);shutdownRegistrations=mode;
#endif
  require(randomRequests==8192&&shutdownRegistrations==mode,"real initialized owner requests");
  for(size_t i=0;i<count;++i){arenas[i].fill(0xa5);records[i].fill(0xd3);current=entityAt(i);attached[i]=((unsigned(i)+pattern)&1)!=0;
   put<uint32_t>(recordAt(i),0,0x7fffffff);put<uint32_t>(recordAt(i),4,0xaabbccdd);put<uint32_t>(recordAt(i),8,0x12345678);put<uint32_t>(recordAt(i),12,0x11223344);
#ifndef _WIN64
   require(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x3c8)==current,"actual zero allocation");require(reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(0x100c4660)(current,0)==current,"actual base constructor");
   require(get<uint32_t>(current,0)==0x1046473c&&get<uint32_t>(reinterpret_cast<uint8_t*>(0x1046473c),4)==0x100b6fe0&&get<uint32_t>(reinterpret_cast<uint8_t*>(0x1046473c),0x14)==0x100db070,"actual base setter/getter vtable");
   if(attached[i])reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10218a70)(current+12,recordAt(i));
#else
   sourceEntityZeroStorageCandidate(host,0x3c8);const SourceBaseEntityConstructionBindingsCandidate bindings{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};entities[i]=sourceBaseEntityZeroConstructCandidate(bindings,120,false,[](unsigned,unsigned){});
   edicts[i]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};if(attached[i])sourceServerNetworkAttachCandidate(entities[i].network,&edicts[i],host);
#endif
  }
  checkLinks(ownerWire(),0);
#ifndef _WIN64
  bp.entries={0x10111620,0x100b6fe0,mode?0x1010ff20u:0x1000f700u,0x100db070};bp.observe=observer;bp.configure(true);
#endif
  for(step=0;step<count;++step){current=entityAt(step);output=0xa55aa55a;const auto oldArenas=arenas;const auto oldRecords=records;const size_t oldEvents=events.size();
#ifndef _WIN64
   const std::vector<uint8_t> imageBefore(image.base,image.base+image.size);require(reinterpret_cast<uint32_t*(__thiscall*)(void*,uint32_t*,void*,uint32_t,int32_t)>(0x10111960)(owner,&output,current,orders[order][step],serialFor(plan,step))==&output,"actual registration returns output wrapper");
   const size_t start=size_t(owner-image.base);require(std::memcmp(image.base,imageBefore.data(),start)==0&&std::memcmp(owner+span,imageBefore.data()+start+span,image.size-start-span)==0,"registration changed private image outside owner");
#else
   require(sourceEntityReservedRegisterCandidate(logical,mode!=0,entities[step],attached[step]?&edicts[step]:nullptr,uintptr_t(current),orders[order][step],serialFor(plan,step),output,observe)==output,"owned registration returns packed handle");
   auto encoded=entities[step];encoded.primaryInterface=0xe101;encoded.network.primaryInterface=0xe102;encoded.network.secondaryInterface=0xe103;encoded.network.slot08=entityToken(step);encoded.network.slot0c=attached[step]?recordToken(step):0;encoded.network.deferredList=0xe105;encoded.network.deferredReceiver=0xe106;encoded.collisionInterface=0xe107;encoded.collisionOwner=0xe108;encodeReferenceWire(current,encoded);
   if(attached[step]){put<uint32_t>(recordAt(step),0,edicts[step].flags);put<uint32_t>(recordAt(step),4,edicts[step].serial);put<uint32_t>(recordAt(step),12,entityToken(step));}
#endif
   require(events.size()-oldEvents==(mode?4u:3u),"all real callbacks observed exactly once in order");for(size_t j=oldEvents;j<events.size();++j)require(events[j][0]==j-oldEvents,"link/setter/OnAdd/getter order");
   const auto wire=ownerWire();checkLinks(wire,step+1);require(output==(orders[order][step]|(get<uint32_t>(wire.data(),8+16*orders[order][step])<<16)),"handle packed from current serial");
#ifndef _WIN64
   require(get<uint32_t>(current,0x354)==output&&get<uint32_t>(current,0x40)==UINT32_MAX,"entity handle separate from network word");
   for(size_t i=0;i<count;++i)for(size_t j=0;j<arenas[i].size();++j)if(i!=step||j<64+0x354||j>=64+0x358)require(arenas[i][j]==oldArenas[i][j],"register changed other entity bytes");
   for(size_t i=0;i<count;++i)for(size_t j=0;j<records[i].size();++j)if(i!=step||!attached[step]||j<20||j>=24)require(records[i][j]==oldRecords[i][j],"register changed other record/neighbor bytes");
#else
   (void)oldArenas;(void)oldRecords;
#endif
   require(clockData==beforeClock,"clock unchanged");++totalRegistrations;
  }
#ifndef _WIN64
  bp.configure(false);
#endif
  const auto wire=ownerWire();const std::array<uint32_t,7> header{mode,stream,plan,order,pattern,randomRequests,uint32_t(events.size())};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
  for(size_t i=0;i<count;++i){auto canonical=arenas[i];auto recordWire=records[i];auto* e=canonical.data()+64;
#ifndef _WIN64
   const auto* raw=entityAt(i);require(get<uint32_t>(raw,0x14)==uintptr_t(raw)&&get<uint32_t>(raw,0x18)==(attached[i]?uintptr_t(recordAt(i)):0)&&get<uint32_t>(raw,0x44)==0x10635d94&&get<uint32_t>(raw,0x50)==uintptr_t(raw+16)&&get<uint32_t>(raw,0x164)==0x1046349c&&get<uint32_t>(raw,0x168)==uintptr_t(raw),"raw native identity validation before normalization");
   if(attached[i])require(get<uint32_t>(recordAt(i),12)==uintptr_t(raw),"native record owner identity");
#else
   require(entities[i].network.slot08==uintptr_t(entityAt(i))&&entities[i].collisionOwner==uintptr_t(entityAt(i))&&entities[i].network.slot0c==(attached[i]?uintptr_t(&edicts[i]):0),"owned native-width bindings preserved");
#endif
   put<uint32_t>(e,0,0xe101);put<uint32_t>(e,12,0xe102);put<uint32_t>(e,16,0xe103);put<uint32_t>(e,0x14,entityToken(i));put<uint32_t>(e,0x18,attached[i]?recordToken(i):0);put<uint32_t>(e,0x44,0xe105);put<uint32_t>(e,0x50,0xe106);put<uint32_t>(e,0x164,0xe107);put<uint32_t>(e,0x168,0xe108);if(attached[i])put<uint32_t>(recordWire.data()+16,12,entityToken(i));
   out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(recordWire.data()),recordWire.size());current=entityAt(i);
#ifndef _WIN64
   reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   ++releases;
#endif
  }
  require(allocations==count&&releases==allocations,"provider entity storage balanced; not engine retirement");out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*sizeof(events[0])));require(bool(out),"write");++cases;
 }
#ifndef _WIN64
 image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"registrations\":"<<totalRegistrations<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
