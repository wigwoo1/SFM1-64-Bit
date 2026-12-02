// TEST ONLY real app callback/activation owners and reporting ledger vs owned64.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include <filesystem>
#ifdef _WIN64
#include "source_startup_reporting_ledger_candidate.h"
#endif
#ifndef _WIN64
const std::array<unsigned,6> callbackOffsets{{0x30,0x44,0x58,0x6c,0x80,0x94}};
const std::array<unsigned,6> callbackIds{{113,332,331,304,702,1201}};
const std::array<uint32_t,6> callbackMethods{{0x10083a50,0x10083b40,0x10083b90,0x10083c00,0x10083c90,0x101b3b10}};
HMODULE steam=nullptr;unsigned registered=0,unregistered=0,inits=0,initReturns=0,clients=0,clientReturns=0,shutdowns=0,captured=0;std::array<uint32_t,2> cleanups{};
enum class CallbackPhase {Idle,RegisterReturn,UnregisterReturn,InitReturn,ClientReturn};CallbackPhase callbackPhase=CallbackPhase::Idle;unsigned pendingCallback=0;uint32_t clientEntry=0;
void fourth(CONTEXT& c,uint32_t point){auto* f=PrivateX86BoundaryObserverFixture::active;f->entries[3]=point;c.Dr3=point;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;}
void captureOwners(unsigned slot,CONTEXT& c){const uint32_t expected[]={0x10314da0,0x10318b70};require(slot==0&&captured<2&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==expected[captured],"actual ordered app/reporting destructor registration");cleanups[captured]=expected[captured];++captured;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void observeCallbacks(unsigned slot,CONTEXT& c){const auto* stack=reinterpret_cast<const uint32_t*>(c.Esp);
 if(c.Eip==0x102de494){captureOwners(0,c);return;}
 if(slot==0||slot==1){const auto pointer=stack[1];require(pointer>=0x104c4c18&&pointer<0x104c4cc0,"real callback belongs to actual app owner");const auto offset=pointer-0x104c4c18;auto found=std::find(callbackOffsets.begin(),callbackOffsets.end(),offset);require(found!=callbackOffsets.end()&&callbackPhase==CallbackPhase::Idle,"declared actual callback offset/lifetime");pendingCallback=unsigned(found-callbackOffsets.begin());
  if(slot==0){require(pendingCallback==registered&&stack[2]==callbackIds[pendingCallback],"real six callback registrations/IDs in constructor order");++registered;callbackPhase=CallbackPhase::RegisterReturn;}
  else{require(pendingCallback==5-unregistered,"real callbacks removed in reverse order");++unregistered;callbackPhase=CallbackPhase::UnregisterReturn;}
  fourth(c,stack[0]);
 }else if(slot==2){if(stack[0]==0x100839cb){require(callbackPhase==CallbackPhase::Idle,"real init lifetime phase");++inits;callbackPhase=CallbackPhase::InitReturn;fourth(c,stack[0]);}else{require(stack[0]==0x10083d2b,"real app cleanup SteamAPI_Shutdown caller");++shutdowns;}}
 else if(callbackPhase!=CallbackPhase::Idle){auto* object=reinterpret_cast<uint8_t*>(uintptr_t(0x104c4c18+callbackOffsets[pendingCallback]));switch(callbackPhase){
   case CallbackPhase::RegisterReturn:require(rd<uint32_t>(object,8)==callbackIds[pendingCallback]&&(object[4]&1)!=0,"actual API publishes callback ID/registered flag");break;
   case CallbackPhase::UnregisterReturn:require((object[4]&1)==0,"actual API clears callback registered flag");break;
   case CallbackPhase::InitReturn:require(c.Eax==0,"admitted genuine unavailable Steam init,not a substituted return");++initReturns;break;
   case CallbackPhase::ClientReturn:require(c.Eax==0,"genuine unavailable SteamClient,not injected interface");++clientReturns;break;
   default:require(false,"callback phase");}
  callbackPhase=CallbackPhase::Idle;fourth(c,clientEntry);
 }else if(stack[0]==0x10083780){++clients;callbackPhase=CallbackPhase::ClientReturn;fourth(c,stack[0]);}
 c.EFlags|=0x10000;
}
void verifyApp(bool active,bool retired){std::array<uint8_t,172> expected{};for(size_t i=0;i<6;++i){const auto at=callbackOffsets[i];wr<uint32_t>(expected.data(),at,0x10333bc0+uint32_t(i)*16);expected[at+4]=retired?0:1;wr<uint32_t>(expected.data(),at+8,callbackIds[i]);wr<uint32_t>(expected.data(),at+12,0x104c4c18);wr<uint32_t>(expected.data(),at+16,callbackMethods[i]);}expected[0xa8]=uint8_t(active);require(std::memcmp(reinterpret_cast<void*>(0x104c4c18),expected.data(),expected.size())==0,"entire independent172byte actual Steam callback owner");}
std::vector<void*> reportingOwners;
void reportingSnapshot(std::ostream& out,unsigned step){emit(out,step);for(unsigned phase=0;phase<4;++phase){const auto* owner=reinterpret_cast<uint8_t*>(0x1066db48);const auto count=rd<uint32_t>(owner,phase*4);auto* vector=owner+16+phase*20;const auto size=rd<uint32_t>(vector,12),capacity=rd<uint32_t>(vector,4);auto* data=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(vector,0)));require(count==size&&count<16,"actual reporting phase count/vector agreement");if(size){require(live(data)&&block(data).size==capacity*4&&capacity==8&&rd<uint32_t>(vector,8)==0&&rd<uint32_t>(vector,16)==uintptr_t(data),"genuine reporting vector extent/growth/published identity");if(std::find(reportingOwners.begin(),reportingOwners.end(),data)==reportingOwners.end())reportingOwners.push_back(data);}else require(!data&&!capacity&&!rd<uint32_t>(vector,8)&&!rd<uint32_t>(vector,16),"untouched empty reporting phase");emit(out,count);
  for(unsigned i=0;i<count;++i){auto* record=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(data,i*4)));require(live(record)&&block(record).size==28,"real reporting label record owner,not executable callback");if(std::find(reportingOwners.begin(),reportingOwners.end(),record)==reportingOwners.end())reportingOwners.push_back(record);text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(record,0))));text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(record,4))));emit(out,rd<int32_t>(record,8));emit(out,rd<uint32_t>(record,12));emit(out,uint32_t(rd<uint8_t>(record,16)));require(rd<uint32_t>(record,20)==0&&rd<uint32_t>(record,24)==0,"report record unused timing fields remain0");auto* bytes=static_cast<uint8_t*>(record);require(bytes[17]==0xa5&&bytes[18]==0xa5&&bytes[19]==0xa5,"report record padding retains allocator pattern");}
 }}
#else
void reportingSnapshot(std::ostream& out,unsigned step,const SourceStartupReportingLedgerCandidate& ledger){emit(out,step);for(const auto& phase:ledger.phases()){emit(out,uint32_t(phase.size()));for(const auto& p:phase){require(uintptr_t(p.get())>UINT32_MAX,"native report record fullwidth stable owner");text(out,p->beginLabel);text(out,p->endLabel);emit(out,p->outstanding);emit(out,p->ordinal);emit(out,uint32_t(p->outOfOrder));}}}
#endif
int main(int argc,char** argv){try{require(argc==6,"private-engine/providers/import-bindings/wire/report or three-dashes/wire/report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ofstream out(argv[4],std::ios::binary);require(bool(out),"owner wire");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);const auto directory=std::filesystem::canonical(argv[2]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated private providers");NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);steam=LoadLibraryExW((directory/"steam_api.dll").c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(steam!=nullptr,"normally loaded actual copied Steam API");std::array<wchar_t,512> actualPath{};require(GetModuleFileNameW(steam,actualPath.data(),DWORD(actualPath.size()))&&std::filesystem::equivalent(directory/"steam_api.dll",actualPath.data()),"exact private Steam API provider path");
 std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> steamCode;{auto* b=reinterpret_cast<const uint8_t*>(steam);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)steamCode.push_back({b+s.VirtualAddress,std::vector<uint8_t>(b+s.VirtualAddress,b+s.VirtualAddress+s.Misc.VirtualSize)});}}
 std::ifstream imports(argv[3]);uint32_t importAt;std::string module,name;unsigned bound=0;while(imports>>std::hex>>importAt>>module>>name){auto unit=module=="steam_api.dll"?steam:module=="tier0.dll"?providers.tier:GetModuleHandleA(module.c_str());require(unit!=nullptr,"actual selected import module");auto* f=GetProcAddress(unit,name.c_str());require(f!=nullptr,"authenticated actual owner service export");wr<uint32_t>(image.base,importAt-0x10000000,uint32_t(uintptr_t(f)));++bound;}require(bound>70,"authenticated complete kernel/Steam/selected log services");EngineCRTReferenceFixture runtime(image);
 const auto reg=uint32_t(uintptr_t(GetProcAddress(steam,"SteamAPI_RegisterCallback"))),unreg=uint32_t(uintptr_t(GetProcAddress(steam,"SteamAPI_UnregisterCallback"))),init=uint32_t(uintptr_t(GetProcAddress(steam,"SteamAPI_InitSafe"))),shutdown=uint32_t(uintptr_t(GetProcAddress(steam,"SteamAPI_Shutdown")));clientEntry=uint32_t(uintptr_t(GetProcAddress(steam,"SteamClient")));require(reg&&unreg&&init&&shutdown&&clientEntry,"actual public Steam exports");
 {PrivateX86BoundaryObserverFixture observer{{reg,0x102de494,init,clientEntry},observeCallbacks};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10307580)();reinterpret_cast<void(__cdecl*)()>(0x10310e50)();observer.configure(false);}require(captured==2&&registered==6&&callbackPhase==CallbackPhase::Idle&&liveCount()==1,"genuine global constructors and six actual registered callbacks,only CRT guarded owner");verifyApp(false,false);
 {PrivateX86BoundaryObserverFixture observer{{reg,unreg,init,clientEntry},observeCallbacks};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(0x100839b0)(reinterpret_cast<void*>(0x104c4c18));reinterpret_cast<void(__thiscall*)(void*)>(0x100839b0)(reinterpret_cast<void*>(0x104c4c18));observer.configure(false);}require(inits==1&&initReturns==1&&clients==1&&clientReturns==1&&callbackPhase==CallbackPhase::Idle,"real unavailable backend and cached retry,not forced readiness");verifyApp(true,false);require(liveCount()==1,"app activation retains no guarded engine allocation");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-"&&std::string(argv[3])=="-","native64 reporting ledger has no original runtime input");SourceStartupReportingLedgerCandidate ledger;
#endif
 struct Operation {bool begin;unsigned phase;const char* start;const char* end;};
 const std::array<Operation,13> operations{{{true,0,"StartA","EndA"},{true,0,"StartB","EndB"},{false,0,"","EndA"},{false,0,"","EndB"},{true,2,"StartC","EndC"},{false,2,"","endc"},{false,1,"","Missing"},{false,0,"","Unknown"},{false,0,"","EndA"},{true,1,"StartD","EndD"},{true,3,"StartE","EndE"},{false,3,"","EndE"},{false,1,"","EndD"}}};
#ifndef _WIN64
 reportingSnapshot(out,0);
#else
 reportingSnapshot(out,0,ledger);
#endif
 unsigned step=0;for(const auto& op:operations){
#ifndef _WIN64
  if(op.begin)reinterpret_cast<void(__cdecl*)(const char*,const char*,unsigned)>(0x101d4e60)(op.start,op.end,op.phase);else reinterpret_cast<void(__cdecl*)(const char*,unsigned)>(0x101d4cc0)(op.end,op.phase);reportingSnapshot(out,++step);require(liveCount()==reportingOwners.size()+1,"all live report records/vectors and exact CRT thread owner");
#else
  if(op.begin)ledger.begin(op.start,op.end,op.phase);else ledger.close(op.end,op.phase);reportingSnapshot(out,++step,ledger);
#endif
  guards();
 }
#ifndef _WIN64
 require(reportingOwners.size()==9,"five real28byte report records/four real vectors");reinterpret_cast<void(__cdecl*)()>(cleanups[1])();for(auto* p:reportingOwners)require(!live(p),"real reporting destructor freed every declared record/vector");std::array<uint8_t,96> emptyLedger{};require(std::memcmp(reinterpret_cast<void*>(0x1066db48),emptyLedger.data(),emptyLedger.size())==0&&liveCount()==1,"complete96byte reporting owner genuinely reset");reportingSnapshot(out,++step);
 {PrivateX86BoundaryObserverFixture observer{{reg,unreg,shutdown,clientEntry},observeCallbacks};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(cleanups[0])();observer.configure(false);}require(shutdowns==1&&unregistered==6&&callbackPhase==CallbackPhase::Idle,"actual app shutdown and all six real callback unregistrations");verifyApp(false,true);
 auto expected=runtime.stop();
 std::array<uint8_t,172> appExpected{};for(size_t i=0;i<6;++i){const auto at=callbackOffsets[i];wr<uint32_t>(appExpected.data(),at,0x10333bc0+uint32_t(i)*16);wr<uint32_t>(appExpected.data(),at+8,callbackIds[i]);wr<uint32_t>(appExpected.data(),at+12,0x104c4c18);wr<uint32_t>(appExpected.data(),at+16,callbackMethods[i]);}std::memcpy(expected.data()+0x4c4c18,appExpected.data(),appExpected.size());
 if(std::memcmp(image.base,expected.data(),image.size)){std::ofstream difference(std::string(argv[5])+".differences.local.txt");for(size_t i=0;i<image.size;++i)if(image.base[i]!=expected[i])difference<<std::hex<<0x10000000+i<<" "<<unsigned(expected[i])<<" "<<unsigned(image.base[i])<<'\n';throw std::runtime_error("unexpected engine image mutation beyond declared callback/CRT lifetimes");}image.verify();providers.verify();for(const auto& p:steamCode)require(std::memcmp(p.first,p.second.data(),p.second.size())==0,"original Steam API executable sections unchanged");auto* old=image.base;require(VirtualFree(old,0,MEM_RELEASE)!=FALSE,"private image retired after actual callback removal");MEMORY_BASIC_INFORMATION info{};require(VirtualQuery(old,&info,sizeof(info))==sizeof(info)&&info.State==MEM_FREE,"private image truly unmapped");require(FreeLibrary(steam)!=FALSE,"private Steam API reference released");steam=nullptr;
#else
 ledger.clear();for(const auto& phase:ledger.phases())require(phase.empty()&&phase.capacity()==0,"native records and vector backing retired through RAII");reportingSnapshot(out,++step,ledger);
#endif
 out.close();require(bool(out),"owner wire closes");std::ofstream report(argv[5]);report<<"{\"passed\":true,\"ledger_states\":"<<step+1<<",\"native\":"<<
#ifndef _WIN64
 "false,\"app_callbacks_registered\":6,\"app_callbacks_removed\":6,\"actual_steam_init_false\":true,\"cached_retry\":true,\"selected_owners_retired\":true,\"full_private_image_predicted\":true,\"private_image_unmapped\":true"
#else
 "true,\"original_runtime_required\":false"
#endif
 <<"}\n";report.close();require(bool(report),"owner report closes");std::cout<<"{\"passed\":true,\"ledger_states\":"<<step+1<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"STARTUP_OWNER_FAILED: "<<e.what()<<'\n';return 1;}}
