// TEST ONLY complete original setup/reset versus native composed real owners.
#include "map_memory_setup_test_fixture.h"
#include "source_cache_budget_resources_candidate.h"
#include "source_map_cache_setup_candidate.h"

std::vector<std::array<uint32_t,4>> detectionEvents;
BOOL WINAPI detectVersion(LPOSVERSIONINFOA info){auto method=reinterpret_cast<BOOL(WINAPI*)(LPOSVERSIONINFOA)>(GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetVersionExA"));require(method,"actual OS version export");const auto result=method(info);detectionEvents.push_back({1,uint32_t(result),info->dwMajorVersion,info->dwPlatformId});return result;}
BOOL WINAPI detectMemory(LPMEMORYSTATUSEX info){const auto result=GlobalMemoryStatusEx(info);detectionEvents.push_back({2,uint32_t(result),uint32_t(info->ullTotalPhys),uint32_t(info->ullTotalPhys>>32)});return result;}
std::array<uintptr_t,3> controlAddresses{{0x1066d148,0x1066cb18,0x1066d0f0}};
std::array<const void*,3> mapRecords{};std::vector<unsigned> mapReturned;
void observeMapRelease(void*);
std::array<uint32_t,3> controlNames{{0x10360984,0x103609ec,0x10360a4c}},controlHelp{{0x103609a0,0x10360a00,0x10360a70}},controlDefaults{{0x10360998,0x10344560,0x10360a68}},controlValues{{48,256,64}};
#ifndef _WIN64
std::array<uint32_t,3> heapControlExits{};unsigned heapExitCount=0;
void captureHeapExits(unsigned slot,CONTEXT& context){require(slot==0&&heapExitCount<3,"actual heap-control exit requests");const auto exit=rd<uint32_t>(reinterpret_cast<void*>(context.Esp),4);require(exit==0x10318770+16*heapExitCount,"actual heap-control callback identity");heapControlExits[heapExitCount++]=exit;PrivateX86BoundaryObserverFixture::returnCdecl(context);}
std::array<void*,3> heapStrings{};
void checkHeapControls(bool retired){
 for(unsigned i=0;i<3;++i){auto* object=reinterpret_cast<void*>(controlAddresses[i]);std::array<uint8_t,88> wanted{};
  for(auto field:std::vector<std::pair<unsigned,uint32_t>>{{0,retired?0x103b6cacu:0x103b6efcu},{4,uint32_t(i?controlAddresses[i-1]:trackingControl)},{12,controlNames[i]},{16,controlHelp[i]},{24,0x103b6ed8},{28,uint32_t(controlAddresses[i])},{32,controlDefaults[i]},{36,retired?0u:uint32_t(uintptr_t(heapStrings[i]))},{40,uint32_t(std::to_string(controlValues[i]).size()+1)},{48,controlValues[i]}})wr<uint32_t>(wanted.data(),field.first,field.second);
  const float value=float(controlValues[i]);wr<float>(wanted.data(),44,value);require(std::memcmp(object,wanted.data(),wanted.size())==0,"whole actual heap-control object prediction");
  require(heapStrings[i]&&block(heapStrings[i]).size==std::to_string(controlValues[i]).size()+1&&live(heapStrings[i])==!retired,"actual heap-control string allocation lifetime");if(!retired)require(std::string(static_cast<const char*>(heapStrings[i]))==std::to_string(controlValues[i]),"actual heap-control copied default string");
 }
 require(rd<uint32_t>(reinterpret_cast<void*>(0x106a7630),0)==controlAddresses[2],"actual pending heap-control chain head");
}
using Factory=void*(__cdecl*)(const char*,int*);
std::array<Factory,2> mapFactories{};
void* __cdecl mapServices(const char* name,int* status){for(auto factory:mapFactories){int actual=-77;if(auto* found=factory(name,&actual)){require(actual==0,"actual provider success status");if(status)*status=actual;return found;}}if(status)*status=1;return nullptr;}
struct MapCacheProvider {
 HMODULE module=nullptr;void* data=nullptr;void* console=nullptr;void* section=nullptr;
 std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 explicit MapCacheProvider(const std::filesystem::path& directory,Providers& providers){
  auto path=directory/"datacache.dll";module=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(module,"actual private cache provider load");
  std::array<wchar_t,32768> actual{};require(GetModuleFileNameW(module,actual.data(),DWORD(actual.size()))&&std::filesystem::equivalent(path,actual.data()),"cache module is the private copy");
  auto* b=reinterpret_cast<const uint8_t*>(module);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({b+s.VirtualAddress,std::vector<uint8_t>(b+s.VirtualAddress,b+s.VirtualAddress+s.Misc.VirtualSize)});}
  mapFactories={reinterpret_cast<Factory>(GetProcAddress(module,"CreateInterface")),reinterpret_cast<Factory>(GetProcAddress(providers.standard,"CreateInterface"))};require(mapFactories[0]&&mapFactories[1],"actual provider factory exports");
  int status=-1;console=mapFactories[1]("VEngineCvar007",&status);require(console&&status==0,"actual console factory");using Connect=bool(__thiscall*)(void*,Factory);
  require(reinterpret_cast<Connect>((*static_cast<uintptr_t**>(console))[0])(console,mapServices),"actual console Connect");data=mapFactories[0]("VDataCache003",&status);require(data&&status==0,"actual data cache factory");
  require(reinterpret_cast<Connect>((*static_cast<uintptr_t**>(data))[0])(data,mapServices),"actual data cache Connect");require(reinterpret_cast<int(__thiscall*)(void*)>((*static_cast<uintptr_t**>(data))[3])(data)==1,"actual data cache Init");
  require(rd<uint32_t>(data,8)==32u*1024u*1024u&&rd<uint32_t>(data,0x7c)==0,"genuine initialized cache state");
 }
 void verify(){for(const auto& c:code)require(std::memcmp(c.first,c.second.data(),c.second.size())==0,"original cache executable pages unchanged");}
 void close(){require(!section&&rd<uint32_t>(data,0x7c)==0,"all actual cache sections retired");using Method=void(__thiscall*)(void*);auto* v=*static_cast<uintptr_t**>(data);reinterpret_cast<Method>(v[4])(data);reinterpret_cast<Method>(v[1])(data);reinterpret_cast<Method>((*static_cast<uintptr_t**>(console))[1])(console);verify();require(FreeLibrary(module),"normal cache provider unload");module=nullptr;}
};
#else
struct MapNativeMemory {void* allocate(size_t n){auto* p=::allocate(n);require(uintptr_t(p)>UINT32_MAX,"fullwidth owned native cache storage");return p;}void release(void* p){observeMapRelease(p);::release(p);}};
using MapNativeCache=SourceCacheBudgetResourcesCandidate<MapNativeMemory>;
#endif

std::array<std::array<uint8_t,112>,3> mapPayloads{};std::array<uint32_t,3> mapBytes{{32,48,16}},mapHandles{};std::array<bool,3> mapAlive{{true,true,true}};
std::vector<std::array<uint32_t,3>> mapNotices;unsigned mapPhase=0;std::ostream* mapCallbackWire=nullptr;
void* payload(unsigned i){return mapPayloads[i].data()+32;}
void checkMapPayloads(){for(unsigned i=0;i<3;++i)for(unsigned j=0;j<112;++j)require(mapPayloads[i][j]==(j>=32&&j<32+mapBytes[i]?(mapAlive[i]?uint8_t(0x40+mapBytes[i]):0xdd):0xaf),"full map-cache payload/redzones/lifetime");}
void* currentCache=nullptr;void* currentSection=nullptr;Stack* currentStack=nullptr;
void observeMapRelease(void* pointer){for(unsigned i=0;i<3;++i)if(pointer==mapRecords[i]){require(!mapAlive[i]&&mapNotices.size()==mapReturned.size()+1&&mapNotices.back()[1]==0xb001+i,"exact composed record storage released after its own consuming callback");mapReturned.push_back(i+1);}}
#ifndef _WIN64
uintptr_t mapCacheModule=0;
void observeMapPoolReturn(unsigned slot,CONTEXT& context){require(slot==0,"actual map-cache pool return boundary");auto* pointer=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(context.Esp),4)));observeMapRelease(pointer);context.EFlags|=0x10000;}
#endif
void callbackState(uint32_t id,uint32_t reason,void* pointer,uint32_t bytes){
 require(id>=0xb001&&id<=0xb003&&reason==1,"actual map-reset eviction reason/client");const auto i=id-0xb001;require(pointer==payload(i)&&bytes==mapBytes[i]&&mapAlive[i],"real owned map-reset payload");
 const auto state=currentStack->observation();require(state[0]==0&&state[1]==0&&reservationLive,"memory reset precedes all real cache callbacks");
#ifndef _WIN64
 const auto capacity=rd<uint32_t>(currentCache,8),used=rd<uint32_t>(currentCache,12);std::array<uint32_t,4> stats{};for(unsigned j=0;j<4;++j)stats[j]=rd<uint32_t>(currentCache,0x58+4*j);
 auto* manager=static_cast<uint8_t*>(currentCache)+4;auto* record=reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(mapCacheModule+0x16bf0)(manager,mapHandles[i]);require(!record,"actual original reset invalidates handle before callback");require(rd<uint32_t>(mapRecords[i],0)==uintptr_t(pointer)&&rd<uint32_t>(mapRecords[i],4)==bytes&&rd<uint32_t>(mapRecords[i],8)==id&&rd<uint32_t>(mapRecords[i],12)==uintptr_t(currentSection)&&rd<uint32_t>(mapRecords[i],16)==mapHandles[i],"actual original Record fields remain live during callback");
#else
 auto& cache=*static_cast<MapNativeCache*>(currentCache);const auto capacity=cache.capacity(),used=uint32_t(cache.managerUsage());const auto& s=cache.legacyStatistics();const std::array<uint32_t,4> stats{{s.bytes,s.items,s.lockedBytes,s.lockedItems}};require(!cache.record(mapHandles[i]),"actual native reset invalidates handle before callback");auto* record=static_cast<const MapNativeCache::Record*>(mapRecords[i]);require(live(record)&&record->section==currentSection&&record->payload==pointer&&record->handle==mapHandles[i]&&record->clientId==uintptr_t(&mapPayloads)+i&&record->bytes==bytes,"actual guarded native Record remains live during callback");
#endif
 for(auto word:{mapPhase,reason,id,bytes,state[0],state[1],capacity,used,stats[0],stats[1],stats[2],stats[3],uint32_t(mapNotices.size())})emit(*mapCallbackWire,word);
 checkMapPayloads();std::fill(mapPayloads[i].begin()+32,mapPayloads[i].begin()+32+bytes,uint8_t(0xdd));mapAlive[i]=false;mapNotices.push_back({reason,id,bytes});
}
#ifndef _WIN64
struct MapClient {uintptr_t* table;};std::array<uintptr_t,2> mapClientTable{};MapClient mapClient{mapClientTable.data()};
bool __fastcall mapNotify(void* self,void*,const void* request){require(self==&mapClient&&std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(request,4))))=="OwnedMap","actual borrowed client context/section");callbackState(rd<uint32_t>(request,8),rd<uint32_t>(request,0),reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(request,12))),rd<uint32_t>(request,16));return true;}
void __fastcall mapUnsupported(void*,void*){throw std::runtime_error("unverified cache client name service");}
#else
void mapNotify(void* self,const SourceCacheNotificationCandidate& n)noexcept{try{require(self==&mapPayloads&&n.section=="OwnedMap"&&n.clientId>=uintptr_t(&mapPayloads)&&n.clientId<uintptr_t(&mapPayloads)+3&&uintptr_t(self)>UINT32_MAX&&uintptr_t(&mapNotify)>UINT32_MAX,"native fullwidth cache client id/context/section");callbackState(uint32_t(n.clientId-uintptr_t(&mapPayloads)+0xb001),n.reason,n.payload,n.bytes);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';ExitProcess(95);}}
#endif
void mapSnapshot(std::ostream& wire,Stack& memory,unsigned phase){
 snapshotMemory(wire,memory,phase);
#ifndef _WIN64
 emit(wire,rd<uint32_t>(currentCache,8));emit(wire,rd<uint32_t>(currentCache,12));for(unsigned off:{0x58u,0x5cu,0x60u,0x64u})emit(wire,rd<uint32_t>(currentCache,off));emit(wire,rd<uint32_t>(currentSection,4));
#else
 auto& cache=*static_cast<MapNativeCache*>(currentCache);emit(wire,cache.capacity());emit(wire,uint32_t(cache.managerUsage()));const auto& s=cache.legacyStatistics();for(auto v:{s.bytes,s.items,s.lockedBytes,s.lockedItems})emit(wire,v);emit(wire,static_cast<MapNativeCache::Section*>(currentSection)->changes());
#endif
 for(auto alive:mapAlive)emit(wire,uint32_t(alive));emit(wire,uint32_t(mapNotices.size()));for(const auto& n:mapNotices)for(auto word:n)emit(wire,word);checkMapPayloads();
}
void allocateMapCase(std::ostream& wire,Stack& memory,unsigned phase,uint32_t bytes){
 const auto previous=modelCursor,oldCommitted=modelCommitted,extent=(bytes+15u)&~15u;
#ifndef _WIN64
 checkHeapControls(false);auto* pointer=reinterpret_cast<uint8_t*(__cdecl*)(uint32_t,const char*,bool)>(0x101e52a0)(bytes,allocationsMade?"edictchangeinfo":"edicts",true);
#else
 auto* pointer=static_cast<uint8_t*>(memory.allocateUntracked(bytes,true));
#endif
 require(pointer==reservationAnchor+previous,"actual composed allocation returns owned cursor");modelCursor+=extent;modelCommitted=std::max(oldCommitted,(modelCursor+65535u)&~65535u);if(modelCommitted>oldCommitted)std::fill(expectedPayload.begin()+oldCommitted,expectedPayload.begin()+modelCommitted,uint8_t(0));std::fill(expectedPayload.begin()+previous,expectedPayload.begin()+modelCursor,uint8_t(0));snapshotMemory(wire,memory,phase);
 ++allocationsMade;for(uint32_t i=0;i<extent;++i){pointer[i]=authoredByte(allocationsMade,i);expectedPayload[previous+i]=pointer[i];}
}
int main(int argc,char** argv){try{
 require(argc==4,"private input directory or dash,output,heap profile");const auto output=std::filesystem::absolute(argv[2]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable D outputs");const std::string profile=argv[3];require(profile=="default"||profile=="minimum"||profile=="heap1"||profile=="heap196608"||profile=="heap2097152","declared map-memory profile");
 for(unsigned i=0;i<3;++i){mapPayloads[i].fill(0xaf);std::fill(mapPayloads[i].begin()+32,mapPayloads[i].begin()+32+mapBytes[i],uint8_t(0x40+mapBytes[i]));}osEvents.reserve(8);detectionEvents.reserve(4);mapNotices.reserve(3);mapReturned.reserve(3);
 std::ofstream wire(output,std::ios::binary),callbacks(output.string()+".callbacks.bin",std::ios::binary),inputs(output.string()+".inputs.bin",std::ios::binary);require(bool(wire)&&bool(callbacks)&&bool(inputs),"map composition streams");mapCallbackWire=&callbacks;
#ifndef _WIN64
 const auto directory=std::filesystem::canonical(argv[1]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private D provider/input directory");AddVectoredExceptionHandler(0,&diagnostic);NativePrivateWorldImageFixture image((directory/"engine.dll").string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);Providers providers(directory.string().c_str());MapCacheProvider cache(directory,providers);currentCache=cache.data;
 auto commandExport=GetProcAddress(providers.tier,"CommandLine");require(commandExport,"genuine CommandLine provider");auto* command=reinterpret_cast<void*(__cdecl*)()>(commandExport)();auto* cmdtable=*static_cast<uintptr_t**>(command);
 std::vector<const char*> arguments{"sfm64-reference"};if(profile=="minimum")arguments.push_back("-minmemory");if(profile.rfind("heap",0)==0){arguments.push_back("-heapsize");arguments.push_back(argv[3]+4);}
 reinterpret_cast<void(__thiscall*)(void*,int,const char**)>(cmdtable[0])(command,int(arguments.size()),arguments.data());
 const std::array<std::pair<uint32_t,uintptr_t>,6> bindings{{{0x1031a138,uintptr_t(&observedVirtualAlloc)},{0x1031a13c,uintptr_t(&observedVirtualFree)},{0x1031a160,uintptr_t(GetProcAddress(runtime.kernel,"GetSystemInfo"))},{0x1031a4d0,uintptr_t(commandExport)},{0x1031a204,uintptr_t(&detectVersion)},{0x1031a1cc,uintptr_t(&detectMemory)}}};
 for(const auto& b:bindings){require(b.second,"actual OS/provider import");wr<uint32_t>(reinterpret_cast<void*>(b.first),0,uint32_t(b.second));}
 require(rd<uint32_t>(reinterpret_cast<void*>(0x106941fc),0)==0,"unbound borrowed cache input before explicit host boundary");wr<uint32_t>(reinterpret_cast<void*>(0x106941fc),0,uint32_t(uintptr_t(cache.data)));
 const std::vector<uint8_t> before(image.base,image.base+image.size);
 {PrivateX86BoundaryObserverFixture observe{{0x102de494,0,0,0},captureMemoryExits};observe.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10311690)();reinterpret_cast<void(__cdecl*)()>(0x103116c0)();observe.configure(false);}
 controlPayload=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(trackingControl),36)));checkTracking(false);
 {PrivateX86BoundaryObserverFixture observe{{0x102de494,0,0,0},captureHeapExits};observe.configure(true);for(uintptr_t f:{0x10310700u,0x10310730u,0x10310760u})reinterpret_cast<void(__cdecl*)()>(f)();observe.configure(false);}
 for(unsigned i=0;i<3;++i)heapStrings[i]=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(controlAddresses[i]),36)));checkHeapControls(false);
 reinterpret_cast<void(__cdecl*)()>(0x101ca810)();const auto total=rd<uint32_t>(reinterpret_cast<void*>(0x1064549c),0);Stack memory;
 mapClientTable={uintptr_t(&mapNotify),uintptr_t(&mapUnsupported)};std::array<int32_t,4> limits{{-1,-1,0,0}};auto* dataTable=*static_cast<uintptr_t**>(cache.data);cache.section=reinterpret_cast<void*(__thiscall*)(void*,void*,const char*,const void*,bool)>(dataTable[0x30/4])(cache.data,&mapClient,"OwnedMap",limits.data(),false);currentSection=cache.section;require(currentSection,"actual cache section");
 mapCacheModule=uintptr_t(cache.module);auto* sectionTable=*static_cast<uintptr_t**>(cache.section);for(unsigned i=0;i<3;++i){require(reinterpret_cast<bool(__thiscall*)(void*,uint32_t,void*,uint32_t,uint32_t*)>(sectionTable[0x18/4])(cache.section,0xb001+i,payload(i),mapBytes[i],&mapHandles[i]),"actual occupied map cache insertion");mapRecords[i]=reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(mapCacheModule+0x16bf0)(static_cast<uint8_t*>(cache.data)+4,mapHandles[i]);require(mapRecords[i],"genuine original record allocation");}require(reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(sectionTable[0x28/4])(cache.section,mapHandles[2])==payload(2),"actual protected record");
#else
 require(std::string(argv[1])=="-","independent native64 no original inputs");SourceMapHeapInputsCandidate heap;heap.minimum=profile=="minimum";heap.heapKib=profile=="heap1"?1u:profile=="heap196608"?196608u:profile=="heap2097152"?2097152u:0u;
 if(!heap.minimum&&!heap.heapKib){OSVERSIONINFOA version{};version.dwOSVersionInfoSize=sizeof(version);heap.versionSucceeded=detectVersion(&version)!=0;heap.platform=version.dwPlatformId;heap.major=version.dwMajorVersion;MEMORYSTATUSEX physical{};physical.dwLength=sizeof(physical);heap.memorySucceeded=detectMemory(&physical)!=0;heap.physicalBytes=physical.ullTotalPhys;}
 const auto total=sourceMapHeapBudgetCandidate(heap);Stack memory;MapNativeMemory storage;auto* cache=new(storage.allocate(sizeof(MapNativeCache)))MapNativeCache(storage);currentCache=cache;auto* section=cache->create("OwnedMap",{&mapPayloads,&mapNotify});currentSection=section;
 for(unsigned i=0;i<3;++i){cache->insert(*section,uintptr_t(&mapPayloads)+i,payload(i),mapBytes[i],mapHandles[i]);mapRecords[i]=cache->record(mapHandles[i]);}require(cache->lock(*section,mapHandles[2])==payload(2),"native protected record");SourceMapCacheSetupCandidate<Stack,MapNativeCache> composition(memory,*cache);
#endif
 emit(inputs,total);for(auto v:controlValues)emit(inputs,v);emit(inputs,uint32_t(detectionEvents.size()));for(const auto& event:detectionEvents)for(auto v:event)emit(inputs,v);
 currentStack=&memory;mapSnapshot(wire,memory,0);mapPhase=1;
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(0x101e5170)();
#else
 composition.setup(total);
#endif
 modelCommitted=initialBytes;mapSnapshot(wire,memory,1);std::memset(memory.data(),0xa5,initialBytes);std::fill(expectedPayload.begin(),expectedPayload.begin()+initialBytes,uint8_t(0xa5));
 allocateMapCase(wire,memory,2,32768);mapSnapshot(wire,memory,3);allocateMapCase(wire,memory,4,8192);mapSnapshot(wire,memory,5);
 mapPhase=6;
#ifndef _WIN64
 PrivateX86BoundaryObserverFixture poolObserver{{uint32_t(mapCacheModule+0x16c0),0,0,0},observeMapPoolReturn};poolObserver.configure(true);
 reinterpret_cast<void(__cdecl*)()>(0x101e5150)();
#else
 composition.reset();
#endif
 std::fill(expectedPayload.begin(),expectedPayload.begin()+modelCommitted,uint8_t(0));modelCursor=modelCommitted=0;mapSnapshot(wire,memory,6);mapPhase=7;
#ifndef _WIN64
 require(reinterpret_cast<uint32_t(__thiscall*)(void*,uint32_t)>(sectionTable[0x2c/4])(cache.section,mapHandles[2])==0,"original last hold release");
#else
 require(cache->unlock(*section,mapHandles[2])==0,"native last hold release");
#endif
 mapSnapshot(wire,memory,7);mapPhase=8;
#ifndef _WIN64
 poolObserver.configure(false);require(poolObserver.hits==3&&rd<uint32_t>(reinterpret_cast<void*>(mapCacheModule+0x3e668),0x10)==0,"three actual record pool returns and empty real pool");
 reinterpret_cast<void(__cdecl*)()>(0x101e5150)();
#else
 composition.reset();
#endif
 mapSnapshot(wire,memory,8);memory.close();mapSnapshot(wire,memory,9);require(mapNotices==std::vector<std::array<uint32_t,3>>({{1,0xb001,32},{1,0xb002,48},{1,0xb003,16}})&&mapReturned==std::vector<unsigned>({1,2,3})&&osEvents.size()==4&&!reservationLive&&phaseCount==10&&allocationsMade==2,"complete map-memory/cache consumption and OS release");
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*,const char*,bool)>(dataTable[0x34/4])(cache.data,"OwnedMap",true);cache.section=nullptr;currentSection=nullptr;
 for(unsigned i=3;i>0;--i)reinterpret_cast<void(__cdecl*)()>(uintptr_t(heapControlExits[i-1]))();checkHeapControls(true);reinterpret_cast<void(__cdecl*)()>(uintptr_t(exitCallbacks[1]))();
 std::array<uint8_t,88> retiredTracking{};for(const auto& field:std::vector<std::pair<unsigned,uint32_t>>{{0,0x103b6cac},{12,0x10366580},{16,0x1031c308},{20,0x4000},{24,0x103b6ed8},{28,uint32_t(trackingControl)},{32,0x1031ebfc},{40,2}})wr<uint32_t>(retiredTracking.data(),field.first,field.second);require(std::memcmp(reinterpret_cast<void*>(trackingControl),retiredTracking.data(),retiredTracking.size())==0&&!live(controlPayload),"whole independently predicted retired tracking control/string");
 // Independent object predictions above permit only their exact live/retired
 // extents, actual memory owner and total/pending fields in the whole image.
 auto wanted=before;std::memcpy(wanted.data()+0x6702e8,reinterpret_cast<void*>(memoryOwner),36);std::memcpy(wanted.data()+0x670310,reinterpret_cast<void*>(trackingControl),88);for(auto address:controlAddresses)std::memcpy(wanted.data()+address-0x10000000,reinterpret_cast<void*>(address),88);wr<uint32_t>(wanted.data(),0x64549c,total);wr<uint32_t>(wanted.data(),0x6a7630,uint32_t(controlAddresses[2]));require(std::memcmp(image.base,wanted.data(),image.size)==0,"entire image outside independently checked owner/controls/total unchanged");
 for(const auto& b:bindings)wr<uint32_t>(reinterpret_cast<void*>(b.first),0,rd<uint32_t>(runtime.before.data(),b.first-0x10000000));wr<uint32_t>(reinterpret_cast<void*>(0x106941fc),0,0);
 const auto finalMemoryState=memory.observation();auto retired=runtime.stop();require(memory.observation()==finalMemoryState&&rd<uint32_t>(reinterpret_cast<void*>(0x1064549c),0)==total&&std::memcmp(reinterpret_cast<void*>(trackingControl),retiredTracking.data(),retiredTracking.size())==0,"CRT cleanup preserves independently checked retired owner/control/total");checkHeapControls(true);for(auto pair:std::vector<std::pair<uintptr_t,size_t>>{{memoryOwner,36},{trackingControl,88},{controlAddresses[0],88},{controlAddresses[1],88},{controlAddresses[2],88}})std::memcpy(retired.data()+pair.first-0x10000000,reinterpret_cast<void*>(pair.first),pair.second);wr<uint32_t>(retired.data(),0x64549c,total);wr<uint32_t>(retired.data(),0x6a7630,uint32_t(controlAddresses[2]));require(std::memcmp(image.base,retired.data(),image.size)==0,"entire composed image after actual CRT cleanup");image.verify();cache.close();providers.verify();
#else
 cache->retire(section);cache->close();cache->~MapNativeCache();storage.release(cache);
#endif
 guards();require(liveCount()==0,"complete selected guarded storage balance");wire.close();callbacks.close();inputs.close();require(bool(wire)&&bool(callbacks)&&bool(inputs),"composition streams closed");std::cout<<"{\"passed\":true,\"cache_evictions\":3,\"os_calls\":4,\"memory_snapshots\":10,\"allocations\":2,\"total\":"<<total<<"}\n";
 }catch(const std::exception& error){std::cerr<<"MAP_CACHE_FAILED: "<<error.what()<<'\n';return 1;}}
