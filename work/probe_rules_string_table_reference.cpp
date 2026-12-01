// TEST ONLY: whole installed string-table service in a private x86 image.
// No original bytes are embedded, and no original installation is written.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "relocated_private_server_test_fixture.h"
#include <filesystem>

#ifdef _WIN64
#error This is the original x86 reference, not an owned native implementation.
#endif

uint32_t tableCleanup=0;
void captureTableCleanup(unsigned slot,CONTEXT& c){
 require(slot==0&&!tableCleanup,"single genuine table shutdown registration");
 tableCleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);
 require(tableCleanup==0x10318390,"authentic table shutdown identity");
 PrivateX86BoundaryObserverFixture::returnCdecl(c);
}
template<class R,class... A> R method(void* self,unsigned offset,A... args){
 auto address=rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(self,0))),offset);
 return reinterpret_cast<R(__thiscall*)(void*,A...)>(address)(self,args...);
}
void snapshotTable(std::ostream& out,unsigned phase,void* container,void* owner,const std::string& payload){
 emit(out,uint32_t(phase));emit(out,rd<uint32_t>(container,0x1c));
 emit(out,uint32_t(rd<uint8_t>(container,4)));emit(out,uint32_t(liveCount()));
 require(method<int>(container,0x14)==1,"one live table in container");
 require(method<void*>(container,0x10,0)==owner,"actual table index identity");
 require(method<void*>(container,0xc,"GameRulesCreation")==owner,"actual table name identity");
 require(method<void*>(container,0xc,"gAmErUlEsCrEaTiOn")==owner,"case-insensitive container lookup");
 require(method<void*>(container,0x10,-1)==nullptr&&method<void*>(container,0x10,1)==nullptr,"table index guards");
 require(method<void*>(container,0xc,"unknown")==nullptr,"missing table");
 require(live(owner)&&block(owner).size==64,"whole factory table owner extent");
 auto bytes=std::vector<uint8_t>(static_cast<uint8_t*>(owner),static_cast<uint8_t*>(owner)+64);
 require(rd<uint32_t>(owner,0)==0x1035d32c,"actual table class");
 auto* namePointer=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(owner,8)));
 auto* dictionary=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(owner,0x38)));
 require(live(namePointer)&&block(namePointer).size==18&&std::string(static_cast<char*>(namePointer))=="GameRulesCreation","copied owned table name");
 require(live(dictionary)&&block(dictionary).size==36&&rd<uint32_t>(dictionary,0)==0x1035d88c,"actual dictionary owner/class");
 wr<uint32_t>(bytes.data(),0,0x701);wr<uint32_t>(bytes.data(),8,0x702);wr<uint32_t>(bytes.data(),0x38,0x703);
 out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
 text(out,method<const char*>(owner,4));emit(out,uint32_t(method<int>(owner,8)));
 const auto count=method<int>(owner,0xc);emit(out,uint32_t(count));
 emit(out,uint32_t(method<int>(owner,0x10)));emit(out,uint32_t(method<int>(owner,0x14)));
 if(count){
  require(count==1&&method<const char*>(owner,0x24,0)!=nullptr,"one genuine dictionary entry");
  text(out,method<const char*>(owner,0x24,0));
  int length=-1;auto* data=method<const uint8_t*>(owner,0x2c,0,&length);
  require(length==int(payload.size()+1)&&data&&live(data)&&block(const_cast<uint8_t*>(data)).size==size_t(length),"copied payload owner and exact extent");
  require(std::memcmp(data,payload.c_str(),size_t(length))==0,"actual published classname bytes");
  emit(out,uint32_t(length));out.write(reinterpret_cast<const char*>(data),length);
 }
 guards();++snapshots;
}
int main(int argc,char** argv){try{
 require(argc==4,"private engine/server and output arguments");
 const auto destination=std::filesystem::weakly_canonical(argv[3]);
 require(destination.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private D output only");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();EngineCRTReferenceFixture runtime(image);
 RelocatedPrivateServerTestFixture server(argv[2]);
 const auto serverBefore=server.expected;
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},captureTableCleanup};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030fc60)();observer.configure(false);}
 auto* container=reinterpret_cast<void*(__cdecl*)()>(0x101ae710)();
 require(container==reinterpret_cast<void*>(0x10665658)&&rd<uint32_t>(container,0)==0x1035d5bc,"actual shared table container");
 require(rd<uint8_t>(container,4)==0&&rd<uint16_t>(container,0xc)==1&&rd<uint32_t>(container,0x1c)==0,"genuine closed empty container defaults");
 require(rd<uint32_t>(reinterpret_cast<void*>(0x106a77b8),0)==0,"fresh interface registry");
 reinterpret_cast<void(__cdecl*)()>(0x1030fc80)();
 int status=-1;auto* acquired=reinterpret_cast<void*(__cdecl*)(const char*,int*)>(0x10251cf0)("VEngineServerStringTable001",&status);
 require(acquired==container&&status==0,"actual registered interface lookup");
 status=-1;require(reinterpret_cast<void*(__cdecl*)(const char*,int*)>(0x10251cf0)("UnknownStringTableInterface",&status)==nullptr&&status==1,"genuine missing interface result");
 auto* registry=server.at(0x106cd274);
 require(rd<uint32_t>(server.at(0x10636850),0)==0,"fresh rules registry");
 reinterpret_cast<void(__cdecl*)()>(server.at(0x1042c100))();
 require(rd<uint32_t>(server.at(0x10636850),0)==uintptr_t(registry)&&rd<uint32_t>(registry,0)==uintptr_t(server.at(0x105036d4))&&rd<uint32_t>(registry,4)==uintptr_t(server.at(0x102ffe30))&&rd<uint32_t>(registry,8)==0,"actual rules factory registration");
 wr<uint32_t>(server.at(0x10635cb4),0,uint32_t(uintptr_t(acquired)));
 reinterpret_cast<void(__thiscall*)(void*,bool)>(0x101a8fe0)(container,true);
 reinterpret_cast<void(__cdecl*)()>(server.at(0x10151950))();
 auto* owner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(server.at(0x10636854),0)));
 require(owner&&method<int>(container,0x14)==1,"whole server helper creates real engine table");
 reinterpret_cast<void(__thiscall*)(void*,bool)>(0x101a8fe0)(container,false);
 std::ofstream out(destination,std::ios::binary);require(bool(out),"private snapshot output");
 snapshotTable(out,0,container,owner,"");
 char first[]="CTFGameRules";
 require(method<int>(owner,0x20,true,"classname",int(sizeof first),static_cast<const void*>(first))==0,"genuine first publication index");
 require(method<const uint8_t*>(owner,0x2c,0,static_cast<int*>(nullptr))!=reinterpret_cast<const uint8_t*>(first),"published data copied rather than borrowed");
 first[0]='X';snapshotTable(out,1,container,owner,"CTFGameRules");
 auto* beforeData=method<const uint8_t*>(owner,0x2c,0,static_cast<int*>(nullptr));
 const auto beforeOwners=blocks.size();
 const char identical[]="CTFGameRules";
 require(method<int>(owner,0x20,true,"classname",int(sizeof identical),static_cast<const void*>(identical))==0,"identical publication index");
 require(method<const uint8_t*>(owner,0x2c,0,static_cast<int*>(nullptr))==beforeData&&live(beforeData),"identical publication preserves live payload identity");
 for(size_t i=beforeOwners;i<blocks.size();++i)require(!blocks[i].live,"identical publication leaves no temporary owners");
 snapshotTable(out,2,container,owner,identical);
 const char mixed[]="cTfGaMeRuLeS";
 require(method<int>(owner,0x20,true,"classname",int(sizeof mixed),static_cast<const void*>(mixed))==0,"same key updated payload index");
 require(!live(beforeData),"replaced payload retired");snapshotTable(out,3,container,owner,mixed);
 // The genuine final cleanup owns tables and dictionary/name/data allocations.
 reinterpret_cast<void(__cdecl*)()>(tableCleanup)();
 require(!live(owner)&&rd<uint32_t>(container,0)==0x1035d134&&rd<uint32_t>(container,0x1c)==0&&rd<uint32_t>(container,0x10)==0&&rd<uint32_t>(container,0x14)==0,"actual container destructor retires complete storage");
 require(liveCount()==1,"only real engine CRT thread remains");guards();
 auto expectedServer=serverBefore;
 for(const auto& expected:std::vector<std::pair<uint32_t,uint32_t>>{{0x10635cb4,uint32_t(uintptr_t(container))},{0x10636854,uint32_t(uintptr_t(owner))},{0x10636850,uint32_t(uintptr_t(registry))},{0x106cd274,uint32_t(uintptr_t(server.at(0x105036d4)))},{0x106cd278,uint32_t(uintptr_t(server.at(0x102ffe30)))}})wr<uint32_t>(expectedServer.data(),expected.first-0x10000000,expected.second);
 require(std::memcmp(expectedServer.data(),server.base,server.size)==0,"entire server image unchanged outside exact bindings/registration/publication");
 server.verify();image.verify();runtime.stop();require(liveCount()==0,"all private heap owners retired");
 out.close();require(bool(out),"all snapshots written");
 std::cout<<"{\"passed\":true,\"snapshots\":"<<snapshots<<",\"publications\":3,\"tables\":1,\"native64\":false,\"public_rules_wrapper_executed\":false}\n";
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';ExitProcess(1);}return 0;}
