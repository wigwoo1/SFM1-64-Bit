#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
#include "primary_client_owner_expected_fixture.h"
std::vector<uint32_t> callbacks;
void registrationsForExecutor(unsigned slot,CONTEXT& c){require(slot==0&&callbacks.size()<2,"bounded real cleanup registration");callbacks.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));PrivateX86BoundaryObserverFixture::returnCdecl(c);}
int main(int argc,char** argv){try{
 require(argc==3,"original engine/private providers");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);
 for(const auto& a:std::vector<std::pair<uint32_t,const char*>>{{0x1031a610,"ThreadInMainThread"},{0x1031a488,"Plat_IsInDebugSession"},{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4e4,"Warning"},{0x1031a670,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"},{0x1031a674,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"},{0x1031a678,"??0CThreadLocalBase@GenericThreadLocals@@QAE@XZ"},{0x1031a67c,"??1CThreadLocalBase@GenericThreadLocals@@QAE@XZ"}}){auto f=GetProcAddress(providers.tier,a.second);require(f!=nullptr,"actual tier service");wr<uint32_t>(image.base,a.first-0x10000000,uint32_t(uintptr_t(f)));}
 require(reinterpret_cast<bool(__cdecl*)()>(GetProcAddress(providers.tier,"ThreadInMainThread"))(),"actual provider recognizes main thread");
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},registrationsForExecutor};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c900)();reinterpret_cast<void(__cdecl*)()>(0x10307560)();observer.configure(false);}
 require(callbacks==std::vector<uint32_t>{0x10316ff0,0x10314d90},"actual buffer and TLS callbacks");reinterpret_cast<void(__cdecl*)()>(0x1030c930)();
 auto* split=reinterpret_cast<void*>(0x103ffaa0);require(reinterpret_cast<int(__thiscall*)(void*)>(0x10083550)(split)==0,"actual lazy TLS slot zero");
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(providers.tier,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto set=reinterpret_cast<void(__thiscall*)(void*,void*)>(GetProcAddress(providers.tier,"?Set@CThreadLocalBase@GenericThreadLocals@@QAEXPAX@Z"));
 auto* tls=get(reinterpret_cast<void*>(0x103ffab8));require(tls&&live(tls)&&block(tls).size==4,"genuine guarded TLS payload");std::array<uint8_t,4> tlsBefore;std::memcpy(tlsBefore.data(),tls,4);
 const std::vector<uint8_t> imageBefore(image.base,image.base+image.size);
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
  const auto expectedOwner=expectedClientOwner(clients[i],slab,i);if(std::memcmp(owner,expectedOwner.data(),expectedOwner.size())){for(size_t at=0,shown=0;at<expectedOwner.size();++at)if(rd<uint8_t>(owner,at)!=expectedOwner[at]&&shown++<12)std::cerr<<std::hex<<at<<":"<<unsigned(expectedOwner[at])<<"/"<<unsigned(rd<uint8_t>(owner,at))<<"\n";throw std::runtime_error("complete client owner oracle");}
  for(size_t at=8+0x4f74;at<8+0x18f74;++at)require(rd<uint8_t>(owner,at)==0,"all10240timestamp records initialized");
 }
 auto imageLive=imageBefore;for(unsigned i=0;i<4;++i)wr<uint32_t>(imageLive.data(),0x3ffaa4+i*4,clients[i]);wr<uint32_t>(imageLive.data(),0x3ffab4,1);wr<uint8_t>(imageLive.data(),0x3ffabc,1);require(std::memcmp(image.base,imageLive.data(),image.size)==0,"whole initialized engine image");
 const auto activeOwners=liveCount();require(activeOwners==15,"four client owners plus four nested pool slabs");guards();image.verify();
 reinterpret_cast<void(__thiscall*)(void*)>(0x10083730)(split);
 for(unsigned i=0;i<4;++i){require(rd<uint32_t>(split,4+i*4)==0,"actual manager slot cleared");require(!live(reinterpret_cast<void*>(uintptr_t(clients[i]))),"client owner retired");}
 for(auto slab:pools)require(!live(reinterpret_cast<void*>(uintptr_t(slab))),"each nested pool owner retired");
 auto imageRetired=imageBefore;wr<uint32_t>(imageRetired.data(),0x3ffab4,1);wr<uint8_t>(imageRetired.data(),0x3ffabc,1);require(std::memcmp(image.base,imageRetired.data(),image.size)==0,"whole engine image after shutdown");
 require(liveCount()==7,"nested pool/client owners balanced after actual shutdown");
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[0]))();set(reinterpret_cast<void*>(0x103ffab8),nullptr);release(tls);reinterpret_cast<void(__cdecl*)()>(uintptr_t(callbacks[1]))();runtime.stop();require(liveCount()==0,"all owners retired");providers.verify();image.verify();guards();
 std::cout<<"{\"passed\":true,\"real_client_owners\":4,\"nested_pools\":4,\"commands_dispatched\":0}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
