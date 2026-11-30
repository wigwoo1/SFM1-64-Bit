#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_event_debug_reference_fixture.h"
#ifdef _WIN64
#include "source_event_debug_configuration_candidate.h"
#endif
#ifndef _WIN64
void __cdecl forbidden(const char*,...){throw std::runtime_error("unexpected debug constructor diagnostic");}
#else
struct Guarded {std::array<uint64_t,4> before;SourceEventDebugConfigurationCandidate state;std::array<uint64_t,4> after;};
void ownedGuards(const Guarded& g){for(auto v:g.before)require(v==0xafaeadacabaaa9a8ull,"owned debug prefix");for(auto v:g.after)require(v==0xafaeadacabaaa9a8ull,"owned debug suffix");require(uintptr_t(&g.state)>UINT32_MAX,"owned debug state above4GiB");for(const auto& v:g.state.values)if(v.phase){require(v.parent==&v&&uintptr_t(v.parent)>UINT32_MAX,"typed parent above4GiB");if(v.phase==1)require(!v.enabled()&&v.text=="0","genuinely parsed owned default");}}
std::array<uint8_t,88> normalized(const Guarded& g,unsigned i){ownedGuards(g);const auto& v=g.state.values[i];std::array<uint8_t,88> a{};if(!v.phase)return a;require(v.name==(i?"net_showeventlisteners":"net_showevents")&&v.help==(i?"Show listening addition/removals":"Dump game events to console (1=client only, 2=all).")&&v.initial=="0","typed authored debug metadata");require(v.next==(i?&g.state.values[0]:nullptr),"typed pending link");wr<uint32_t>(a.data(),0,v.phase);wr<uint32_t>(a.data(),4,i?1:0);wr<uint32_t>(a.data(),12,0xe101+i);wr<uint32_t>(a.data(),16,0xe201+i);wr<uint32_t>(a.data(),24,0xe301);wr<uint32_t>(a.data(),28,i+1);wr<uint32_t>(a.data(),32,0xe401);wr<uint32_t>(a.data(),36,v.phase==1?0xe501+i:0);wr<uint32_t>(a.data(),40,uint32_t(v.initial.size()+1));wr<float>(a.data(),44,v.number);wr<int32_t>(a.data(),48,v.integer);return a;}
#endif
int main(int argc,char** argv){try{require(argc==3,"engine or -,output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();*reinterpret_cast<uint32_t*>(0x1031a4e4)=uint32_t(uintptr_t(&forbidden));EngineCRTReferenceFixture runtime(image);EngineEventDebugReferenceFixture debug(image,runtime);
#else
 auto guarded=std::make_unique<Guarded>();guarded->before.fill(0xafaeadacabaaa9a8ull);guarded->after.fill(0xafaeadacabaaa9a8ull);auto& debug=guarded->state;
#endif
 for(unsigned step=0;step<5;++step){if(step==1)debug.construct(0);if(step==2)debug.construct(1);if(step==3)debug.retire(1);if(step==4)debug.retire(0);emit(out,step);
#ifndef _WIN64
  require(liveCount()==size_t(step==1?2:step==2?3:step==3?2:1),"exact CRT/debug string allocation lifetimes");auto pending=rd<uint32_t>(image.base,0x6a7630);require(pending==(step==0?0u:step==1?0x106444f0u:0x10644370u),"real pending head");emit(out,uint32_t(step==0?0:step==1?1:2));for(unsigned i=0;i<2;++i){auto a=debug.normalized(i);out.write(reinterpret_cast<const char*>(a.data()),a.size());}
#else
  require(debug.pending==(step==0?nullptr:step==1?&debug.values[0]:&debug.values[1]),"owned pending head identity");emit(out,uint32_t(step==0?0:step==1?1:2));for(unsigned i=0;i<2;++i){auto a=normalized(*guarded,i);out.write(reinterpret_cast<const char*>(a.data()),a.size());}
#endif
 guards();}
#ifndef _WIN64
 auto expected=runtime.stop();debug.applyFinal(expected);require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated ConVar/CRT image state changed");image.verify();
#else
 ownedGuards(*guarded);guarded.reset();
#endif
 out.close();require(bool(out),"output closed");std::cout<<R"({"snapshots":5,"passed":true})"<<std::endl;
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
