// ORIGINAL REFERENCE ONLY. Real copied-provider cache lifetime; no Init/device/draw.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include <filesystem>
using AppFactory=void*(__cdecl*)(const char*,int*);
struct ConnectModule {
 std::string name;HMODULE handle=nullptr;AppFactory factory=nullptr;
 std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 ConnectModule(const std::filesystem::path& directory,std::string filename):name(std::move(filename)){
  auto path=directory/name;handle=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(handle!=nullptr,"normal copied provider load");
  std::array<wchar_t,32768> loaded{};require(GetModuleFileNameW(handle,loaded.data(),DWORD(loaded.size()))&&std::filesystem::equivalent(path,std::filesystem::path(loaded.data())),"actual private provider path");
  factory=reinterpret_cast<AppFactory>(GetProcAddress(handle,"CreateInterface"));require(factory!=nullptr,"real provider factory");auto* b=reinterpret_cast<const uint8_t*>(handle);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
  for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({b+s.VirtualAddress,std::vector<uint8_t>(b+s.VirtualAddress,b+s.VirtualAddress+s.Misc.VirtualSize)});}
 }
 void verify()const{for(const auto& r:code)require(std::memcmp(r.first,r.second.data(),r.second.size())==0,"provider code unchanged");}
 ~ConnectModule(){if(handle)FreeLibrary(handle);}
};
std::vector<ConnectModule*> providerList;std::vector<std::pair<std::string,int>> factoryQueries;
void* surfaceSystem=nullptr;
void* __cdecl appFactory(const char* name,int* status){
 // The original app-system group queries registered IAppSystem objects before
 // additional factories. MatSystemSurface006 is a real QueryInterface result,
 // not an exported CreateInterface registration. This host supplies one actual
 // surface system plus the declared real module factories, not a full app group.
 if(surfaceSystem){auto* v=*static_cast<uintptr_t**>(surfaceSystem);auto* value=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(v[2])(surfaceSystem,name);if(value){factoryQueries.push_back({name,8});if(status)*status=0;return value;}}
 for(unsigned i=0;i<providerList.size();++i){int actual=-7;auto* value=providerList[i]->factory(name,&actual);if(value){require(actual==0,"real successful factory status");factoryQueries.push_back({name,int(i)});if(status)*status=actual;return value;}}factoryQueries.push_back({name,-1});if(status)*status=1;return nullptr;}
uintptr_t* methods(void* p){require(p!=nullptr,"real nonnull interface");return *static_cast<uintptr_t**>(p);}
void* query(const char* name){int status=-1;auto* p=appFactory(name,&status);if(!p||status!=0)throw std::runtime_error(std::string("required genuine interface missing: ")+name);return p;}
void connectObject(void* object){require(reinterpret_cast<bool(__thiscall*)(void*,AppFactory)>(methods(object)[0])(object,appFactory),"real provider Connect succeeds");}
void disconnectObject(void* object){reinterpret_cast<void(__thiscall*)(void*)>(methods(object)[1])(object);}
void* engineObject=nullptr;void* actualFilesystem=nullptr;void* actualModel=nullptr;void* actualPrecache=nullptr;
unsigned precacheRegistrations=0;
unsigned engineEntries=0,bindingsPublished=0,materialSetups=0,notifySets=0,notifyClears=0;
void observe(unsigned slot,CONTEXT& c){
 if(slot==0){require(c.Ecx==uintptr_t(engineObject)&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==uintptr_t(&appFactory),"whole real CEngineAPI Connect receiver and actual factory");++engineEntries;}
 else if(slot==1){require(rd<uint32_t>(reinterpret_cast<void*>(0x10643f20),0)==uintptr_t(actualFilesystem)&&rd<uint32_t>(reinterpret_cast<void*>(0x10694174),0)==uintptr_t(actualFilesystem),"actual engine Connect publishes acquired filesystem alias without field writes");++bindingsPublished;}
 else if(slot==2){require(c.Ecx==uintptr_t(actualPrecache)&&precacheRegistrations<5,"actual precache registration receiver and count");auto* stack=reinterpret_cast<void*>(c.Esp);require(rd<uint32_t>(stack,8)==precacheRegistrations&&rd<uint32_t>(stack,4)==rd<uint32_t>(reinterpret_cast<void*>(0x106ba090),precacheRegistrations*4),"actual registration consumes unchanged engine handler table in order");++precacheRegistrations;}
 else{require(c.Ecx==uintptr_t(actualModel),"actual model notification setter receiver");auto value=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);if(value==0x10401488)++notifySets;else{require(value==0,"actual model notification removal argument");++notifyClears;}}
 c.EFlags|=0x10000;
}
LONG WINAPI localFault(EXCEPTION_POINTERS* p){if(p&&p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){MEMORY_BASIC_INFORMATION m{};VirtualQuery(reinterpret_cast<void*>(p->ContextRecord->Eip),&m,sizeof(m));std::array<char,32768> name{};if(m.AllocationBase)GetModuleFileNameA(static_cast<HMODULE>(m.AllocationBase),name.data(),DWORD(name.size()));std::cerr<<"PRIVATE_FAULT eip="<<std::hex<<p->ContextRecord->Eip<<" module="<<name.data()<<" rva="<<(p->ContextRecord->Eip-uintptr_t(m.AllocationBase))<<'\n';}return EXCEPTION_CONTINUE_SEARCH;}
#include "engine_cache_lifetime_reference_fixture.h"
#include "whole_addon_adjustment_reference_fixture.h"
int main(int argc,char** argv){try{
 require(argc==7,"private engine/providers/report/disposable-addon-root/kernel-imports/independent-parser-oracle");auto directory=std::filesystem::canonical(argv[2]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private copied DLL directory");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,localFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers foundational(argv[2]);std::vector<std::unique_ptr<ConnectModule>> modules;
 for(const char* name:{"vstdlib.dll","filesystem_stdio.dll","shaderapidx9.dll","materialsystem.dll","studiorender.dll","datacache.dll","vphysics.dll","inputsystem.dll","vguimatsurface.dll","soundemittersystem.dll","valve_avi.dll","video_services.dll"}){std::cerr<<"STAGE load "<<name<<'\n';modules.push_back(std::make_unique<ConnectModule>(directory,name));providerList.push_back(modules.back().get());}
 {int status=-1;surfaceSystem=modules[8]->factory("VGUI_Surface031",&status);require(surfaceSystem&&status==0&&methods(surfaceSystem)[2]==uintptr_t(modules[8]->handle)+0x75e0,"actual surface IAppSystem QueryInterface method");require(modules[8]->factory("MatSystemSurface006",nullptr)==nullptr&&query("MatSystemSurface006")==surfaceSystem,"surface acquired through genuine QueryInterface,not invented factory answer");}
 auto* console=query("VEngineCvar007");std::cerr<<"STAGE console Connect\n";connectObject(console);
 actualFilesystem=query("VFileSystem017");std::cerr<<"STAGE filesystem Connect\n";connectObject(actualFilesystem);
 auto* material=query("VMaterialSystem080");auto* matUnit=modules[3].get();require(methods(material)==reinterpret_cast<uintptr_t*>(uintptr_t(matUnit->handle)+0x984cc),"actual material primary vtable");
 std::cerr<<"STAGE real SetShaderAPI default\n";reinterpret_cast<void(__thiscall*)(void*,const char*)>(methods(material)[9])(material,nullptr);
 std::cerr<<"STAGE material filesystem acquisition\n";auto fsFactory=modules[1]->factory;reinterpret_cast<void(__cdecl*)(AppFactory*,int)>(uintptr_t(matUnit->handle)+0x74fa0)(&fsFactory,1);
 std::cerr<<"STAGE material Connect\n";connectObject(material);
 auto* data=query("VDataCache003");actualModel=query("MDLCache004");std::cerr<<"STAGE data Connect\n";connectObject(data);std::cerr<<"STAGE model Connect\n";connectObject(actualModel);
 actualPrecache=query("VPrecacheSystem001");require(uintptr_t(actualPrecache)==uintptr_t(modules[5]->handle)+0x3ee18&&methods(actualPrecache)==reinterpret_cast<uintptr_t*>(uintptr_t(modules[5]->handle)+0x2b318)&&methods(actualPrecache)[0]==uintptr_t(modules[5]->handle)+0xfac0&&methods(actualPrecache)[1]==uintptr_t(modules[5]->handle)+0xfb00&&methods(actualPrecache)[10]==uintptr_t(modules[5]->handle)+0xf940,"genuine datacache precache object,Connect,Disconnect and registration identities");
 std::vector<uint8_t> precacheBefore(static_cast<uint8_t*>(actualPrecache),static_cast<uint8_t*>(actualPrecache)+0x194);
 std::cerr<<"STAGE precache Connect\n";connectObject(actualPrecache);
 // Bind actual imported services, not fake warning/command-line answers.
 for(const auto& p:std::vector<std::pair<uint32_t,const char*>>{{0x1031a4d0,"CommandLine"},{0x1031a4dc,"Error"},{0x1031a4e4,"Warning"}}){auto f=GetProcAddress(foundational.tier,p.second);require(f,"actual tier0 import");wr<uint32_t>(image.base,p.first-0x10000000,uint32_t(uintptr_t(f)));}
 AddonRegistryTransferReferenceFixture::bind(image);WholeAddonAdjustmentReferenceFixture::bind(image,argv[5],foundational.tier);EngineCRTReferenceFixture runtime(image);EngineCacheOwnersReferenceFixture cacheOwners(image);engineObject=reinterpret_cast<void*(__cdecl*)()>(0x101cbf60)();require(engineObject==reinterpret_cast<void*>(0x1040b8a4)&&methods(engineObject)[0]==0x101cdfc0&&methods(engineObject)[1]==0x101ce100,"genuine compiled CEngineAPI singleton/accessor/vtable");
 const auto beforeNotify=rd<uint32_t>(material,0x2a00);require(beforeNotify==0,"initial material proxy factory absent");std::vector<void*> answers;std::vector<uint32_t> cells;std::vector<unsigned> bound;
 for(unsigned i=0;i<56;++i){auto at=0x1040e8e8+i*8;auto* name=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(image.base,at-0x10000000)));answers.push_back(appFactory(name,nullptr));cells.push_back(rd<uint32_t>(image.base,at+4-0x10000000));require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(cells.back())),0)==0,"initial genuine alias cell empty");if(answers.back())bound.push_back(i);}
 for(const char* name:{"MaterialSystemHardwareConfig013","DebugTextureInfo001","VStudioRender026","MatSystemSurface006","VSoundEmitter003","InputSystemVersion001","VPhysics031","VAvi001","VBik001"})query(name);
 auto* avi=query("VAvi001");auto* bik=query("VBik001");auto* video=query("IVideoServices002");
 require(appFactory("ResourceSystem004",nullptr)==nullptr&&query("VPrecacheSystem001")==actualPrecache,"actual optional resource absence and genuine precache provider presence");
 // This sealed-image profile does not run all engine static constructors. Its
 // five handler slots are genuinely zero, not overwritten to skip callbacks.
 // Observe all five real registrations; populated-handler behavior is separate.
 for(unsigned i=0;i<5;++i)require(rd<uint32_t>(image.base,0x6ba090+i*4)==0&&rd<uint32_t>(actualPrecache,4+i*4)==0,"admitted unchanged empty-handler reference profile");
 require(rd<uint8_t>(image.base,0x6ba041)==0,"initial actual once-only flag");factoryQueries.clear();
 std::cerr<<"STAGE whole engine Connect\n";{PrivateX86BoundaryObserverFixture observer{{0x101cdfc0,0x101ce009,uint32_t(methods(actualPrecache)[10]),uint32_t(methods(actualModel)[8])},observe};observer.configure(true);require(reinterpret_cast<bool(__thiscall*)(void*,AppFactory)>(methods(engineObject)[0])(engineObject,appFactory),"whole engine Connect returns actual success");observer.configure(false);}
 require(engineEntries==1&&bindingsPublished==1&&precacheRegistrations==5&&notifySets==1&&notifyClears==0&&rd<uint8_t>(image.base,0x6ba041)==1,"whole Connect consumes real precache provider and completes once-only registration");
 require(rd<uint32_t>(image.base,0x643f20)==uintptr_t(actualFilesystem)&&rd<uint32_t>(material,0x2a00)==0x104010f8,"real runtime filesystem and material proxy-factory installation");
 for(unsigned i=0;i<56;++i)require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(cells[i])),0)==uintptr_t(answers[i]),"all56 acquired aliases equal genuine preflight factory identities");require(rd<uint32_t>(image.base,0x694230)==bound.size()&&rd<uint32_t>(image.base,0x69422c)==1,"real binding history/phase");
 auto connectQueries=factoryQueries;std::cerr<<"STAGE complete genuine model/material cache pair\n";cacheOwners.run(material,matUnit->handle,modules[2]->handle,modules[5]->handle,std::string(argv[3])+".cache.bin");WholeAddonAdjustmentReferenceFixture addon(image,cacheOwners,actualFilesystem,modules[1]->handle,material,matUnit->handle,argv[4]);addon.run(std::string(argv[3])+".addon.bin");addon.stop();std::cerr<<"STAGE whole engine Disconnect\n";{PrivateX86BoundaryObserverFixture observer{{uint32_t(methods(actualModel)[8]),0,0,0},[](unsigned,CONTEXT& c){observe(3,c);}};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(methods(engineObject)[1])(engineObject);observer.configure(false);}
 require(notifyClears==1&&rd<uint32_t>(image.base,0x643f20)==0&&rd<uint32_t>(image.base,0x66ca74)==0&&rd<uint32_t>(image.base,0x69422c)==0,"whole Disconnect removes model callback and runtime/factory bindings");for(auto cell:cells)require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(cell)),0)==0,"all acquired aliases cleared before providers retire");
 // Engine Disconnect leaves the borrowed material proxy object installed. Clear
 // it via the real API before releasing this PRIVATE engine image later.
 std::cerr<<"STAGE explicit borrowed proxy unbind\n";reinterpret_cast<void(__thiscall*)(void*,void*)>(methods(material)[0xf4/4])(material,nullptr);require(rd<uint32_t>(material,0x2a00)==0,"actual API unbinds borrowed material proxy factory");
 std::cerr<<"STAGE precache/model/data/material/filesystem/console Disconnect\n";disconnectObject(actualPrecache);require(std::memcmp(actualPrecache,precacheBefore.data(),precacheBefore.size())==0,"entire genuine precache object preserved through empty registrations and Disconnect");disconnectObject(actualModel);disconnectObject(data);disconnectObject(material);reinterpret_cast<void(__cdecl*)()>(uintptr_t(matUnit->handle)+0x74fb0)();disconnectObject(actualFilesystem);disconnectObject(console);
 auto expected=runtime.stop();addon.predictRetired(expected,argv[6]);wr<uint32_t>(expected.data(),0x694230,uint32_t(bound.size()));for(unsigned j=0;j<bound.size();++j){wr<uint32_t>(expected.data(),0x693f80+j*8,cells[bound[j]]);wr<uint32_t>(expected.data(),0x693f84+j*8,0);}
 // Whole Disconnect clears physics/Hammer/runtime bindings but deliberately
 // does not clear the three extra video globals assigned by whole Connect.
 wr<uint32_t>(expected.data(),0x66d52c,uint32_t(uintptr_t(avi)));wr<uint32_t>(expected.data(),0x66d530,uint32_t(uintptr_t(bik)));wr<uint32_t>(expected.data(),0x66d534,uint32_t(uintptr_t(video)));
 wr<uint8_t>(expected.data(),0x6ba041,1); // genuine once flag is not cleared by Disconnect
 if(std::memcmp(image.base,expected.data(),image.size)!=0){std::ofstream diff(std::string(argv[3])+".differences.local.txt");for(size_t i=0;i<image.size;++i)if(image.base[i]!=expected[i])diff<<std::hex<<(0x10000000+i)<<" "<<unsigned(expected[i])<<" "<<unsigned(image.base[i])<<'\n';throw std::runtime_error("unexpected engine image mutation outside independently predicted lifetime/history");}
 image.verify();foundational.verify();for(const auto& module:modules)module->verify();require(liveCount()==0,"all selected engine allocations retired");
 std::ofstream out(argv[3]);out<<"{\"passed\":true,\"engine_connect\":true,\"engine_disconnect\":true,\"bound_cells\":"<<bound.size()<<",\"precache_registrations\":"<<precacheRegistrations<<",\"precache_handler_profile\":\"unmodified empty static slots\",\"resource_present\":false,\"queries\":[";for(unsigned i=0;i<connectQueries.size();++i){if(i)out<<',';out<<"{\"name\":\""<<connectQueries[i].first<<"\",\"provider\":"<<connectQueries[i].second<<'}';}out<<"],\"original_code_unchanged\":true,\"init_or_device_called\":false,\"cache_cycles\":4,\"model_render_constructor_and_cleanup\":true,\"complete_model_and_material_cache_pair\":true,\"whole_addon_calls\":3,\"registry_fixture_retired\":true}\n";out.close();require(bool(out),"report closes");
 surfaceSystem=nullptr;providerList.clear();while(!modules.empty())modules.pop_back();std::cout<<"{\"passed\":true,\"bound_cells\":"<<bound.size()<<"}\n";
 }catch(const std::exception& e){std::cerr<<"ENGINE_CONNECT_FAILED: "<<e.what()<<'\n';return 1;}}
