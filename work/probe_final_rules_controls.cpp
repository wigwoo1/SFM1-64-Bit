#include "source_pending_string_control_candidate.h"
#ifndef _WIN64
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "relocated_private_server_test_fixture.h"
#include "rebased_server_crt_test_fixture.h"
#else
#include <array>
#include <fstream>
#include <iostream>
#include <memory>
void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
template<class T>void emit(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
#endif
#include <filesystem>
constexpr std::array<uint32_t,3> objects{0x10642220,0x106ccfe8,0x106cd040};
constexpr std::array<uint32_t,3> initializers{0x104216b0,0x1042bf30,0x1042bf60};
constexpr std::array<uint32_t,3> exits{0x10435a00,0x10439c20,0x10439c30};
constexpr std::array<uint32_t,3> namePointers{0x104c8a18,0x105067e0,0x10506800};
constexpr std::array<uint32_t,3> defaultPointers{0x1043f6b0,0x105067fc,0x1050681c};
constexpr std::array<uint32_t,3> flags{0x2000,0x2010,0x2010};
const char* defaults[]{"0","RED","BLU"};
const char* changed[]{"1","custom_red_team","custom_blue_team"};
#ifndef _WIN64
RelocatedPrivateServerTestFixture* currentServer=nullptr;
std::vector<uint32_t> cleanups;
void captureFinalControl(unsigned slot,CONTEXT& c){require(slot==0&&cleanups.size()<3,"bounded cleanup observer");auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(p==uintptr_t(currentServer->at(exits[cleanups.size()])),"actual cleanup registration");cleanups.push_back(p);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
#endif
int main(int argc,char** argv){try{
 require(argc==4,"engine/server/output or native '-' arguments required");
 auto output=std::filesystem::absolute(argv[3]).lexically_normal();require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated D output");
#ifndef _WIN64
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture engine(argv[1]);engine.seal();EngineCRTReferenceFixture engineCRT(engine);
 RelocatedPrivateServerTestFixture server(argv[2]);currentServer=&server;RebasedServerCRTTestFixture crt(server);
 require(rd<uint32_t>(server.at(0x106de1b4),0)==0&&rd<uint32_t>(server.at(0x1070240c),0)==0,"genuine pending control/no console domain");
 {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(server.at(0x103ebfce))),0,0,0},captureFinalControl};observer.configure(true);for(auto entry:initializers)reinterpret_cast<void(__cdecl*)()>(server.at(entry))();observer.configure(false);}
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native has no original inputs");
#endif
 std::array<SourcePendingStringControlCandidate,3> values;for(unsigned i=0;i<3;++i)values[i].construct(defaults[i]);
 std::ofstream out(output,std::ios::binary);require(bool(out),"output opens");
 for(unsigned step=0;step<6;++step){
  if(step==1){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,int32_t)>(server.at(0x10386700))(server.at(objects[0]+0x18),1);
#endif
   values[0].set("1");
  }
  if(step==2)for(unsigned i=1;i<3;++i){
#ifndef _WIN64
   auto* receiver=server.at(objects[i]+0x18);auto* vt=*reinterpret_cast<uintptr_t**>(receiver);reinterpret_cast<void(__thiscall*)(void*,const char*)>(vt[3])(receiver,changed[i]);
#endif
   values[i].set(changed[i]);
  }
  if(step==3||step==4){for(unsigned i=1;i<3;++i){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*)>(server.at(0x10386730))(server.at(objects[i]));
#endif
   values[i].set(defaults[i]);}
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,int32_t)>(server.at(0x10386700))(server.at(objects[0]+0x18),1);
#endif
   values[0].set("1");
  }
  if(step==5){
#ifndef _WIN64
   for(size_t i=3;i>0;--i)reinterpret_cast<void(__cdecl*)()>(uintptr_t(cleanups[i-1]))();
#endif
   for(size_t i=3;i>0;--i)values[i-1].retire();
  }
  emit(out,step);
  for(unsigned i=0;i<3;++i){auto& value=values[i];
#ifndef _WIN64
   auto* control=server.at(objects[i]);const auto payload=rd<uint32_t>(control,36);std::array<uint8_t,88> want{};
   wr<uint32_t>(want.data(),0,uint32_t(uintptr_t(server.at(step==5?0x10528e3c:0x10529024))));
   wr<uint32_t>(want.data(),4,i?uint32_t(uintptr_t(server.at(objects[i-1]))):0);
   wr<uint32_t>(want.data(),12,uint32_t(uintptr_t(server.at(namePointers[i]))));
   wr<uint32_t>(want.data(),16,i?rd<uint32_t>(server.at(0x105f728c),0):uint32_t(uintptr_t(server.at(0x104c8a28))));
   wr<uint32_t>(want.data(),20,flags[i]);wr<uint32_t>(want.data(),24,uint32_t(uintptr_t(server.at(0x10529000))));
   wr<uint32_t>(want.data(),28,uint32_t(uintptr_t(control)));wr<uint32_t>(want.data(),32,uint32_t(uintptr_t(server.at(defaultPointers[i]))));
   wr<uint32_t>(want.data(),36,payload);wr<uint32_t>(want.data(),40,value.capacity);wr<float>(want.data(),44,value.number);wr<int32_t>(want.data(),48,value.integer);
   require(std::memcmp(control,want.data(),want.size())==0,"all88actual control bytes/parents/cache/flags/pending links");
   require((payload!=0)==(step!=5),"control payload lifetime");if(payload){auto* p=reinterpret_cast<void*>(uintptr_t(payload));require(live(p)&&block(p).size==value.capacity&&std::memcmp(p,value.bytes.data(),value.capacity)==0,"actual entire string capacity/tail");}
#else
   if(step!=5)require(uintptr_t(value.bytes.data())>UINT32_MAX,"native fullwidth owned string");
#endif
   emit(out,value.stage);emit(out,value.capacity);emit(out,value.number);emit(out,value.integer);emit(out,uint32_t(value.bytes.size()));if(!value.bytes.empty())out.write(reinterpret_cast<const char*>(value.bytes.data()),value.bytes.size());
  }
#ifndef _WIN64
  require(rd<uint32_t>(server.at(0x10702408),0)==uintptr_t(server.at(objects[2]))&&rd<uint32_t>(server.at(0x1070240c),0)==0,"pending head identity and no fake registration");crt.checkThread();guards();server.verify();engine.verify();require(liveCount()==(step==5?2u:5u),"exact CRT and string ownership count");
#endif
 }
#ifndef _WIN64
 auto expected=crt.stop();for(auto object:objects)std::memcpy(expected.data()+object-0x10000000,server.at(object),88);wr<uint32_t>(expected.data(),0x702408,uint32_t(uintptr_t(server.at(objects[2]))));require(std::memcmp(expected.data(),server.base,server.size)==0,"whole final server image except independently checked controls/pending head");auto expectedEngine=engineCRT.stop();require(std::memcmp(expectedEngine.data(),engine.base,engine.size)==0,"whole engine image unchanged outside CRT");guards();
#endif
 out.close();require(bool(out),"output closed");std::cout<<"{\"passed\":true,\"snapshots\":6,\"controls\":3,\"pending_only\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
