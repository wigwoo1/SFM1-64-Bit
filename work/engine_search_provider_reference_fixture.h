#pragma once
// TEST ONLY named provider ABI/bootstrap helpers extracted from frozen addon probe.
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
