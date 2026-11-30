// Private reference composition; original inputs read-only.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
#include "engine_real_filesystem_reference_fixture.h"
#include <filesystem>
#include "skill_config_rules_reference_fixture.h"
std::vector<std::vector<std::string>> deliveries;
void __cdecl commandCallback(const void* args){std::vector<std::string> row;const auto n=rd<uint32_t>(args,0);require(n<16,"bounded argument count");for(unsigned i=0;i<n;++i)row.emplace_back(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(args,0x408+i*4))));deliveries.push_back(row);}
std::vector<uint32_t> callbacks;
void registrationsForExecutor(unsigned slot,CONTEXT& c){require(slot==0&&callbacks.size()<3,"bounded real cleanup registration");callbacks.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));PrivateX86BoundaryObserverFixture::returnCdecl(c);}
std::vector<uint32_t> recorderCleanups;
std::array<unsigned,4> recorderCalls{};
std::vector<std::string> recordedTexts;
void* configFilesystem=nullptr;unsigned configOpens=0;
void captureRecorderCleanup(unsigned slot,CONTEXT& c){
 require(slot==0&&recorderCleanups.size()<2,"bounded authentic cleanup capture");
 recorderCleanups.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));
 PrivateX86BoundaryObserverFixture::returnCdecl(c);
}
void observeRecorder(unsigned slot,CONTEXT& c){
 require(slot<4,"recorder observation slot");++recorderCalls[slot];
 if(slot==0){const auto text=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(text!=0,"ordinary queued recording text is nonnull");recordedTexts.emplace_back(reinterpret_cast<const char*>(uintptr_t(text)));}
 if(slot==2){auto* stack=reinterpret_cast<void*>(c.Esp);require(c.Ecx==uintptr_t(configFilesystem)+4,"real file secondary receiver");require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,0))))=="{*}cfg/skill1.cfg","only selected authored config opened");require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))))=="rb"&&rd<uint32_t>(stack,8)==0,"read-only selected config open");++configOpens;}
 c.EFlags|=0x10000;
}
int main(int argc,char** argv){try{
 require(argc==6,"original engine/private providers/disposable mount");
 const auto root=std::filesystem::canonical(argv[3]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated canonical D mount");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);
 SkillConfigRulesReferenceFixture skill(argv[4],providers);
 NativeMaterialFileSystemFixture filesystem(argv[2]);reinterpret_cast<void(__thiscall*)(void*)>(filesystem.table[12])(filesystem.object);filesystem.add(root.string(),"GAME",0);
 std::array<char,2048> search{};reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(filesystem.table[16])(filesystem.object,"GAME",false,search.data(),int(search.size()));auto paths=std::string(search.data());require(!paths.empty(),"mounted search path");if(paths.back()==';')paths.pop_back();require(paths.find(';')==std::string::npos&&std::filesystem::equivalent(std::filesystem::path(paths),root),"exactly one disposable search path");
 configFilesystem=filesystem.object;wr<uint32_t>(image.base,0x643f20,uint32_t(uintptr_t(filesystem.object)));
 auto clock=GetProcAddress(providers.tier,"Plat_FloatTime");require(clock!=nullptr,"real clock");wr<uint32_t>(image.base,0x31a530,uint32_t(uintptr_t(clock)));
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},captureRecorderCleanup};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10306750)();reinterpret_cast<void(__cdecl*)()>(0x103065f0)();capture.configure(false);}
 require(recorderCleanups==std::vector<uint32_t>{0x10314840,0x10314960},"authentic recorder/overlay callbacks");reinterpret_cast<void(__cdecl*)()>(0x10306610)();
 auto* recorder=reinterpret_cast<void*>(0x103fe6b8);auto* control=reinterpret_cast<void*>(0x104b6290);
 require(rd<uint32_t>(image.base,0x4b56dc)==uintptr_t(recorder)&&rd<uint32_t>(control,0x1c)==uintptr_t(control)&&rd<float>(control,0x2c)==0.0f,"authentic inactive recorder and default overlay");
 std::array<uint8_t,0x668> recorderBefore{};std::memcpy(recorderBefore.data(),recorder,recorderBefore.size());
 for(const auto& a:std::vector<std::pair<uint32_t,const char*>>{{0x1031a484,"?ConMsg@@YAXPBDZZ"},{0x1031a690,"ConDMsg"},{0x1031a610,"ThreadInMainThread"},{0x1031a488,"Plat_IsInDebugSession"},{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4e4,"Warning"},{0x1031a670,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"},{0x1031a674,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"},{0x1031a678,"??0CThreadLocalBase@GenericThreadLocals@@QAE@XZ"},{0x1031a67c,"??1CThreadLocalBase@GenericThreadLocals@@QAE@XZ"}}){auto f=GetProcAddress(providers.tier,a.second);require(f!=nullptr,"actual tier service");wr<uint32_t>(image.base,a.first-0x10000000,uint32_t(uintptr_t(f)));}
 require(reinterpret_cast<bool(__cdecl*)()>(GetProcAddress(providers.tier,"ThreadInMainThread"))(),"actual provider recognizes main thread");
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},registrationsForExecutor};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c900)();reinterpret_cast<void(__cdecl*)()>(0x10307560)();reinterpret_cast<void(__cdecl*)()>(0x1030ca50)();observer.configure(false);}
 require(callbacks==std::vector<uint32_t>{0x10316ff0,0x10314d90,0x10316fd0},"actual buffer and TLS callbacks");reinterpret_cast<void(__cdecl*)()>(0x1030c930)();
 auto* split=reinterpret_cast<void*>(0x103ffaa0);require(reinterpret_cast<int(__thiscall*)(void*)>(0x10083550)(split)==0,"actual lazy TLS slot zero");
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(providers.tier,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto set=reinterpret_cast<void(__thiscall*)(void*,void*)>(GetProcAddress(providers.tier,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"));
 auto* tls=get(reinterpret_cast<void*>(0x103ffab8));require(tls&&live(tls)&&block(tls).size==4,"genuine guarded TLS payload");std::array<uint8_t,4> tlsBefore;std::memcpy(tlsBefore.data(),tls,4);
 require(reinterpret_cast<bool(__thiscall*)(void*)>(0x100832e0)(split),"actual manager initialization");
 std::array<uint32_t,4> clients{};
 for(unsigned i=0;i<4;++i){auto p=rd<uint32_t>(split,4+i*4);clients[i]=p;require(p&&live(reinterpret_cast<void*>(uintptr_t(p)))&&block(reinterpret_cast<void*>(uintptr_t(p))).size==0x18fa0,"real full client owner allocation");
  require(rd<uint8_t>(reinterpret_cast<void*>(uintptr_t(p)),0)==uint8_t(i==0)&&rd<uint8_t>(reinterpret_cast<void*>(uintptr_t(p)),0x1c)==uint8_t(i!=0),"actual primary/secondary flags");
  require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(p)),8)==0x10336d7c,"whole derived constructor final primary vtable");}
 require(!reinterpret_cast<bool(__cdecl*)()>(0x1017da60)(),"actual initialized client state predicate false");
 std::array<uint32_t,4> pools{};
 for(unsigned i=0;i<4;++i){auto* owner=reinterpret_cast<void*>(uintptr_t(clients[i]));const uint32_t pool=clients[i]+8+0x49f8;auto* poolObject=reinterpret_cast<void*>(uintptr_t(pool));
  const auto slab=rd<uint32_t>(poolObject,0x20);pools[i]=slab;auto* memory=reinterpret_cast<void*>(uintptr_t(slab));require(live(memory)&&block(memory).size==0x11c*128+15,"exact nested pool allocation");
  std::vector<uint8_t> expectedPool(0x11c*128+15,0xa5);wr<uint32_t>(expectedPool.data(),0,pool+0x20);wr<uint32_t>(expectedPool.data(),4,pool+0x20);wr<uint32_t>(expectedPool.data(),8,0x11c*128);
  for(unsigned j=0;j<128;++j)wr<uint32_t>(expectedPool.data(),12+j*0x11c,j==127?0:slab+12+(j+1)*0x11c);
  require(std::memcmp(memory,expectedPool.data(),expectedPool.size())==0,"all pool header/free-chain/unused bytes");
  for(size_t at=8+0x4f74;at<8+0x18f74;++at)require(rd<uint8_t>(owner,at)==0,"all10240timestamp records initialized");
 }
 using Factory=void*(__cdecl*)(const char*,int*);auto factory=reinterpret_cast<Factory>(GetProcAddress(providers.standard,"CreateInterface"));int status=-1;auto* console=factory("VEngineCvar007",&status);require(console&&status==0,"actual console provider");auto* cv=*reinterpret_cast<uintptr_t**>(console);require(reinterpret_cast<bool(__thiscall*)(void*,Factory)>(cv[0])(console,factory),"actual Connect");wr<uint32_t>(image.base,0x69414c,uint32_t(uintptr_t(console)));
 std::array<uint8_t,36> command{};
 reinterpret_cast<void*(__thiscall*)(void*,const char*,void(__cdecl*)(const void*),const char*,int,void*)>(0x1024e780)(command.data(),"owned_observe",commandCallback,"owned callback observation",0,nullptr);
 require(rd<uint32_t>(command.data(),0x14)==0,"authored ordinary command genuinely has zero flags");
 require(reinterpret_cast<int(__cdecl*)()>(0x101ce440)()==1,"actual engine module registration");
 auto* found=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"owned_observe");require(found==command.data(),"actual registered FindCommand identity");
 auto* overlayFound=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[15])(console,"cl_showdemooverlay");require(overlayFound==control,"actual registered overlay FindVar identity");
 std::array<uint8_t,88> controlBefore{};std::memcpy(controlBefore.data(),control,controlBefore.size());
 auto* execCommand=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"exec");require(execCommand==reinterpret_cast<void*>(0x10635300)&&rd<uint32_t>(execCommand,0x14)==0&&rd<uint32_t>(execCommand,0x18)==0x10145410,"original exec registration/flags/callback");std::array<uint8_t,36> execBefore{};std::memcpy(execBefore.data(),execCommand,36);
 skill.registerSkill(console);require(skill.lookup()==-1,"no fabricated processed-skill entry");
 const auto commandBefore=command;std::vector<std::vector<uint8_t>> clientBefore;for(auto p:clients)clientBefore.emplace_back(reinterpret_cast<uint8_t*>(uintptr_t(p)),reinterpret_cast<uint8_t*>(uintptr_t(p))+0x18fa0);
 auto* engineObject=reinterpret_cast<void*>(0x10402a1c);auto* engineTable=*reinterpret_cast<uintptr_t**>(engineObject);require(engineTable[0x94/4]==0x1012a980&&engineTable[0x98/4]==0x101e5570,"actual queue and execute interface targets");
 reinterpret_cast<void(__thiscall*)(void*,const char*)>(engineTable[0x94/4])(engineObject,"OWNED_OBSERVE tail\n");
 reinterpret_cast<void(__cdecl*)(int,const char*,int)>(0x10144440)(4,"owned_observe delayed\n",2);
 const std::vector<std::vector<std::string>> immediate{{"OWNED_OBSERVE","tail"},{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"}};
 auto finalHistory=immediate;finalHistory.push_back({"owned_observe","delayed"});
 const std::array<std::vector<std::vector<std::string>>,3> expectedHistory{immediate,immediate,finalHistory};
 std::array<uint8_t,4> executorTLS;std::memcpy(executorTLS.data(),tls,4);
 PrivateX86BoundaryObserverFixture recordingObserver{{0x10063540,0x10063880,0x10152578,0x100acd50},observeRecorder};recordingObserver.configure(true);
 std::ofstream wire(argv[5],std::ios::binary);require(bool(wire),"wire opens");
 auto snapshot=[&](){
  for(unsigned i=0;i<5;++i){auto* buffer=image.base+0x6297b0+i*0x2554;emit(wire,rd<uint32_t>(buffer,0x2034));emit(wire,rd<uint32_t>(buffer,0x2020));}
  emit(wire,uint32_t(deliveries.size()));for(const auto& row:deliveries){emit(wire,uint32_t(row.size()));for(const auto& arg:row)text(wire,arg);}
  emit(wire,uint32_t(recordedTexts.size()));for(const auto& s:recordedTexts)text(wire,s);emit(wire,uint32_t(configOpens));
  emit(wire,rd<int32_t>(skill.server.at(0x106383bc),0));auto* object=skill.server.at(0x10638418);auto n=rd<uint32_t>(object,0x54);emit(wire,n);
  auto* rows=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(object,0x48)));auto resolve=reinterpret_cast<const char*(__thiscall*)(void*,uint16_t)>(skill.server.at(0x1038a600));
  for(unsigned i=0;i<n;++i){text(wire,resolve(static_cast<uint8_t*>(object)+12,rd<uint16_t>(rows,i*12)));text(wire,resolve(static_cast<uint8_t*>(object)+12,rd<uint16_t>(rows,i*12+2)));emit(wire,rd<int32_t>(rows,i*12+4));}
 };
 size_t composedLive=0;
 for(unsigned pass=0;pass<3;++pass){
  if(pass==0){skill.invoke(true);require(skill.lookup()==0&&rd<int>(skill.server.at(0x106383bc),0)==1,"actual processed entry and effective skill1");}
  else{if(pass==1){auto before=deliveries;auto hooks=recordedTexts;auto opens=configOpens;auto ticks=rd<uint32_t>(image.base,0x6297b0+0x2034);skill.invoke(false);require(before==deliveries&&hooks==recordedTexts&&opens==configOpens&&rd<uint32_t>(image.base,0x6297b0+0x2034)==ticks,"nonforced existing key skips config and executor");snapshot();}reinterpret_cast<void(__thiscall*)(void*)>(engineTable[0x98/4])(engineObject);}

  require(deliveries==expectedHistory[pass],"exact callback history and delayed tick delivery");
  for(unsigned i=0;i<5;++i){auto* buffer=image.base+0x6297b0+i*0x2554;require(rd<uint32_t>(buffer,0x2034)==pass+1&&rd<uint8_t>(buffer,0x2048)==0,"all five buffer ticks/processing flags");require(rd<uint32_t>(buffer,0x2020)==((i==4&&pass<2)?1u:0u),"pending delayed queue count");}
  require(std::memcmp(execCommand,execBefore.data(),36)==0,"exec command bytes unchanged");require(command==commandBefore,"registered command storage untouched by execution");
  for(unsigned i=0;i<4;++i)require(std::memcmp(reinterpret_cast<void*>(uintptr_t(clients[i])),clientBefore[i].data(),clientBefore[i].size())==0,"all client bytes unchanged by command execution");
  require(std::memcmp(tls,executorTLS.data(),4)==0,"all split TLS bytes restored");require(rd<uint32_t>(image.base,0x635254)==0&&rd<uint32_t>(image.base,0x635258)==0,"queue lock fully released");skill.check();skill.checkProcessed();if(pass==0)composedLive=liveCount();else require(liveCount()==composedLive,"composed owners remain stable after first helper execution");
  require(std::memcmp(recorder,recorderBefore.data(),recorderBefore.size())==0&&std::memcmp(control,controlBefore.data(),controlBefore.size())==0,"whole recorder/control bytes preserved by queued commands");
  require(recorderCalls[0]==(pass<2?4u:5u)&&recorderCalls[1]==recorderCalls[0]&&recorderCalls[3]==0,"each delivered ordinary command reaches real inactive recorder; no demo writer");
  // Inner dispatch reuses buffer+204C. The outer executor reads that same
  // CCommand after exec returns: the last config line is observed twice.
  const std::vector<std::string> allTexts{"OWNED_OBSERVE tail","owned_observe cfg-first","owned_observe cfg-second \"two words\"","owned_observe cfg-second \"two words\"","owned_observe delayed"};
  const auto n=pass<2?4u:5u;require(recordedTexts==std::vector<std::string>(allTexts.begin(),allTexts.begin()+n),"exact nested recording hook text/order including shared-tokenizer reuse");require(configOpens==1,"one real config read-only open");filesystem.verify();
  require(rd<uint8_t>(image.base,0x4b56d4)==0&&rd<uint32_t>(image.base,0x4b56d8)==0,"overlay guard restored and disabled");guards();image.verify();providers.verify();snapshot();
 }
 wire.close();require(bool(wire),"wire closes");
 recordingObserver.configure(false);
 skill.stop();require(liveCount()==16,"all additional server owners retired before prior engine retirement");
 reinterpret_cast<void(__cdecl*)()>(0x101ce460)();
 require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"exec"),"original exec unregistered");reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[2]))();require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[15])(console,"cl_showdemooverlay"),"overlay unregistered with module");require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"owned_observe"),"actual module unregistration");reinterpret_cast<void(__thiscall*)(void*)>(0x1024e8b0)(command.data());reinterpret_cast<void(__thiscall*)(void*)>(cv[4])(console);reinterpret_cast<void(__thiscall*)(void*)>(cv[1])(console);
 const auto activeOwners=liveCount();require(activeOwners==16,"four client owners plus four nested pool slabs");guards();image.verify();
 reinterpret_cast<void(__thiscall*)(void*)>(0x10083730)(split);
 for(unsigned i=0;i<4;++i){require(rd<uint32_t>(split,4+i*4)==0,"actual manager slot cleared");require(!live(reinterpret_cast<void*>(uintptr_t(clients[i]))),"client owner retired");}
 for(auto slab:pools)require(!live(reinterpret_cast<void*>(uintptr_t(slab))),"each nested pool owner retired");
 require(liveCount()==8,"nested pool/client owners balanced after actual shutdown");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[0]))();set(reinterpret_cast<void*>(0x103ffab8),nullptr);release(tls);reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[1]))();reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[1]))();reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[0]))();require(rd<uint32_t>(control,0x24)==0,"overlay string retired");runtime.stop();require(liveCount()==0,"all owners retired");providers.verify();image.verify();guards();
 std::cout<<"{\"passed\":true,\"real_client_owners\":4,\"nested_pools\":4,\"commands_dispatched\":4,\"executor_calls\":3,\"recorder_calls\":5,\"demo_writer_calls\":0,\"config_opens\":1,\"helper_calls\":2,\"skip_verified\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
