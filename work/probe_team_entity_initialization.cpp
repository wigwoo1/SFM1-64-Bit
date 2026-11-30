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
#include <string>
#include <utility>
#include <vector>
#include "source_entity_zero_storage_candidate.h"
#include "source_team_entity_initialization_candidate.h"
#include "source_server_network_attach_candidate.h"
#include "source_edict_change_accessor_candidate.h"
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t at){T v;std::memcpy(&v,p+at,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t at,T v){std::memcpy(p+at,&v,sizeof(v));}
#ifdef _WIN64
#include "base_entity_reference_wire_fixture.h"
#else
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#include "relocated_engine_accessor_test_fixture.h"
#endif
alignas(16) std::array<uint8_t,0x500> arena{};
std::array<uint8_t,0x80> clockData{};
std::array<uint8_t,2049*16+64> recordBytes{};
std::array<uint8_t,2049*4+64> accessBytes{};
uint8_t* entity=nullptr;uint8_t* activeRecord=nullptr;const char* activeName=nullptr;
unsigned allocations=0,releases=0;std::vector<uint32_t> events;
#ifndef _WIN64
std::array<uintptr_t,6> allocatorTable{};
struct Allocator{uintptr_t* table;};Allocator allocator{allocatorTable.data()};Allocator* allocatorOwner=&allocator;
void* __fastcall allocateBoundary(void* self,void*,uint32_t n){require(self==&allocator&&n==0x42c&&++allocations==1,"allocation contract");return entity;}
void __fastcall releaseBoundary(void* self,void*,void* p){require(self==&allocator&&p==entity&&++releases==1,"storage release contract");}
void constructObserver(unsigned slot,CONTEXT& c){
 require(slot<3,"unexpected fresh constructor network access");
 if(slot==0){require(c.Ecx==uintptr_t(entity+12),"network constructor this");events.push_back(1);}
 if(slot==1){require(c.Ecx==uintptr_t(entity+0x164),"collision constructor this");events.push_back(2);}
 if(slot==2){require(c.Ecx==uintptr_t(entity+0x164),"collision bind this");const auto p=*reinterpret_cast<uint32_t*>(c.Esp+4);require(!p||p==uintptr_t(entity),"collision bind input");events.insert(events.end(),{3,p?1u:0u});}
 c.EFlags|=0x10000;
}
void initObserver(unsigned slot,CONTEXT& c){
 if(slot<2){require(c.Ecx==uintptr_t(entity),"actual team virtual receiver");events.push_back(10+slot);}
 if(slot==2){require(c.Ecx==uintptr_t(activeRecord),"actual server accessor record");events.push_back(12);}
 if(slot==3){const auto* s=reinterpret_cast<const uint32_t*>(c.Esp);require(s[1]==uintptr_t(entity+0x3d4)&&s[2]==uintptr_t(activeName)&&s[3]==32,"actual inline-name copy arguments");events.push_back(13);}
 c.EFlags|=0x10000; // All four entries resume original instructions, no answers.
}
LONG CALLBACK diagnostic(EXCEPTION_POINTERS* p){
 if(p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||p->ExceptionRecord->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){std::cerr<<"PRIVATE_REFERENCE_FAULT ip="<<std::hex<<p->ContextRecord->Eip<<" ecx="<<p->ContextRecord->Ecx<<'\n';ExitProcess(94);}
 return EXCEPTION_CONTINUE_SEARCH;
}
#else
struct GuardedTeam {std::array<uint8_t,32> pre;SourceTeamEntityInitialStateCandidate value;std::array<uint8_t,32> post;};
struct GuardedRecord {std::array<uint8_t,32> pre;SourceServerEdictStateCandidate value;std::array<uint8_t,32> post;};
GuardedTeam teamGuard;GuardedRecord recordGuard;
auto& teamState=teamGuard.value;auto& logicalRecord=recordGuard.value;
void ownedGuards(){for(size_t i=0;i<32;++i)require(teamGuard.pre[i]==0xa7&&teamGuard.post[i]==0xa7&&recordGuard.pre[i]==0xa7&&recordGuard.post[i]==0xa7,"typed state/record physical guards");}
struct Host{
 uint8_t* allocate(size_t n){require(n==0x42c&&++allocations==1,"owned allocation");return entity;}
 SourceServerEdictStateCandidate* createEdict(int32_t){throw std::runtime_error("record allocation outside domain");}
 void markChanged(uintptr_t p){require(p==uintptr_t(&logicalRecord),"owned retained record identity");events.push_back(12);logicalRecord.flags|=0x101u;const auto index=size_t((activeRecord-(recordBytes.data()+32))/16);auto* entries=reinterpret_cast<SourceEdictChangeAccessorCandidate*>(accessBytes.data()+32);sourceEdictChangeAccessorCandidate(entries,2049,index).word2=0;}
};
void encodeTeam(){
 auto base=teamState.base;base.primaryInterface=0xe109;base.network.primaryInterface=0xe102;base.network.secondaryInterface=0xe103;base.network.slot08=0xe104;base.network.slot0c=teamState.base.network.slot0c?0xe110:0;base.network.deferredList=0xe105;base.network.deferredReceiver=0xe106;base.collisionInterface=0xe107;base.collisionOwner=0xe108;encodeReferenceWire(entity,base);
 for(size_t j=0;j<3;++j){const auto& v=teamState.vectors[j];require(!v.data&&!v.cache,"empty vector native identities");const size_t at=j==0?0x3ac:j==1?0x3c0:0x40c;put<uint32_t>(entity,at,0);put<int32_t>(entity,at+4,v.capacity);put<int32_t>(entity,at+8,v.grow);put<int32_t>(entity,at+12,v.count);put<uint32_t>(entity,at+16,0);}
 std::memcpy(entity+0x3d4,teamState.name.data(),32);
 for(const auto& row:std::array<std::pair<size_t,uint32_t>,9>{{{0x3f4,teamState.slot3f4},{0x3f8,teamState.slot3f8},{0x3fc,teamState.slot3fc},{0x400,teamState.slot400},{0x404,uint32_t(teamState.index)},{0x408,teamState.color},{0x420,teamState.slot420},{0x424,teamState.slot424},{0x428,teamState.reference428}}})put(entity,row.first,row.second);
}
#endif
void checkIdentities(bool attached){
#ifndef _WIN64
 require(get<uint32_t>(entity,0)==0x1051291c&&get<uint32_t>(entity,12)==0x104cff8c&&get<uint32_t>(entity,16)==0x104cff84,"actual constructed interfaces");
 require(get<uint32_t>(entity,0x14)==uintptr_t(entity)&&get<uint32_t>(entity,0x44)==0x10635d94&&get<uint32_t>(entity,0x50)==uintptr_t(entity+16)&&get<uint32_t>(entity,0x164)==0x1046349c&&get<uint32_t>(entity,0x168)==uintptr_t(entity),"actual component bindings");
 require(get<uint32_t>(entity,0x18)==(attached?uintptr_t(activeRecord):0),"actual record binding");
#else
 require(teamState.base.primaryInterface==uintptr_t(&teamState)&&teamState.base.network.slot08==uintptr_t(entity)&&teamState.base.network.secondaryInterface==uintptr_t(&teamState.vectors)&&teamState.base.network.primaryInterface==uintptr_t(&teamState.base.network)&&teamState.base.network.deferredList==uintptr_t(clockData.data())&&teamState.base.network.deferredReceiver==uintptr_t(entity+16)&&teamState.base.collisionInterface==uintptr_t(&teamState.base)&&teamState.base.collisionOwner==uintptr_t(entity),"owned full-width component bindings");
 require(teamState.base.network.slot0c==(attached?uintptr_t(&logicalRecord):0),"owned full-width record binding");
 ownedGuards();encodeTeam();
#endif
}
void snapshot(std::ofstream& out,bool attached){
 checkIdentities(attached);auto wire=arena;auto* e=wire.data()+size_t(entity-arena.data());
 for(const auto& row:std::array<std::pair<size_t,uint32_t>,9>{{{0,0xe109},{12,0xe102},{16,0xe103},{0x14,0xe104},{0x18,attached?0xe110u:0u},{0x44,0xe105},{0x50,0xe106},{0x164,0xe107},{0x168,0xe108}}})put(e,row.first,row.second);
 out.write(reinterpret_cast<const char*>(wire.data()),wire.size());const uint32_t n=uint32_t(events.size());out.write(reinterpret_cast<const char*>(&n),4);out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*4));require(bool(out),"snapshot write");
}
int main(int argc,char** argv){try{
 require(argc==5,"server or -, engine or -, input, output required");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 std::ifstream input(argv[3],std::ios::binary);require(bool(input),"input");uint32_t count=0;input.read(reinterpret_cast<char*>(&count),4);require(count>0&&count<=32,"operation count");struct Row{std::array<uint32_t,5> values;std::string name;};std::vector<Row> rows;
 for(uint32_t i=0;i<count;++i){Row row;input.read(reinterpret_cast<char*>(row.values.data()),20);uint32_t n=0;input.read(reinterpret_cast<char*>(&n),4);require(bool(input)&&n<=128,"name length");row.name.resize(n);input.read(row.name.data(),n);require(bool(input)&&row.name.find('\0')==std::string::npos,"borrowed valid name");rows.push_back(row);}require(input.peek()==std::char_traits<char>::eof(),"trailing input");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();RelocatedEngineAccessorTestFixture realEngine(argv[2]);realEngine.bind(recordBytes.data()+32,accessBytes.data()+32,2049);
 allocatorTable[1]=uintptr_t(&allocateBoundary);allocatorTable[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockData.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(realEngine.base+0x402a1c));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x10218a10,0x100f13c0,0x100f0f90,0x10141ff0},constructObserver};
#else
 Host host;teamGuard.pre.fill(0xa7);teamGuard.post.fill(0xa7);recordGuard.pre.fill(0xa7);recordGuard.post.fill(0xa7);require(uintptr_t(&teamState)>UINT32_MAX&&uintptr_t(&logicalRecord)>UINT32_MAX&&uintptr_t(arena.data())>UINT32_MAX&&uintptr_t(clockData.data())>UINT32_MAX&&uintptr_t(accessBytes.data())>UINT32_MAX,"owned objects above4GiB");
#endif
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");unsigned constructors=0,inits=0;
 for(unsigned profile=0;profile<2;++profile){
#ifndef _WIN64
  *reinterpret_cast<uint32_t*>(0x1072366c)=profile;const std::vector<uint8_t> imageBefore(image.base,image.base+image.size);
#endif
  for(unsigned alignment=0;alignment<16;++alignment)for(uint32_t tick:{0u,1u,120u,0x7fffffffu,0xffffffffu})for(unsigned poison:{0x35u,0xa5u}){
   arena.fill(uint8_t(poison));entity=arena.data()+64+alignment;allocations=releases=0;events.clear();clockData.fill(0xd3);put(clockData.data(),0x18,tick);const auto beforeClock=clockData;
#ifndef _WIN64
   require(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x42c)==entity,"original zero allocation");bp.entries={0x10218a10,0x100f13c0,0x100f0f90,0x10141ff0};bp.observe=constructObserver;bp.configure(true);require(reinterpret_cast<void*(__thiscall*)(void*)>(0x1032c300)(entity)==entity,"complete team constructor");bp.configure(false);
#else
   require(sourceEntityZeroStorageCandidate(host,0x42c)==entity,"owned zero allocation");const SourceBaseEntityConstructionBindingsCandidate bindings{uintptr_t(entity),uintptr_t(&teamState.base),uintptr_t(&teamState.base.network),uintptr_t(&teamState.vectors),uintptr_t(clockData.data()),uintptr_t(entity+16),uintptr_t(&teamState.base)};teamState=sourceTeamEntityZeroConstructCandidate(bindings,uintptr_t(&teamState),tick,[](unsigned a,unsigned b){events.push_back(a);if(a==3)events.push_back(b);});
#endif
   require(events==std::vector<uint32_t>({1,2,3,0,3,1}),"complete construction observations");require(beforeClock==clockData,"clock unchanged");const std::array<uint32_t,4> header{profile,alignment,tick,poison};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));snapshot(out,false);
#ifndef _WIN64
   const auto beforeRelease=arena;reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(entity);require(beforeRelease==arena,"storage release did not mutate object");
#else
   ++releases;
#endif
   require(allocations==releases&&releases==1,"balanced retained storage services");++constructors;
  }
#ifndef _WIN64
  require(std::memcmp(image.base,imageBefore.data(),image.size)==0,"construction changed server image");
#endif
 }
 // Repeated initialization of genuinely constructed entities. Explicit mode
 // fixtures control no-edict/direct/deferred notifications; no classname,
 // PostConstructor, scheduling transition or manager membership is claimed.
 for(unsigned mode=0;mode<3;++mode)for(unsigned recordIndex:{0u,1024u,2048u})for(unsigned alignment:{0u,1u,7u,15u}){
  arena.fill(0xa5);entity=arena.data()+64+alignment;activeRecord=recordBytes.data()+32+16*recordIndex;allocations=releases=0;events.clear();clockData.fill(0xd3);put<uint32_t>(clockData.data(),0x18,120);recordBytes.fill(0xd5);accessBytes.fill(0xd7);const auto beforeClock=clockData;
#ifndef _WIN64
  const std::vector<uint8_t> imageBefore(image.base,image.base+image.size);require(reinterpret_cast<void*(__cdecl*)(uint32_t)>(0x100b4670)(0x42c)==entity,"original allocation");reinterpret_cast<void*(__thiscall*)(void*)>(0x1032c300)(entity);
#else
  sourceEntityZeroStorageCandidate(host,0x42c);const SourceBaseEntityConstructionBindingsCandidate bindings{uintptr_t(entity),uintptr_t(&teamState.base),uintptr_t(&teamState.base.network),uintptr_t(&teamState.vectors),uintptr_t(clockData.data()),uintptr_t(entity+16),uintptr_t(&teamState.base)};teamState=sourceTeamEntityZeroConstructCandidate(bindings,uintptr_t(&teamState),120,[](unsigned,unsigned){});logicalRecord={0xd5d5d5d5,0xd5d5d5d5,0xd5d5d5d5,0xd5d5d5d5};
#endif
  if(mode){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10218a70)(entity+12,activeRecord);
   require(get<uint32_t>(activeRecord,0)==4&&get<uint32_t>(activeRecord,12)==uintptr_t(entity),"actual supplied-record attach writes");
#else
   sourceServerNetworkAttachCandidate(teamState.base.network,&logicalRecord,host);
   require(logicalRecord.flags==4&&logicalRecord.unknownOwner==uintptr_t(entity),"owned supplied-record attach writes");
#endif
  }
  for(unsigned step=0;step<rows.size();++step){const auto& row=rows[step];const auto& v=row.values;std::array<char,192> borrowed;borrowed.fill('x');activeName=borrowed.data()+17+(step%4);std::memcpy(const_cast<char*>(activeName),row.name.c_str(),row.name.size()+1);const auto beforeName=borrowed;events.clear();
#ifndef _WIN64
   put(entity,0x3f4,v[1]);put(entity,0x400,v[2]);entity[0x54]=mode==2?1:0;entity[0x58]=uint8_t(v[3]);
#else
   teamState.slot3f4=v[1];teamState.slot400=v[2];teamState.base.network.deferredScheduled=mode==2?1:0;teamState.base.network.flags4c=uint8_t(v[3]);
#endif
   put(activeRecord,0,v[4]);put<uint32_t>(accessBytes.data()+32+4*recordIndex,0,0xabcdd7d7);
#ifdef _WIN64
   logicalRecord.flags=v[4];
#endif
   auto expectedRecords=recordBytes;auto expectedAccess=accessBytes;
   const std::array<uint32_t,5> header{mode,recordIndex,alignment,step,v[0]};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
#ifndef _WIN64
   bp.entries={0x10233f90,0x1002ac90,0x10141ff0,0x10381bc0};bp.observe=initObserver;bp.configure(true);reinterpret_cast<void(__thiscall*)(void*,const char*,int32_t)>(0x10234560)(entity,activeName,int32_t(v[0]));bp.configure(false);
#else
   sourceTeamEntityInitializeCandidate(teamState,activeName,int32_t(v[0]),host,[](unsigned stage){events.push_back(stage);});
#endif
   require(borrowed==beforeName&&clockData==beforeClock,"borrowed name/clock changed");snapshot(out,mode!=0);
   if(mode){
#ifndef _WIN64
    require(get<uint32_t>(activeRecord,12)==uintptr_t(entity),"genuine attach owner");
#else
    require(logicalRecord.unknownOwner==uintptr_t(entity),"owned attach owner");put(activeRecord,0,logicalRecord.flags);put(activeRecord,4,logicalRecord.serial);put<uint32_t>(activeRecord,8,uint32_t(logicalRecord.networkable));
#endif
    put<uint32_t>(activeRecord,12,0xe104);put<uint32_t>(expectedRecords.data()+32+16*recordIndex,12,0xe104);
   }
   const bool changed=mode==1;
   if(changed){put(expectedRecords.data()+32+16*recordIndex,0,v[4]|0x101u);put<uint16_t>(expectedAccess.data()+32+4*recordIndex,2,0);}
   require(recordBytes==expectedRecords&&accessBytes==expectedAccess,"whole record/accessor arenas including redzones");
   out.write(reinterpret_cast<const char*>(recordBytes.data()),recordBytes.size());out.write(reinterpret_cast<const char*>(accessBytes.data()),accessBytes.size());require(bool(out),"record snapshot");
#ifndef _WIN64
   if(mode)put<uint32_t>(activeRecord,12,uint32_t(uintptr_t(entity)));
   require(std::memcmp(image.base,imageBefore.data(),image.size)==0,"Init changed unrelated server image");realEngine.verify();
#endif
   ++inits;
  }
#ifndef _WIN64
  reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(entity);
#else
  ++releases;std::array<uint8_t,sizeof(teamState)> saved{};std::memcpy(saved.data(),&teamState,saved.size());bool rejected=false;try{sourceTeamEntityInitializeCandidate(teamState,nullptr,0,host,[](unsigned){});}catch(const std::invalid_argument&){rejected=true;}require(rejected&&std::memcmp(saved.data(),&teamState,saved.size())==0,"null name rejected without mutation");
  for(auto& vector:teamState.vectors){vector.count=1;std::memcpy(saved.data(),&teamState,saved.size());rejected=false;try{sourceTeamEntityInitializeCandidate(teamState,"invalid-vector",0,host,[](unsigned){});}catch(const std::invalid_argument&){rejected=true;}require(rejected&&std::memcmp(saved.data(),&teamState,saved.size())==0,"unsupported vector rejected without mutation");vector.count=0;}ownedGuards();
#endif
  require(allocations==1&&releases==1,"initialization storage service balance");
 }
#ifndef _WIN64
 image.verify();realEngine.verify();
#endif
 out.close();require(bool(out),"output close");std::cout<<"{\"constructors\":"<<constructors<<",\"initializations\":"<<inits<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
