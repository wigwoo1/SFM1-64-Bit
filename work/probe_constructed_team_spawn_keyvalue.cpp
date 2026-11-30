#include "team_spawn_change_accessor_test_fixture.h"
#include "source_team_spawn_factory_keyvalue_candidate.h"
#ifndef _WIN64
#include "relocated_engine_accessor_test_fixture.h"
#endif

struct Input { std::string key,value; };
int32_t errorState=7;
unsigned warnings=0,metadataExits=0,outputRegistrations=0,keyCalls=0,errnoCalls=0;
std::array<uint8_t,2050*4+64> accessBytes{};
extern "C" void __cdecl ignoredBounds(const char* format,const char* name) {
 require(format&&name,"warning strings");++warnings;
}
#ifndef _WIN64
void metadataBoundary(unsigned slot,CONTEXT& c) {
 if(slot==0){++metadataExits;PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
 require(slot==1&&c.Ecx==0x10607c78,"unrelated output-name registration owner");
 ++outputRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(c,0);c.Esp+=4;
}
void parseBoundary(unsigned slot,CONTEXT& c) {
 if(slot==0){++errnoCalls;PrivateX86BoundaryObserverFixture::returnCdecl(c,uint32_t(uintptr_t(&errorState)));return;}
 require(slot==1&&c.Ecx==uintptr_t(current),"unexpected accessor or Spawn call / parser receiver");
 ++keyCalls;c.EFlags|=0x10000; // Observe and resume the genuine keyvalue body.
}
void descriptor(uintptr_t row,uint32_t kind,uint32_t offset,uint16_t flags,const char* name,const char* key) {
 const auto* p=reinterpret_cast<const uint8_t*>(row);
 require(get<uint32_t>(p,0)==kind&&get<uint32_t>(p,8)==offset&&get<uint16_t>(p,12)==1&&get<uint16_t>(p,14)==flags&&get<uint32_t>(p,32)==(kind==5?4u:1u),"native descriptor type/offset/size/flags/bytes");
 require(std::strcmp(reinterpret_cast<const char*>(get<uint32_t>(p,4)),name)==0&&std::strcmp(reinterpret_cast<const char*>(get<uint32_t>(p,16)),key)==0,"native descriptor names");
}
#endif
void extraSnapshot(std::ofstream& out) {
 std::array<uint8_t,notificationSpan> wire{};
#ifndef _WIN64
 std::memcpy(wire.data(),notifications,wire.size());
#else
 for(size_t i=0;i<notificationState.positions.size();++i)put<uint16_t>(wire.data(),4+2*i,notificationState.positions[i]);
#endif
 put<uint32_t>(wire.data(),0,0xe10a);
 out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
 out.write(reinterpret_cast<const char*>(accessBytes.data()),accessBytes.size());
}
int main(int argc,char** argv){try {
 require(argc==5,"server or -, engine or -, input, output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);factoryMode=1;namePattern=0;
 std::ifstream input(argv[3],std::ios::binary);require(bool(input),"input");uint32_t count=0;input.read(reinterpret_cast<char*>(&count),4);require(count>0&&count<=64,"bounded operation count");std::vector<Input> rows;
 for(uint32_t i=0;i<count;++i){Input row;for(auto* text:{&row.key,&row.value}){uint32_t n=0;input.read(reinterpret_cast<char*>(&n),4);require(bool(input)&&n<240,"input text size");text->resize(n);input.read(text->data(),n);require(bool(input)&&text->find('\0')==std::string::npos,"input text");}rows.push_back(row);}
 require(input.peek()==std::char_traits<char>::eof(),"trailing input");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);engineTable[0x58/4]=uintptr_t(&createRecord);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockBytes.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},startup};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041d6d0)();bp.configure(false);require(startupCalls==std::vector<uint32_t>{0x10434090},"actual pool startup");
 bp.entries={0x103ebfce,0x1000e750,0,0};bp.observe=metadataBoundary;bp.configure(true);
 require(reinterpret_cast<uintptr_t(__cdecl*)()>(0x100c6ab0)()==0x10591380,"actual base metadata initializer");require(reinterpret_cast<uintptr_t(__cdecl*)()>(0x102ea5c0)()==0x105eb70c,"actual derived metadata initializer");bp.configure(false);
 require(metadataExits==2&&outputRegistrations==10,"metadata service counts");descriptor(0x10592600,5,0x1e8,14,"m_iInitialTeamNum","TeamNum");descriptor(0x105eb7b4,6,0x3ac,6,"m_bDisabled","StartDisabled");
 require(*reinterpret_cast<uint32_t*>(0x10591380)==0x105918a4&&*reinterpret_cast<uint32_t*>(0x10591384)==138&&*reinterpret_cast<uint32_t*>(0x105eb70c)==0x105eb7b4&&*reinterpret_cast<uint32_t*>(0x105eb710)==7&&*reinterpret_cast<uint32_t*>(0x105eb718)==0x10591380,"descriptor inheritance");
 // Explicit empty debug-filter and static C-locale inputs, not live startup claims.
 std::array<uint8_t,64> debugParent{};put<uint32_t>(debugParent.data(),0x24,0x1043f620);*reinterpret_cast<uint32_t*>(0x10607d1c)=0;*reinterpret_cast<uint32_t*>(0x10607d24)=uint32_t(uintptr_t(debugParent.data()));*reinterpret_cast<uint32_t*>(0x1070a55c)=0;*reinterpret_cast<uint32_t*>(0x1043c234)=uint32_t(uintptr_t(&ignoredBounds));
 RelocatedEngineAccessorTestFixture realEngine(argv[2]);realEngine.bind(recordBytes.data()+32,accessBytes.data()+32,2049);
#else
 FactoryHost host;SourceClassnamePoolCandidate<FactoryHost> pool(host);require(uintptr_t(entityAt(0))>UINT32_MAX&&uintptr_t(edicts.data())>UINT32_MAX,"native64 entity/record identities above4GiB");
#endif
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");unsigned batches=0,calls=0;
 for(stream=0;stream<3;++stream)for(provided=0;provided<2;++provided)for(order=0;order<2;++order){
  classIds.clear();events.clear();randomRequests=entityAllocations=entityReleases=recordRequests=0;clockBytes.fill(0xe7);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);accessBytes.fill(0xd7);for(auto& a:arenas)a.fill(0xa5);
  for(unsigned i=0;i<actorCount;++i){auto* r=recordAt(indexOrders[order][i]);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);
#ifdef _WIN64
   edicts[indexOrders[order][i]]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};
#endif
  }
#ifndef _WIN64
  put<uint32_t>(clockBytes.data(),0x58,uint32_t(uintptr_t(recordBytes.data()+32)));std::memset(owner,0xa5,ownerSpan);bp.entries={0x103ebfce,0,0,0};bp.observe=startup;bp.configure(true);const size_t exits=startupCalls.size();reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();reinterpret_cast<void(__cdecl*)()>(0x1041ad20)();bp.configure(false);require(startupCalls.size()==exits+2&&startupCalls[exits]==0x10432ea0&&startupCalls[exits+1]==0x10432ee0,"actual owner/notification initialization");
#else
  sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);
#endif
  checkNotificationInitialization();require(randomRequests==8192,"fresh actual owner");
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);constructing=true;const auto* text=names[0][actor];const auto start=events.size();
#ifndef _WIN64
   *reinterpret_cast<uint32_t*>(0x106065d4)=provided?uint32_t(uintptr_t(recordAt(indexOrders[order][actor]))):0;bp.entries={0x100b7ed0,0x10218a70,0x100cd1a0,0x100cd200};bp.observe=factoryObserver;bp.configure(true);uint32_t unused=0;require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x102ea5a0)(&unused,text)==current+12,"actual complete factory");bp.configure(false);require(*reinterpret_cast<uint32_t*>(0x106065d4)==0,"pending record consumed");
#else
   pending=provided?&edicts[indexOrders[order][actor]]:nullptr;const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};states[actor]=sourceTeamSpawnFreshFactoryCandidate(host,pool,logical,notificationState,binding,0x10000e109ull,uintptr_t(current+12),120,text,pending,[&](unsigned stage,const auto& state){ownedObserve(stage,state,pool.size());});require(!pending,"owned pending consumed");
#endif
   constructing=false;require(events.size()==start+4,"factory entry observations");
  }
  const std::array<uint32_t,3> batch{stream,provided,order};out.write(reinterpret_cast<const char*>(batch.data()),sizeof(batch));out.write(reinterpret_cast<const char*>(events.data()),std::streamsize(events.size()*sizeof(events[0])));snapshot(out,5);extraSnapshot(out);
  const auto beforeClock=clockBytes;const auto beforeRecords=recordBytes;const auto beforeAccess=accessBytes;const auto beforeOwner=ownerWire();const auto blockCount=blocks.size();std::vector<std::vector<uint8_t>> beforeBlocks;for(const auto& b:blocks)beforeBlocks.emplace_back(b.bytes.get(),b.bytes.get()+b.size+64);
#ifndef _WIN64
  const std::vector<uint8_t> beforeImage(image.base,image.base+image.size);bp.entries={0x103f27fb,0x100b7010,0x10141ff0,0x102e9dd0};bp.observe=parseBoundary;
  require(*reinterpret_cast<uint32_t*>(0x10500354+0x88)==0x100b7010,"actual keyvalue vtable target");
#endif
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);errorState=7;for(unsigned step=0;step<rows.size();++step){
   const auto& row=rows[step];std::array<char,256> key;key.fill('k');std::memcpy(key.data(),row.key.c_str(),row.key.size()+1);auto expectedKey=key;if(row.key!="mins"&&row.key!="maxs")if(char* suffix=std::strchr(expectedKey.data(),'#'))*suffix=0;warnings=keyCalls=errnoCalls=0;bool handled;
#ifndef _WIN64
   const auto beforeEntities=arenas;auto** methods=reinterpret_cast<void***>(current);require(uintptr_t((*methods)[0x88/4])==0x100b7010,"constructed actual dispatch");bp.configure(true);handled=reinterpret_cast<bool(__thiscall*)(void*,char*,const char*)>((*methods)[0x88/4])(current,key.data(),row.value.c_str());bp.configure(false);require(keyCalls==1&&errnoCalls<=1,"actual parser observation counts");
   for(unsigned i=0;i<actorCount;++i)for(size_t j=0;j<arenas[i].size();++j)if(i!=actor||!((j>=64+0x1e8&&j<64+0x1ec)||j==64+0x3ac))require(arenas[i][j]==beforeEntities[i][j],"keyvalue changed unrelated entity bytes");
#else
   SourceTeamSpawnFactoryKeyValueReportCandidate report;handled=sourceApplyTeamSpawnFactoryKeyValueCandidate(states[actor],errorState,key.data(),row.value.c_str(),report);warnings=report.ignoredBounds;require(report.unsupported==!handled&&(!report.unsupported||report.unsupportedKey==key.data()),"owned unsupported key report");keyCalls=1;
#endif
   require(key==expectedKey&&clockBytes==beforeClock&&recordBytes==beforeRecords&&accessBytes==beforeAccess&&ownerWire()==beforeOwner,"key guards or owner/record/clock/accessor changed");guards();
   const std::array<uint32_t,6> result{actor,step,handled?1u:0u,uint32_t(errorState),warnings,keyCalls};out.write(reinterpret_cast<const char*>(result.data()),sizeof(result));out.write(key.data(),key.size());snapshot(out,5);extraSnapshot(out);++calls;
  }}
  require(blocks.size()==blockCount,"parser allocated pool/storage");for(size_t i=0;i<blocks.size();++i)require(std::memcmp(blocks[i].bytes.get(),beforeBlocks[i].data(),beforeBlocks[i].size())==0,"parser changed classname/pool allocation");
#ifndef _WIN64
  require(std::memcmp(image.base,beforeImage.data(),image.size)==0,"parser changed server/owner/notification image");realEngine.verify();
#endif
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   require(sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){}),"owned retirement");++entityReleases;
#endif
  }
  require(entityAllocations==5&&entityReleases==5&&recordRequests==(provided?0u:5u),"balanced retained provider services");
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));require(liveCount()==1,"native pool node storage remains");
#else
  pool.clear();require(liveCount()==0,"owned classname cleanup");
#endif
  guards();++batches;
 }
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x1038bbd0)(reinterpret_cast<void*>(0x10637ed8));image.verify();realEngine.verify();
#endif
 require(liveCount()==0,"provider cleanup");guards();out.close();require(bool(out),"close");std::cout<<"{\"batches\":"<<batches<<",\"entities\":"<<batches*5<<",\"keyvalue_calls\":"<<calls<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
