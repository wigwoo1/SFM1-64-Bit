#define WIN32_LEAN_AND_MEAN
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
#include "source_entity_change_team_candidate.h"
#include "source_entity_initial_team_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
std::array<uint8_t,0x400> entity{};
std::array<uint8_t,16> edict{},accessor{};
std::vector<uint32_t> events;
template<class T>T get(const uint8_t* p,size_t offset){T v;std::memcpy(&v,p+offset,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t offset,T v){std::memcpy(p+offset,&v,sizeof(v));}
void notify(){events.insert(events.end(),{1,get<uint32_t>(edict.data(),0),get<uint32_t>(entity.data(),0x1ec),get<uint16_t>(accessor.data(),2)});}
#ifndef _WIN64
std::array<uintptr_t,128> table{};
void boundary(unsigned slot,CONTEXT& c){
 require(slot==0&&c.Ecx==uintptr_t(edict.data()),"notification accessor owner");notify();PrivateX86BoundaryObserverFixture::returnCdecl(c,uint32_t(uintptr_t(accessor.data())));
}
#else
struct Host {
 int32_t team(){return get<int32_t>(entity.data(),0x1ec);}int32_t initialTeam(){return get<int32_t>(entity.data(),0x1e8);}
 uint8_t localNetworkFlag(){return entity[0x54];}bool hasEdict(){return get<uint32_t>(entity.data(),0x18)!=0;}
 void markLocalNetworkDirty(){entity[0x58]|=1;}
 void markEdictChanged(uint32_t flags){put(edict.data(),0,get<uint32_t>(edict.data(),0)|flags);}
 void resetChangeAccessor(){notify();put<uint16_t>(accessor.data(),2,0);}
 void setTeam(int32_t value){put(entity.data(),0x1ec,value);}
 void changeTeam(int32_t value){sourceEntityChangeTeamCandidate(*this,value);}
};
#endif
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();table[0x17c/4]=0x100c11c0;PrivateX86BoundaryObserverFixture observer{{0x10141ff0,0,0,0},boundary};observer.configure(true);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(unsigned mode=0;mode<2;++mode)for(int32_t requested:{INT32_MIN,-1,0,1,2,3,INT32_MAX})for(int32_t active:{-1,0,1,2,3})for(unsigned local:{0u,1u,2u,255u})for(unsigned network=0;network<2;++network)for(unsigned flags:{0u,2u,255u}){
  entity.fill(0xa5);edict.fill(0xd3);accessor.fill(0xd7);events.clear();
  put(entity.data(),0x1e8,requested);put(entity.data(),0x1ec,active);entity[0x54]=uint8_t(local);entity[0x58]=uint8_t(flags);
  put<uint32_t>(entity.data(),0xb0,0);put<uint32_t>(entity.data(),0xdc,0); // No model/targetname: reject unsupported base-Spawn services.
#ifndef _WIN64
  put(entity.data(),0,uintptr_t(table.data()));put(entity.data(),0x18,network?uintptr_t(edict.data()):uintptr_t(0));
#else
  put<uint32_t>(entity.data(),0,0xe1);put<uint32_t>(entity.data(),0x18,network);
#endif
  const uint32_t oldEdict=0xa5000000u|uint32_t(cases);put(edict.data(),0,oldEdict);
  auto expectedEntity=entity;auto expectedEdict=edict;auto expectedAccessor=accessor;
  const bool invoke=mode==0||requested!=0,changed=invoke&&active!=requested,notification=changed&&!local&&network;
  if(changed){put(expectedEntity.data(),0x1ec,requested);if(local)expectedEntity[0x58]|=1;else if(network){put(expectedEdict.data(),0,oldEdict|0x101u);put<uint16_t>(expectedAccessor.data(),2,0);}}
#ifndef _WIN64
  if(mode==0)reinterpret_cast<void(__thiscall*)(void*,int32_t)>(0x100c11c0)(entity.data(),requested);
  else reinterpret_cast<void(__thiscall*)(void*)>(0x100c5310)(entity.data());
#else
  Host host;if(mode==0)host.changeTeam(requested);else sourceEntityInitialTeamCandidate(host);
#endif
  require(entity==expectedEntity&&edict==expectedEdict&&accessor==expectedAccessor,"complete team/state/guard mismatch");
  const std::vector<uint32_t> expectedEvents=notification?std::vector<uint32_t>{1,oldEdict|0x101u,uint32_t(active),0xd7d7}:std::vector<uint32_t>{};require(events==expectedEvents,"notification order/data mismatch");
  auto canonical=entity;put<uint32_t>(canonical.data(),0,0xe1);put<uint32_t>(canonical.data(),0x18,network); // Only declared fixture identity pointers normalized.
  const std::array<uint32_t,7> row{mode,uint32_t(requested),uint32_t(active),local,flags,network,uint32_t(events.size())};out.write(reinterpret_cast<const char*>(row.data()),28);out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(edict.data()),edict.size());out.write(reinterpret_cast<const char*>(accessor.data()),accessor.size());out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*4));require(bool(out),"write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
