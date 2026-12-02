// TEST ONLY genuine sv_pure_trace construction, registration, setters, cleanup.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_event_debug_reference_fixture.h"
#include "engine_console_registration_reference_fixture.h"
#include "source_pending_string_control_candidate.h"
#ifdef _WIN64
#include "source_whitelist_trace_control_candidate.h"
#endif
#include <filesystem>

const std::vector<std::string> requests{"0","1","2","-1","0","1.5","-0.5","16777217","2147483647","-2147483648","2147483648","-2147483649","0","0","12.5","x","0"};
unsigned controlPhase=0,registryPhase=0,step=0;SourcePendingStringControlCandidate predicted;
#ifndef _WIN64
constexpr uintptr_t control=0x10621810;uint32_t payload=0,cleanup=0;unsigned captured=0;
EngineConsoleRegistrationReferenceFixture* console=nullptr;
void capture(unsigned slot,CONTEXT& c){require(slot==0&&captured++==0,"one actual cleanup registration");cleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(cleanup==0x10316850,"genuine trace cleanup identity");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
std::array<uint8_t,88> physical(){std::array<uint8_t,88> a{};if(!controlPhase)return a;
 wr<uint32_t>(a.data(),0,controlPhase==1?0x103b6efc:0x103b6cac);wr<uint32_t>(a.data(),4,registryPhase==1?uint32_t(console->findCommand):0);a[8]=uint8_t(registryPhase==1);
 for(auto p:std::array<std::pair<size_t,uint32_t>,7>{{{12,0x10348c24},{16,0x10348c38},{20,0x80000},{24,0x103b6ed8},{28,uint32_t(control)},{32,0x1031ebfc},{36,controlPhase==1?payload:0}}})wr<uint32_t>(a.data(),p.first,p.second);
 wr<uint32_t>(a.data(),40,predicted.capacity);wr<float>(a.data(),44,predicted.number);wr<int32_t>(a.data(),48,predicted.integer);return a;
}
void check(){auto a=physical();require(std::memcmp(reinterpret_cast<void*>(control),a.data(),a.size())==0,"all88 actual control bytes/parents/flags/caches/links/callback vectors match independent requested-state model");if(controlPhase==1){require(payload&&live(reinterpret_cast<void*>(uintptr_t(payload)))&&block(reinterpret_cast<void*>(uintptr_t(payload))).size==predicted.capacity&&std::memcmp(reinterpret_cast<void*>(uintptr_t(payload)),predicted.bytes.data(),predicted.capacity)==0,"all traceOwner control payload/capacity/tails");}else if(controlPhase==2)require(!live(reinterpret_cast<void*>(uintptr_t(payload))),"captured destructor retires traceOwner payload");}
#else
SourceConsoleRegistryCandidate registry;StudioShutdownServicesCandidate services;StudioCvarStartupCandidate startup;
SourceConsoleRegistrationNodeCandidate findNode;SourceWhitelistTraceControlCandidate traceOwner;
SourceWhitelistTraceRegistrationOpsCandidate ops(registry,services);
#endif

void snapshot(std::ostream& out){emit(out,uint32_t(step++));
#ifndef _WIN64
 check();auto* value=reinterpret_cast<void*>(control);auto& c=*console;
 require(rd<uint32_t>(c.object,0xa4)==1&&rd<uint32_t>(c.object,0xd0)==0,"real provider single slot and empty queued setters");
 require(rd<uint8_t>(c.image.base,0x6a763c)==uint8_t(registryPhase==1)&&rd<uint32_t>(c.image.base,0x4123d8)==(registryPhase==1?1u:UINT32_MAX)&&rd<uint32_t>(c.image.base,0x6a7630)==(controlPhase&&registryPhase==0?control:0),"actual registered flag/module/pending list lifetimes");
 std::vector<uint32_t> nodes;for(auto p=rd<uint32_t>(c.object,0x30);p;p=rd<uint32_t>(reinterpret_cast<void*>(p),4)){require(nodes.size()<2,"actual registry bounded acyclic list");nodes.push_back(p==control?1u:p==c.findCommand?2u:0u);require(nodes.back()!=0,"no foreign actual registry node");}
 require(nodes==(registryPhase==1?std::vector<uint32_t>{1,2}:registryPhase==3?std::vector<uint32_t>{}:std::vector<uint32_t>{2}),"entire actual provider list");
 bool enabled=controlPhase==1&&rd<int32_t>(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(value,28))),48)>0;
 auto integer=controlPhase?rd<int32_t>(value,48):0;auto number=controlPhase?rd<float>(value,44):0.0f;auto capacity=controlPhase?rd<uint32_t>(value,40):0;
 const auto active=registryPhase==1;
 for(const char* name:{"sv_pure_trace","SV_PURE_TRACE","find","missing_trace_control"}){auto p=c.lookup(name,true);require(p==(active&&std::string(name)!="find"&&std::string(name)!="missing_trace_control"?control:0),"real FindVar typed/case lookup");emit(out,uint32_t(p==control));}
 if(registryPhase!=3)c.unchangedBorrowed();
#else
 require(uintptr_t(&traceOwner)>UINT32_MAX&&uintptr_t(&traceOwner.value)>UINT32_MAX&&uintptr_t(&registry)>UINT32_MAX&&uintptr_t(&traceOwner.node)>UINT32_MAX,"actual native control/value/registry/node fullwidth");
 const auto active=registryPhase==1;std::vector<uint32_t> nodes;for(auto* p=registry.head;p;p=p->next){require(nodes.size()<2,"native acyclic list");nodes.push_back(p==&traceOwner.node?1u:p==&findNode?2u:0u);require(nodes.back()!=0,"native known node");}
 for(const char* name:{"sv_pure_trace","SV_PURE_TRACE","find","missing_trace_control"})emit(out,uint32_t(traceOwner.findValue(registry,name)!=nullptr));
 require(traceOwner.node.registered==active&&services.cvarRegistered==active&&startup.head==(controlPhase&&registryPhase==0?&traceOwner.node:nullptr),"actual native registration and pending ownership");
 if(controlPhase==2)require(traceOwner.value.bytes.empty()&&traceOwner.value.bytes.capacity()==0&&traceOwner.value.bytes.data()==nullptr,"native retired control releases its actual vector backing");
 bool enabled=controlPhase==1&&traceOwner.spewEnabled();auto integer=traceOwner.value.integer;auto number=traceOwner.value.number;auto capacity=traceOwner.value.capacity;
#endif
 emit(out,uint32_t(controlPhase));emit(out,uint32_t(registryPhase));emit(out,uint32_t(active));emit(out,active?1u:UINT32_MAX);emit(out,uint32_t(controlPhase&&registryPhase==0));emit(out,uint32_t(nodes.size()));for(auto id:nodes)emit(out,id);
 emit(out,controlPhase?0x80000u:0u);emit(out,uint32_t(enabled));emit(out,integer);emit(out,number);emit(out,capacity);
 if(controlPhase==1){
#ifndef _WIN64
  out.write(reinterpret_cast<const char*>(uintptr_t(payload)),capacity);
#else
  require(uintptr_t(traceOwner.value.bytes.data())>UINT32_MAX,"native actual retained string storage");out.write(reinterpret_cast<const char*>(traceOwner.value.bytes.data()),capacity);
#endif
 }guards();
}

int main(int argc,char** argv){try{require(argc==4,"engine/providers/output or dash/dash/output");require(std::filesystem::absolute(argv[3]).generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);EngineConsoleRegistrationReferenceFixture provider(image,providers);console=&provider;
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native64 without original runtime inputs");findNode.name="find";findNode.owner=registry.allocateModule();registry.add(findNode);services.cvar=uintptr_t(&registry);startup.fallbackAccess=uintptr_t(&registry);
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output opens");snapshot(out);
#ifndef _WIN64
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b480)();observer.configure(false);}payload=rd<uint32_t>(reinterpret_cast<void*>(control),36);
#else
 traceOwner.construct(startup);
#endif
 predicted.construct("0");controlPhase=1;snapshot(out);
 auto set=[&](const std::string& text){auto supplied=std::vector<char>(text.begin(),text.end());supplied.push_back(0);auto before=supplied;
#ifndef _WIN64
  auto* v=*reinterpret_cast<uintptr_t**>(control);require(v[12]==0x1024ea70,"actual string setter virtual slot");reinterpret_cast<void(__thiscall*)(void*,const char*)>(v[12])(reinterpret_cast<void*>(control),supplied.data());payload=rd<uint32_t>(reinterpret_cast<void*>(control),36);
#else
  traceOwner.value.set(supplied.data());
#endif
  require(supplied==before,"setter preserves caller buffer");std::fill(supplied.begin(),supplied.end(),char('!'));predicted.set(text);snapshot(out);
 };set("1");
#ifndef _WIN64
 require(reinterpret_cast<int(__cdecl*)()>(0x101ce440)()==1,"whole actual public engine registration");
#else
 studioRegisterCvarServicesCandidate(services,startup,0,0,ops);
#endif
 registryPhase=1;snapshot(out);for(const auto& value:requests)set(value);
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(0x101ce460)();provider.state=2;
#else
 studioCvarShutdownCandidate(services,ops);
#endif
 registryPhase=2;snapshot(out);
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(cleanup)();
#else
 traceOwner.retire();
#endif
 predicted.retire();controlPhase=2;snapshot(out);
#ifndef _WIN64
 provider.disconnect();
#else
 registry.unregisterModule(0);require(!findNode.registered&&registry.head==nullptr,"native provider own module retirement");
#endif
 registryPhase=3;snapshot(out);require(step==24,"complete24state lifetime");
#ifndef _WIN64
 auto expected=runtime.stop();auto a=physical();std::memcpy(expected.data()+control-0x10000000,a.data(),a.size());wr<uint32_t>(expected.data(),0x69414c,uint32_t(uintptr_t(provider.object)));wr<uint32_t>(expected.data(),0x6a7634,0x10412450);
 require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine outside actual control and declared provider/access bindings unchanged");image.verify();providers.verify();
#endif
 guards();require(liveCount()==0,"all selected guarded allocations retired");out.close();require(bool(out),"output closes");std::cout<<"{\"passed\":true,\"states\":24,\"sets\":18}\n";
 }catch(const std::exception& e){std::cerr<<"WHITELIST_TRACE_FAILED: "<<e.what()<<'\n';return 1;}}
