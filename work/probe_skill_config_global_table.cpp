// Private reference prerequisite. No SFM/config execution or original writes.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
#include "relocated_private_server_test_fixture.h"
#include "rebased_server_crt_test_fixture.h"
uintptr_t globalCleanup=0,expectedCleanup=0;
void captureGlobalCleanup(unsigned slot,CONTEXT& c){require(slot==0&&!globalCleanup,"one real global-table cleanup");globalCleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(globalCleanup==expectedCleanup,"genuine cleanup identity");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
int main(int argc,char** argv){try{
 require(argc==4,"read-only engine/private providers/read-only server");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture engineCRT(image);
 RelocatedPrivateServerTestFixture server(argv[3]);RebasedServerCRTTestFixture crt(server);const auto baseline=liveCount();require(baseline==2,"separate engine/server CRT owners");
 auto* tableObject=server.at(0x10638418);const auto priorHead=rd<uint32_t>(server.at(0x10638a44),0);require(rd<uint8_t>(server.at(0x10638a34),0)==0,"genuine systems-not-started initial state");expectedCleanup=uintptr_t(server.at(0x104341d0));
 {PrivateX86BoundaryObserverFixture capture{{uint32_t(uintptr_t(server.at(0x103ebfce))),0,0,0},captureGlobalCleanup};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(server.at(0x1041da60))();capture.configure(false);}
 require(rd<uint32_t>(tableObject,0)==uintptr_t(server.at(0x1049c31c))&&rd<uint32_t>(tableObject,4)==priorHead&&rd<uint32_t>(server.at(0x10638a44),0)==uintptr_t(tableObject),"authentic global-table system registration");
 require(rd<uint32_t>(tableObject,0x54)==0&&rd<uint32_t>(tableObject,0x48)==0&&liveCount()==baseline+1,"empty global records and one initial dictionary slab");
 auto lookup=reinterpret_cast<int(__cdecl*)(const char*)>(server.at(0x1015c500));auto add=reinterpret_cast<void(__cdecl*)(const char*,const char*,int)>(server.at(0x1015ca00));
 require(lookup("skill.cfg")==-1,"genuine empty lookup");
 const char* names[]={"skill.cfg","owned_second","owned_third"};const char* maps[]={"owned_map","another_map","owned_map"};const int values[]={1,2,0};
 for(unsigned i=0;i<3;++i){add(names[i],maps[i],values[i]);require(lookup(names[i])==int(i)&&rd<uint32_t>(tableObject,0x54)==i+1,"actual insertion order and lookup");
  auto* rows=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(tableObject,0x48)));require(live(rows)&&block(rows).size>=size_t(i+1)*12,"real global-record owner extent");
  for(unsigned j=0;j<=i;++j){auto resolve=reinterpret_cast<const char*(__thiscall*)(void*,uint16_t)>(server.at(0x1038a600));require(std::string(resolve(static_cast<uint8_t*>(tableObject)+12,rd<uint16_t>(rows,j*12)))==names[j]&&std::string(resolve(static_cast<uint8_t*>(tableObject)+12,rd<uint16_t>(rows,j*12+2)))==maps[j]&&rd<int>(rows,j*12+4)==values[j],"real interned key/map/state values");}
  guards();server.verify();image.verify();providers.verify();crt.checkThread();
 }
 const auto recordPointer=rd<uint32_t>(tableObject,0x48);std::array<uint8_t,36> rowsBefore{};std::memcpy(rowsBefore.data(),reinterpret_cast<void*>(uintptr_t(recordPointer)),rowsBefore.size());
 add("skill.cfg","replacement_map",3);require(rd<uint32_t>(tableObject,0x54)==3&&rd<uint32_t>(tableObject,0x48)==recordPointer&&std::memcmp(rowsBefore.data(),reinterpret_cast<void*>(uintptr_t(recordPointer)),rowsBefore.size())==0,"duplicate key preserves original record including all bytes");
 require(lookup("owned_missing")==-1,"genuine absent lookup after inserts");
 const auto active=liveCount();require(active>baseline,"real nested table owners active");reinterpret_cast<void(__cdecl*)()>(globalCleanup)();require(liveCount()==baseline&&!live(reinterpret_cast<void*>(uintptr_t(recordPointer))),"actual registered cleanup releases all table owners");
 require(rd<uint32_t>(tableObject,0)==uintptr_t(server.at(0x1044644c)),"actual retired system base vtable");crt.stop();engineCRT.stop();require(liveCount()==0,"both CRT lifetimes balanced");guards();server.verify();image.verify();providers.verify();
 std::cout<<"{\"passed\":true,\"records\":3,\"duplicate_preserved\":true,\"missing_lookups\":2}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
