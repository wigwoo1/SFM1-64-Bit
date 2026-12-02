// TEST ONLY real constructed server/builtin command setters versus owned x64.
#ifndef _WIN64
#include "game_server_storage_reference_fixture.h"
#include "engine_event_debug_reference_fixture.h"
#include "engine_console_registration_reference_fixture.h"
#else
#include "engine_keyvalues_reference_fixture.h"
#include <filesystem>
#endif
#include "source_game_server_storage_candidate.h"
#include "source_map_whitelist_controls_candidate.h"
std::vector<std::pair<uint32_t,int32_t>> messages;
const std::vector<std::string> values{"0","1","2","3","-2","","text","+2"," 1tail","0x2","0001","2.9","2147483648","-2147483649","0","2"};
#ifndef _WIN64
constexpr uintptr_t pureCommand=0x10621770;uintptr_t pureExit=0;unsigned captures=0;
void capture(unsigned slot,CONTEXT& c){require(slot==0,"actual cleanup capture");auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);if(p==0x10316a00)captureServerExit(0,c);else{require(p==0x10316830&&!pureExit,"actual builtin command cleanup");pureExit=p;PrivateX86BoundaryObserverFixture::returnCdecl(c);}++captures;}
void observeMessage(unsigned slot,CONTEXT& c){require(slot==0,"actual tier0 Msg observation");auto* sp=reinterpret_cast<void*>(c.Esp);auto format=rd<uint32_t>(sp,4);uint32_t id=99;int32_t value=0;
 if(format==0x103477b4)id=0;else if(format==0x10347670){id=1;value=rd<int32_t>(sp,8);}else if(format==0x1034765c){id=2;value=rd<int32_t>(sp,8);}else if(format==0x103476a0)id=3;
 require(id!=99,"no query/client/restart diagnostics in fresh-server setter profile");messages.push_back({id,value});c.EFlags|=0x10000;
}
#else
struct Memory {void* allocate(size_t n){require(n==20480,"native shared backing extent");return ::allocate(n);}void release(void* p){::release(p);}};
using Storage=SourceGameServerStorageCandidate<Memory>;
#endif
int main(int argc,char** argv){try{
 require(argc==4&&std::filesystem::absolute(argv[3]).generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private engine/providers/output or dash/dash/output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"wire opens");unsigned step=0;int32_t expectedLimit=0;
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);
 auto msg=GetProcAddress(providers.tier,"Msg");require(msg,"real Msg export");wr<uint32_t>(image.base,0x31a4d8,uint32_t(uintptr_t(msg)));EngineCRTReferenceFixture runtime(image);EngineConsoleRegistrationReferenceFixture console(image,providers);
 const auto before=std::vector<uint8_t>(image.base,image.base+image.size);
 table[1]=uintptr_t(&serverAllocate);table[5]=uintptr_t(&serverRelease);
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b400)();reinterpret_cast<void(__cdecl*)()>(0x1030b420)();observer.configure(false);}require(captures==2,"both genuine initializers register cleanup");
 auto serverExpected=std::vector<uint8_t>(static_cast<uint8_t*>(serverObject),static_cast<uint8_t*>(serverObject)+serverWindowBytes);
 require(rd<uint32_t>(serverObject,0)==0x10348664&&rd<int32_t>(serverObject,0x104)==0&&rd<int32_t>(image.base,0x60d21c)==0,"actual fresh server and mode defaults");
 require(reinterpret_cast<int(__cdecl*)()>(0x101ce440)()==1&&console.lookup("sv_pure",false)==pureCommand&&console.lookup("SV_PURE",false)==pureCommand,"real public builtin command registration/case lookup");
 const auto commandBefore=std::vector<uint8_t>(reinterpret_cast<uint8_t*>(pureCommand),reinterpret_cast<uint8_t*>(pureCommand)+36);auto* v=*reinterpret_cast<uintptr_t**>(pureCommand);require(v[14]==0x1024e8c0&&rd<uint32_t>(reinterpret_cast<void*>(pureCommand),24)==0x1011cda0,"genuine ConCommand Dispatch and callback identity");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","independent native64 without original runtime inputs");Memory memory;Storage storage(memory);SourceMapWhitelistControlsCandidate<Storage> controls(storage);
 SourceConsoleRegistryCandidate registry;StudioCvarStartupCandidate startup;StudioShutdownServicesCandidate services;SourceConsoleRegistrationOpsCandidate ops{registry,services};
 SourceConsoleRegistrationNodeCandidate find;find.name="find";find.owner=registry.allocateModule();registry.add(find);startup.head=&controls.command;services.cvar=uintptr_t(&registry);startup.fallbackAccess=uintptr_t(&registry);studioRegisterCvarServicesCandidate(services,startup,0,0,ops);
 require(registry.find("SV_PURE")==&controls.command&&uintptr_t(&controls)>UINT32_MAX&&uintptr_t(storage.allocation())>UINT32_MAX&&uintptr_t(&controls.command)>UINT32_MAX,"native fullwidth real owner/backing/registered node");
#endif
 auto snapshot=[&](){
#ifndef _WIN64
  wr<int32_t>(serverExpected.data(),0x104,expectedLimit);require(std::memcmp(serverObject,serverExpected.data(),serverExpected.size())==0,"all original server bytes except independently predicted limit unchanged");
  require(std::memcmp(reinterpret_cast<void*>(pureCommand),commandBefore.data(),36)==0,"all registered command bytes preserved by setters");auto* getter=*static_cast<uintptr_t**>(serverObject);require(getter[5]==0x1012dbe0,"actual primary maxclients virtual slot");int32_t limit=reinterpret_cast<int(__thiscall*)(void*)>(getter[5])(serverObject),mode=rd<int32_t>(image.base,0x60d21c),error=*runtime.errorSlot();
  require(limit==expectedLimit&&live(serverBuffer),"actual setter/getter and buffer liveness");for(size_t i=0;i<serverBufferBytes;++i)require(static_cast<uint8_t*>(serverBuffer)[i]==0xa5,"all original owned bytes preserved");
#else
  int32_t limit=controls.maxClients,mode=controls.pureMode,error=controls.error;require(limit==expectedLimit&&storage.lifetime()==Storage::Life::Active&&storage.liveEntries()==0,"native sole member ownership retained");
  for(size_t i=0;i<20480;++i)require(storage.allocation()[i]==0xa5,"all native backing bytes preserved");
#endif
  emit(out,uint32_t(step++));emit(out,limit);emit(out,mode);emit(out,error);emit(out,uint32_t(messages.size()));for(auto event:messages){emit(out,event.first);emit(out,event.second);}messages.clear();guards();
 };snapshot();
 std::vector<int32_t> limits{INT32_MIN,-65,-1,0,1,2,63,64,65,INT32_MAX};for(int i=1;i<=64;++i)limits.push_back(i);for(int i=64;i>=1;--i)limits.push_back(i);
 for(auto n:limits){expectedLimit=std::max(1,std::min(64,n));
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*,int)>(0x1012da80)(serverObject,n);
#else
  controls.setMaxClients(n);
#endif
  snapshot();}
 for(const auto& value:values){auto line="sv_pure \""+value+"\"";
#ifndef _WIN64
  std::array<uint8_t,0x508> args{};reinterpret_cast<void*(__thiscall*)(void*)>(0x1024f390)(args.data());require(reinterpret_cast<bool(__thiscall*)(void*,const char*,void*)>(0x1024f6f0)(args.data(),line.c_str(),nullptr)&&rd<uint32_t>(args.data(),0)==2,"real tokenizer produces two setter arguments");
  require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(args.data(),0x40c))))==value,"real copied numeric argument");auto argsBefore=args;
  {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(msg)),0,0,0},observeMessage};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*,const void*)>(v[14])(reinterpret_cast<void*>(pureCommand),args.data());observer.configure(false);}require(args==argsBefore,"entire genuine CCommand preserved by actual callback");
#else
  auto args=SourceCommandExecutionCandidate::tokenize(line);require(args.size()==2&&args[1]==value&&registry.find(args[0])==&controls.command,"actual native tokenization and registered node identity");controls.dispatch(args);messages=controls.events;controls.events.clear();
#endif
  snapshot();}
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(0x101ce460)();console.state=2;require(!console.lookup("sv_pure",false),"actual builtin unregistered");reinterpret_cast<void(__cdecl*)()>(pureExit)();reinterpret_cast<void(__cdecl*)()>(serverExit)();
 wr<uint32_t>(serverExpected.data(),0,0x103234b0);for(auto offset:{0x12c,0x130,0x13c})wr<uint32_t>(serverExpected.data(),offset,0);require(std::memcmp(serverObject,serverExpected.data(),serverExpected.size())==0,"complete retired server state");
 std::array<uint8_t,36> retired{};wr<uint32_t>(retired.data(),0,0x103b6cac);wr<uint32_t>(retired.data(),12,0x10348b80);wr<uint32_t>(retired.data(),16,0x10348b88);wr<uint32_t>(retired.data(),24,0x1011cda0);wr<uint32_t>(retired.data(),28,0x101c4bb0);retired[32]=2;require(std::memcmp(reinterpret_cast<void*>(pureCommand),retired.data(),36)==0,"complete independently predicted retired command");console.disconnect();table[1]=uintptr_t(&allocateBoundary);table[5]=uintptr_t(&releaseBoundary);
 auto expected=runtime.stop();std::memcpy(expected.data()+0x60d4e8,serverExpected.data(),serverExpected.size());std::memcpy(expected.data()+0x621770,retired.data(),36);wr<int32_t>(expected.data(),0x60d21c,2);wr<uint32_t>(expected.data(),0x69414c,uint32_t(uintptr_t(console.object)));wr<uint32_t>(expected.data(),0x6a7634,0x10412450);
 // Whole argument constructor lazily initializes the original separator table.
 // Predict its complete256bytes and once flag from the authenticated builder.
 std::memset(expected.data()+0x6a7530,0,256);for(unsigned char c:std::string("{}()':"))wr<uint8_t>(expected.data(),0x6a7530+c,1);wr<uint8_t>(expected.data(),0x6a763d,1);
 require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine outside exact server/command/mode and declared console bindings unchanged");image.verify();providers.verify();
#else
 studioCvarShutdownCandidate(services,ops);require(!registry.find("sv_pure"),"native module unregistered");storage.close();registry.unregisterModule(0);require(registry.head==nullptr,"native borrowed provider retired");
#endif
 require(step==155&&liveCount()==0,"all155states and all selected storage retired");out.close();require(bool(out),"wire closes");std::cout<<"{\"passed\":true,\"states\":155,\"limit_sets\":138,\"pure_sets\":16}\n";
 }catch(const std::exception& e){std::cerr<<"MAP_CONTROLS_FAILED: "<<e.what()<<'\n';return 1;}}
