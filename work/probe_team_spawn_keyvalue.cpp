#define WIN32_LEAN_AND_MEAN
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
#include "source_team_spawn_keyvalue_candidate.h"
#include "source_entity_initial_team_candidate.h"
#include "source_entity_change_team_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T get(const uint8_t* p,size_t offset){T v;std::memcpy(&v,p+offset,sizeof(v));return v;}
template<class T>void put(uint8_t* p,size_t offset,T v){std::memcpy(p+offset,&v,sizeof(v));}
std::array<uint8_t,1024> entity{};
std::array<uint8_t,16> edict{},accessor{};
std::vector<uint32_t> events;
int32_t errorState=0;unsigned warnings=0,atexitCalls=0,outputRegistrations=0;
void notify(){events.insert(events.end(),{1,get<uint32_t>(edict.data(),0),get<uint32_t>(entity.data(),0x1ec),get<uint16_t>(accessor.data(),2)});}
extern "C" void __cdecl ignoredBounds(const char* format,const char* name){require(format&&name,"warning strings");++warnings;}
#ifndef _WIN64
bool setup=true;
void boundary(unsigned slot,CONTEXT& c){
 if(setup){
  if(slot==0){++atexitCalls;PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
  require(slot==1&&c.Ecx==0x10607c78,"unrelated output-name registration owner");
  // Explicitly supplied output-name registration service only. These ten
  // non-key descriptors are never used by this bounded input corpus.
  ++outputRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(c,0);c.Esp+=4;return;
 }
 if(slot==0){PrivateX86BoundaryObserverFixture::returnCdecl(c,uint32_t(uintptr_t(&errorState)));return;}
 require(slot==1&&c.Ecx==uintptr_t(edict.data()),"notification owner");notify();PrivateX86BoundaryObserverFixture::returnCdecl(c,uint32_t(uintptr_t(accessor.data())));
}
void descriptor(uintptr_t row,uint32_t kind,uint32_t offset,uint16_t flags,const char* name,const char* key){
 const auto* p=reinterpret_cast<const uint8_t*>(row);
 require(get<uint32_t>(p,0)==kind&&get<uint32_t>(p,8)==offset&&get<uint16_t>(p,12)==1&&get<uint16_t>(p,14)==flags&&get<uint32_t>(p,32)==(kind==5?4u:1u),"native field descriptor type/offset/size/flags/bytes");
 require(std::strcmp(reinterpret_cast<const char*>(get<uint32_t>(p,4)),name)==0&&std::strcmp(reinterpret_cast<const char*>(get<uint32_t>(p,16)),key)==0,"native field descriptor names");
}
#else
struct Host {
 int32_t team(){return get<int32_t>(entity.data(),0x1ec);}int32_t initialTeam(){return get<int32_t>(entity.data(),0x1e8);}
 uint8_t localNetworkFlag(){return entity[0x54];}bool hasEdict(){return get<uint32_t>(entity.data(),0x18)!=0;}
 void markLocalNetworkDirty(){entity[0x58]|=1;}void markEdictChanged(uint32_t flags){put(edict.data(),0,get<uint32_t>(edict.data(),0)|flags);}
 void resetChangeAccessor(){notify();put<uint16_t>(accessor.data(),2,0);}void setTeam(int32_t v){put(entity.data(),0x1ec,v);}
 void changeTeam(int32_t v){sourceEntityChangeTeamCandidate(*this,v);}
 void setInitialTeam(int32_t v){put(entity.data(),0x1e8,v);}void setDisabled(bool v){entity[0x3ac]=v?1:0;}
 void integerRangeError(){errorState=34;}void warnIgnoredBounds(){++warnings;}
 bool otherBaseKeyValue(const char* key,const char*){
  // Only these absent/non-key names are permitted in this fixture. Other
  // valid base fields need their own implementation and acceptance gate.
  require(sourceEntityKeyEqualCandidate(key,"unknown_fixture_key")||sourceEntityKeyEqualCandidate(key,"m_iTeamNum")||sourceEntityKeyEqualCandidate(key,"m_iInitialTeamNum")||sourceEntityKeyEqualCandidate(key,"m_bDisabled")||sourceEntityKeyEqualCandidate(key,"Enable")||sourceEntityKeyEqualCandidate(key,"")||sourceEntityKeyEqualCandidate(key,"TeamNum "),"unimplemented base key in fixture");return false;
 }
};
#endif
int main(int argc,char** argv){try{
 require(argc==4,"server or -, input, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x70a560);image.seal();
 PrivateX86BoundaryObserverFixture observer{{0x103ebfce,0x1000e750,0,0},boundary};observer.configure(true);
 require(reinterpret_cast<uintptr_t(__cdecl*)()>(0x100c6ab0)()==0x10591380,"actual base metadata initializer");
 require(reinterpret_cast<uintptr_t(__cdecl*)()>(0x102ea5c0)()==0x105eb70c,"actual derived metadata initializer");
 require(atexitCalls==2&&outputRegistrations==10,"metadata external-service counts");
 descriptor(0x10592600,5,0x1e8,14,"m_iInitialTeamNum","TeamNum");descriptor(0x105eb7b4,6,0x3ac,6,"m_bDisabled","StartDisabled");
 require(*reinterpret_cast<uint32_t*>(0x10591380)==0x105918a4&&*reinterpret_cast<uint32_t*>(0x10591384)==138&&*reinterpret_cast<uint32_t*>(0x105eb70c)==0x105eb7b4&&*reinterpret_cast<uint32_t*>(0x105eb710)==7&&*reinterpret_cast<uint32_t*>(0x105eb718)==0x10591380,"original descriptor inheritance");
 // Explicit no-debug-filter configuration. This is fixture data, not a
 // claim that the DLL/application startup has initialized this ConVar.
 std::array<uint8_t,64> debugParent{};put<uint32_t>(debugParent.data(),0x24,0x1043f620);
 *reinterpret_cast<uint32_t*>(0x10607d1c)=0;*reinterpret_cast<uint32_t*>(0x10607d24)=uint32_t(uintptr_t(debugParent.data()));
 *reinterpret_cast<uint32_t*>(0x1070a55c)=0; // Explicit static C-locale path, not inferred live CRT state.
 *reinterpret_cast<uint32_t*>(0x1043c234)=uint32_t(uintptr_t(&ignoredBounds));
 observer.configure(false);setup=false;observer.entries={0x103f27fb,0x10141ff0,0,0};observer.configure(true);
#endif
 std::ifstream input(argv[2],std::ios::binary);std::ofstream out(argv[3],std::ios::binary);require(bool(input)&&bool(out),"streams");
 auto read=[&](auto& v){input.read(reinterpret_cast<char*>(&v),sizeof(v));require(bool(input),"input read");};
 auto text=[&](){uint32_t size;read(size);require(size<8192,"text size");std::string s(size,'\0');input.read(s.data(),size);require(bool(input)&&s.find('\0')==std::string::npos,"input text");return s;};
 uint32_t count;read(count);require(count<50000,"case count");
 for(unsigned n=0;n<count;++n){
  std::array<uint32_t,8> args;read(args);const auto [mode,initial,active,disabled,local,network,dirty,oldError]=args;
  require(mode<3&&disabled<=255&&local<=255&&network<2&&dirty<=255,"case arguments");
  const std::string originalKey=text(),value=text();std::array<char,256> key;key.fill(char(0x6b));require(originalKey.size()<240,"key extent");std::memcpy(key.data(),originalKey.c_str(),originalKey.size()+1);
  auto expectedKey=key;if(!sourceEntityKeyEqualCandidate(key.data(),"mins")&&!sourceEntityKeyEqualCandidate(key.data(),"maxs")){if(char* hash=std::strchr(expectedKey.data(),'#'))*hash=0;}
  entity.fill(0xa5);edict.fill(0xd3);accessor.fill(0xd7);events.clear();warnings=0;errorState=int32_t(oldError);
  put(entity.data(),0x1e8,initial);put(entity.data(),0x1ec,active);entity[0x3ac]=uint8_t(disabled);entity[0x54]=uint8_t(local);entity[0x58]=uint8_t(dirty);
  put<uint32_t>(entity.data(),0x5c,0);put<uint32_t>(entity.data(),0xb0,0);put<uint32_t>(entity.data(),0xdc,0);
#ifndef _WIN64
  put<uint32_t>(entity.data(),0,0x10500354);put<uint32_t>(entity.data(),0x18,network?uint32_t(uintptr_t(edict.data())):0);
#else
  put<uint32_t>(entity.data(),0,0xe1);put<uint32_t>(entity.data(),0x18,network);
#endif
  put(edict.data(),0,0xa5000000u|n);auto before=entity;bool handled;
#ifndef _WIN64
  handled=reinterpret_cast<bool(__thiscall*)(void*,char*,const char*)>(0x100b7010)(entity.data(),key.data(),value.c_str());
  if(mode==2){char second[]="StartDisabled";require(reinterpret_cast<bool(__thiscall*)(void*,char*,const char*)>(0x100b7010)(entity.data(),second,value.c_str()),"second key handled");}
  if(mode)reinterpret_cast<void(__thiscall*)(void*)>(0x100c5310)(entity.data());
#else
  Host host;handled=sourceTeamSpawnKeyValueCandidate(host,key.data(),value.c_str());
  if(mode==2){char second[]="StartDisabled";require(sourceTeamSpawnKeyValueCandidate(host,second,value.c_str()),"second key handled");}
  if(mode)sourceEntityInitialTeamCandidate(host);
#endif
  require(key==expectedKey,"writable key mutation/guards");
  // Assert every raw entity byte except the permitted field/dirty writes;
  // pointer normalization happens strictly after this raw-state assertion.
  for(size_t j=0;j<entity.size();++j)if(!(j>=0x1e8&&j<0x1f0)&&j!=0x3ac&&j!=0x58)require(entity[j]==before[j],"entity guard changed");
  auto canonical=entity;put<uint32_t>(canonical.data(),0,0xe1);put<uint32_t>(canonical.data(),0x18,network);
  const std::array<uint32_t,4> result{handled?1u:0u,uint32_t(errorState),warnings,uint32_t(events.size())};
  out.write(reinterpret_cast<const char*>(args.data()),sizeof(args));out.write(reinterpret_cast<const char*>(result.data()),sizeof(result));out.write(key.data(),key.size());out.write(reinterpret_cast<const char*>(canonical.data()),canonical.size());out.write(reinterpret_cast<const char*>(edict.data()),edict.size());out.write(reinterpret_cast<const char*>(accessor.data()),accessor.size());out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*4));require(bool(out),"write");
 }
 require(input.peek()==std::char_traits<char>::eof(),"trailing input");out.close();require(bool(out),"close");
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 std::cout<<"{\"cases\":"<<count<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
