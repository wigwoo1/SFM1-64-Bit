// TEST ONLY real config+final pre-entity composition after actual Init.
// TEST ONLY actual late final Init with full native-comparable lifecycle.
// TEST ONLY genuine started public rules creation profile.
// TEST ONLY mechanical public-entry composition of frozen final probe.
// Private reference composition; original inputs read-only.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
#include "engine_real_filesystem_reference_fixture.h"
#include <filesystem>
#include "started_public_rules_reference_fixture.h"
#include "engine_event_debug_reference_fixture.h"
#include "unified_final_team_services_test_fixture.h"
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
 if(slot==2){auto* stack=reinterpret_cast<void*>(c.Esp);require(c.Ecx==uintptr_t(configFilesystem)+4,"real file secondary receiver");require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,0))))==(configOpens==0?"{*}cfg/skill1.cfg":configOpens==1?"{*}cfg/listenserver.cfg":configOpens==2?"{*}cfg/owned_map.cfg":"{*}cfg/skill1.cfg"),"only selected authored config opened");require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))))=="rb"&&rd<uint32_t>(stack,8)==0,"read-only selected config open");++configOpens;}
 c.EFlags|=0x10000;
}
#include "started_public_rules_snapshot_test_fixture.h"
#include "final_rules_observation_test_fixture.h"
#include "public_rules_table_runtime_test_fixture.h"
#include "started_public_rules_reference_cache_fixture.h"
#include "final_rules_init_reference_observation_fixture.h"
#include "combined_preentity_reference_observation_fixture.h"
uint32_t roundEventCleanup=0;
void captureRoundEvent(unsigned slot,CONTEXT& c){require(slot==0&&!roundEventCleanup,"one empty manager cleanup");roundEventCleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(roundEventCleanup==0x10317540,"actual manager cleanup");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
int main(int argc,char** argv){try{
 require(argc==7,"original engine/private providers/disposable mount");
 const auto root=std::filesystem::canonical(argv[3]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated canonical D mount");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);

 NativeMaterialFileSystemFixture filesystem(argv[2]);reinterpret_cast<void(__thiscall*)(void*)>(filesystem.table[12])(filesystem.object);filesystem.add(root.string(),"GAME",0);
 std::array<char,2048> search{};reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(filesystem.table[16])(filesystem.object,"GAME",false,search.data(),int(search.size()));auto paths=std::string(search.data());require(!paths.empty(),"mounted search path");if(paths.back()==';')paths.pop_back();require(paths.find(';')==std::string::npos&&std::filesystem::equivalent(std::filesystem::path(paths),root),"exactly one disposable search path");
 configFilesystem=filesystem.object;wr<uint32_t>(image.base,0x643f20,uint32_t(uintptr_t(filesystem.object)));
 {std::ifstream predicted(argv[6],std::ios::binary);roundExtraExpected.assign(std::istreambuf_iterator<char>(predicted),{});}
 {PrivateX86BoundaryObserverFixture eventInit{{0x102de494,0,0,0},captureRoundEvent};eventInit.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030d430)();eventInit.configure(false);}
 {auto diagnosticExport=GetProcAddress(providers.tier,"?DevMsg@@YAXPBDZZ");require(diagnosticExport,"actual engine missing-event diagnostic export");wr<uint32_t>(image.base,0x31a4d4,uint32_t(uintptr_t(diagnosticExport)));}
 
 FinalRulesReferenceFixture inherited(argv[4],providers,filesystem.object);inherited.crt.bind(0x10635cd4,0x106443c8);setupFinalTeams(inherited,image);const auto schemaBaseline=liveCount();EngineEventDebugReferenceFixture eventDebug(image,runtime);eventDebug.construct(0);eventDebug.construct(1);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();require(reinterpret_cast<int(__thiscall*)(void*,const char*)>(0x101754c0)(reinterpret_cast<void*>(0x106443c8),"owned.events")==5,"five authored event schemas loaded");const auto schemaOwnerCount=liveCount()-schemaBaseline;
 try{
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
 for(unsigned i=0;i<4;++i){auto* clientOwner=reinterpret_cast<void*>(uintptr_t(clients[i]));const uint32_t pool=clients[i]+8+0x49f8;auto* poolObject=reinterpret_cast<void*>(uintptr_t(pool));
  const auto slab=rd<uint32_t>(poolObject,0x20);pools[i]=slab;auto* memory=reinterpret_cast<void*>(uintptr_t(slab));require(live(memory)&&block(memory).size==0x11c*128+15,"exact nested pool allocation");
  std::vector<uint8_t> expectedPool(0x11c*128+15,0xa5);wr<uint32_t>(expectedPool.data(),0,pool+0x20);wr<uint32_t>(expectedPool.data(),4,pool+0x20);wr<uint32_t>(expectedPool.data(),8,0x11c*128);
  for(unsigned j=0;j<128;++j)wr<uint32_t>(expectedPool.data(),12+j*0x11c,j==127?0:slab+12+(j+1)*0x11c);
  require(std::memcmp(memory,expectedPool.data(),expectedPool.size())==0,"all pool header/free-chain/unused bytes");
  for(size_t at=8+0x4f74;at<8+0x18f74;++at)require(rd<uint8_t>(clientOwner,at)==0,"all10240timestamp records initialized");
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
 inherited.registerControls(console);
 const auto commandBefore=command;std::vector<std::vector<uint8_t>> clientBefore;for(auto p:clients)clientBefore.emplace_back(reinterpret_cast<uint8_t*>(uintptr_t(p)),reinterpret_cast<uint8_t*>(uintptr_t(p))+0x18fa0);
 auto* queueEngineObject=reinterpret_cast<void*>(0x10402a1c);auto* queueEngineTable=*reinterpret_cast<uintptr_t**>(queueEngineObject);require(queueEngineTable[0x94/4]==0x1012a980&&queueEngineTable[0x98/4]==0x101e5570,"actual queue and execute interface targets");
 require(!reinterpret_cast<bool(__thiscall*)(void*)>(queueEngineTable[2])(queueEngineObject),"genuine default nondedicated state");
 StartedPublicRulesReferenceCache started(inherited,argv[2]);std::ofstream startedWire(std::string(argv[5])+".started.bin",std::ios::binary);require(bool(startedWire),"started wire opens");started.snapshot(startedWire,0);started.start();started.snapshot(startedWire,1);
 PublicRulesCreationTableReference publicCreation(inherited,providers);std::ofstream publicationWire(std::string(argv[5])+".publication.bin",std::ios::binary);require(bool(publicationWire),"publication wire opens");publicCreation.snapshot(publicationWire,0);
 PrivateX86BoundaryObserverFixture recordingObserver{{0x10063540,0x10063880,0x10152578,uint32_t(uintptr_t(inherited.server.at(0x103ec50e)))},observeFinalInitRecorder};recordingObserver.configure(true);
 std::array<uint8_t,4> executionTLS{};std::memcpy(executionTLS.data(),tls,4);
 finalTeamWire.open(std::string(argv[5])+".teams.bin",std::ios::binary);indexHistory.open(std::string(argv[5])+".team-index.local.bin",std::ios::binary);for(auto value:{0u,0u,1u})emit(finalTeamWire,value);std::ofstream serviceWire(std::string(argv[5])+".services.bin",std::ios::binary);std::ofstream wire(argv[5],std::ios::binary);require(bool(wire),"wire opens");uintptr_t rulesIdentity=0;
 finalSnapshot(wire,0,inherited,image,rulesIdentity);finalServiceSnapshot(serviceWire,0,inherited);
 constructing=true;inherited.construct();constructing=false;started.snapshot(startedWire,2);publicCreation.snapshot(publicationWire,1);publicCreation.query[0]='X';require(entryResults==std::vector<uint32_t>({0,1,2,3})&&accessorTrace.size()==7&&randomRequests==8192,"full real team creation history");managerSnapshot(finalTeamWire,0);rulesIdentity=uintptr_t(inherited.rules);finalSnapshot(wire,1,inherited,image,rulesIdentity);finalServiceSnapshot(serviceWire,1,inherited);
 require(deliveries==std::vector<std::vector<std::string>>{{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"}},"whole constructor synchronously executes skill config");
 require(configOpens==1&&recorderCalls[0]==3&&recorderCalls[1]==3&&recorderCalls[3]==0,"one skill file and authentic inactive recording hooks");
 for(unsigned i=0;i<5;++i){auto* b=image.base+0x6297b0+i*0x2554;require(rd<uint32_t>(b,0x2034)==1&&rd<uint8_t>(b,0x2048)==0&&rd<uint32_t>(b,0x2020)==uint32_t(i==4?2:0),"constructor queue ticks and one deferred config");}
 auto* queue=image.base+0x6297b0+4*0x2554;auto head=rd<uint32_t>(queue,0x2014);require(head&&head!=rd<uint32_t>(queue,0x2018),"one actual pending queue node");auto* node=reinterpret_cast<void*>(uintptr_t(head));auto offset=rd<uint32_t>(node,4);require(std::string(reinterpret_cast<const char*>(queue+offset))=="exec listenserver.cfg"&&rd<uint32_t>(node,0)==1&&rd<uint32_t>(node,12)==0&&rd<uint32_t>(node,16)!=0,"original chooses and defers genuine listenserver default");
 std::ofstream initStates(std::string(argv[5])+".init-states.bin",std::ios::binary),initCalls(std::string(argv[5])+".init-calls.bin",std::ios::binary);require(bool(initStates)&&bool(initCalls),"Init observation streams open");
 finalSnapshot(initStates,1,inherited,image,rulesIdentity);
 recordingObserver.configure(false);recordingObserver.entries[3]=uint32_t(uintptr_t(inherited.server.at(0x101505e0)));observingFinalInit=true;recordingObserver.configure(true);
 auto* initTable=*reinterpret_cast<uintptr_t**>(inherited.rules);require(initTable[1]==uintptr_t(inherited.server.at(0x101505e0)),"actual final virtual4 Init target");
 require(reinterpret_cast<bool(__thiscall*)(void*)>(initTable[1])(inherited.rules),"actual full final Init succeeds");
 recordingObserver.configure(false);observingFinalInit=false;recordingObserver.entries[3]=0x100acd50;recordingObserver.configure(true);
 require(finalInitPhase==4&&finalInitTrace.size()==4,"whole original Init/thunk/helper/return observed");for(const auto& row:finalInitTrace)for(auto value:row)emit(initCalls,value);
 inherited.check();finalSnapshot(initStates,2,inherited,image,rulesIdentity);initStates.close();initCalls.close();require(bool(initStates)&&bool(initCalls),"Init streams close");
 std::ofstream preEntityOut(std::string(argv[5])+".preentity.bin",std::ios::binary);require(bool(preEntityOut),"original pre-entity wire opens");combinedPreEntityTrace.reserve(14);
 recordingObserver.configure(false);const auto previousEntries=recordingObserver.entries;const auto previousObserver=recordingObserver.observe;
 recordingObserver.entries={uint32_t(uintptr_t(started.module)+0x1f10),uint32_t(uintptr_t(started.module)+0x2080),uint32_t(uintptr_t(inherited.server.at(0x1002ac90))),0};recordingObserver.observe=&observeCombinedPreEntity;recordingObserver.configure(true);
 reinterpret_cast<void(__cdecl*)(void*)>(inherited.server.at(0x10163360))(inherited.server.at(0x1039f6c0));
 recordingObserver.configure(false);recordingObserver.entries=previousEntries;recordingObserver.observe=previousObserver;recordingObserver.configure(true);
 require(combinedPreEntityTrace.size()==14,"actual two-root dispatcher entry count");for(const auto& row:combinedPreEntityTrace)for(auto value:row)emit(preEntityOut,value);preEntityOut.close();require(bool(preEntityOut),"original pre-entity wire closes");
 for(auto* part:started.parts){require(rd<uint32_t>(part,0xd4)==0x90006,"actual two callback frames retired per section");for(unsigned i=0;i<32;++i)require(rd<uint32_t>(part,0xc+4*i)==0,"all actual original frame slots empty");}
 inherited.check();started.verify();

 require(configOpens==4&&recorderCalls[0]==10&&recorderCalls[1]==10&&recorderCalls[3]==0,"forced Init executes pending listen/map then second skill config");
 for(unsigned i=0;i<5;++i){auto* b=image.base+0x6297b0+i*0x2554;require(rd<uint32_t>(b,0x2034)==2&&rd<uint32_t>(b,0x2020)==0&&rd<uint8_t>(b,0x2048)==0,"Init drains actual pending queue and advances one tick");}
 reinterpret_cast<void(__thiscall*)(void*)>(queueEngineTable[0x98/4])(queueEngineObject);
 require(deliveries==std::vector<std::vector<std::string>>{{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"},{"owned_observe","listen-config"},{"owned_observe","map-config"},{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"}},"deferred authored listen config executes on next pass");
 require(recordedTexts==std::vector<std::string>{"owned_observe cfg-first","owned_observe cfg-second \"two words\"","owned_observe cfg-second \"two words\"","owned_observe listen-config","owned_observe listen-config","owned_observe map-config","owned_observe map-config","owned_observe cfg-first","owned_observe cfg-second \"two words\"","owned_observe cfg-second \"two words\""},"exact original shared-command recording sequence");
 require(configOpens==4&&recorderCalls[0]==10&&recorderCalls[1]==10&&recorderCalls[3]==0,"two read-only configs and no demo writer");
 for(unsigned i=0;i<5;++i){auto* b=image.base+0x6297b0+i*0x2554;require(rd<uint32_t>(b,0x2034)==3&&rd<uint8_t>(b,0x2048)==0&&rd<uint32_t>(b,0x2020)==0,"all buffers drained and ticks exact");}
 require(command==commandBefore&&std::memcmp(execCommand,execBefore.data(),36)==0,"all registered command bytes unchanged");
 for(unsigned i=0;i<4;++i)require(std::memcmp(reinterpret_cast<void*>(uintptr_t(clients[i])),clientBefore[i].data(),clientBefore[i].size())==0,"all client bytes unchanged");

 require(std::memcmp(tls,executionTLS.data(),4)==0&&std::memcmp(recorder,recorderBefore.data(),recorderBefore.size())==0&&std::memcmp(control,controlBefore.data(),controlBefore.size())==0,"TLS/recorder/control bytes restored");
 require(rd<uint32_t>(image.base,0x635254)==0&&rd<uint32_t>(image.base,0x635258)==0,"queue lock released");inherited.check();filesystem.verify();guards();image.verify();providers.verify();
 started.snapshot(startedWire,3);finalSnapshot(wire,2,inherited,image,rulesIdentity);finalServiceSnapshot(serviceWire,2,inherited);publicCreation.snapshot(publicationWire,2);
 require(middleObservationPhase==13&&middleLookupCalls==1&&recordRequests==4,"whole real empty-team recount observations");
 recordingObserver.configure(false);checkFinalSubscriptions(inherited.rules);inherited.stop();checkFinalSubscriptions(nullptr);started.snapshot(startedWire,5);started.closeCollections();started.snapshot(startedWire,6);startedWire.close();require(bool(startedWire),"started wire closes");started.stop();publicCreation.snapshot(publicationWire,3);stopFinalTeams(inherited,image,recordingObserver);publicCreation.stop();publicCreation.snapshot(publicationWire,4);publicationWire.close();require(bool(publicationWire),"publication wire closes");inherited.crt.stop();finalSnapshot(wire,3,inherited,image,rulesIdentity);finalServiceSnapshot(serviceWire,3,inherited);wire.close();serviceWire.close();require(bool(wire)&&bool(serviceWire),"wire closes");require(liveCount()==16+schemaOwnerCount+6,"server teardown leaves engine debug controls and existing client owners");
 reinterpret_cast<void(__cdecl*)()>(0x101ce460)();
 require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"exec"),"original exec unregistered");reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[2]))();require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[15])(console,"cl_showdemooverlay"),"overlay unregistered with module");require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[14])(console,"owned_observe"),"actual module unregistration");reinterpret_cast<void(__thiscall*)(void*)>(0x1024e8b0)(command.data());reinterpret_cast<void(__thiscall*)(void*)>(cv[4])(console);reinterpret_cast<void(__thiscall*)(void*)>(cv[1])(console);
 const auto activeOwners=liveCount();require(activeOwners==16+schemaOwnerCount+6,"client owners plus debug controls");guards();image.verify();
 reinterpret_cast<void(__thiscall*)(void*)>(0x10083730)(split);
 for(unsigned i=0;i<4;++i){require(rd<uint32_t>(split,4+i*4)==0,"actual manager slot cleared");require(!live(reinterpret_cast<void*>(uintptr_t(clients[i]))),"client owner retired");}
 for(auto slab:pools)require(!live(reinterpret_cast<void*>(uintptr_t(slab))),"each nested pool owner retired");
 require(liveCount()==8+schemaOwnerCount+6,"clients retired leaving other engine owners");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[0]))();set(reinterpret_cast<void*>(0x103ffab8),nullptr);release(tls);reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[1]))();reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[1]))();reinterpret_cast<void(__cdecl*)()>(uintptr_t(recorderCleanups[0]))();require(rd<uint32_t>(control,0x24)==0,"overlay string retired");reinterpret_cast<void(__cdecl*)()>(uintptr_t(roundEventCleanup))();reinterpret_cast<void(__cdecl*)()>(0x10317510)();reinterpret_cast<void(__cdecl*)()>(0x10317500)();require(rd<uint32_t>(reinterpret_cast<void*>(0x106444f0),36)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x10644370),36)==0,"engine debug payloads retired");runtime.stop();require(liveCount()==0,"all owners retired");providers.verify();image.verify();guards();
 std::cout<<"{\"passed\":true,\"factory_owner_bytes\":2316,\"teams\":4,\"subscriptions\":5,\"commands_dispatched\":6,\"config_opens\":4,\"recorder_calls\":10}\n";
 }catch(const std::exception& first){std::cerr<<"FIRST_COMPOSITION_FAILURE: "<<first.what()<<std::endl;TerminateProcess(GetCurrentProcess(),95);throw;}
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
