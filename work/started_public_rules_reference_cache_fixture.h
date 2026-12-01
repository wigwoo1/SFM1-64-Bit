#pragma once
// TEST ONLY: genuine normally initialized private cache plus real collection
// startup. No desired membership, startup flag, callback or cache answers.
struct StartedPublicRulesReferenceCache {
 FinalRulesReferenceFixture& f; HMODULE module=nullptr;
 void* data=nullptr;void* mdl=nullptr;unsigned thread=0;
 std::array<void*,3> parts{};std::vector<uintptr_t> cleanups;
 std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
 std::vector<std::array<uint32_t,5>> calls;
 uintptr_t rulesIdentity=0;std::array<void*,2> buffers{};bool collectionsClosed=false,closed=false;std::ostream* lifecycleWire=nullptr;
 using Factory=void*(__cdecl*)(const char*,int*);
 inline static StartedPublicRulesReferenceCache* current=nullptr;
 static uintptr_t* table(void* p){return *static_cast<uintptr_t**>(p);}
 static void* __cdecl services(const char* name,int* status){
  require(current&&current->module,"live genuine cache factory routing");
  for(auto providerModule:{current->module,GetModuleHandleA("vstdlib.dll")}){
   require(providerModule,"actual private factory module");auto factory=reinterpret_cast<Factory>(GetProcAddress(providerModule,"CreateInterface"));require(factory,"actual factory export");
   int actual=-77;auto* p=factory(name,&actual);if(p){require(actual==0,"actual factory success status");if(status)*status=actual;return p;}
   require(actual==1,"actual factory unavailable status");
  }
  if(status)*status=1;return nullptr;
 }
 static void capture(unsigned slot,CONTEXT& c){
  require(current&&slot==0&&current->cleanups.size()<2,"bounded real collection cleanup capture");
  const auto value=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);
  require(value==uintptr_t(current->f.server.at(current->cleanups.empty()?0x10434260:0x10434270)),"actual collection cleanup identity");
  current->cleanups.push_back(value);PrivateX86BoundaryObserverFixture::returnCdecl(c);
 }
 static void observe(unsigned slot,CONTEXT& c){
  auto& a=*current;require(slot<3&&a.calls.size()<7,"bounded resumed original startup trace");unsigned id=1;
  if(slot<2){id=0;for(unsigned i=0;i<3;++i)if(c.Ecx==uintptr_t(a.parts[i]))id=i+1;require(id!=0,"actual section entry receiver");}
  else require(c.Ecx==uintptr_t(a.f.server.at(0x10638418)),"actual config Init receiver");
  std::array<uint32_t,5> row{{slot,id,0,0,0}};
  for(unsigned i=0;i<3;++i){const auto p=rd<uint32_t>(a.parts[i],0xc+a.thread*4);row[i+2]=p?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(p)),0):0;}
  a.calls.push_back(row);c.EFlags|=0x10000;
 }
 StartedPublicRulesReferenceCache(FinalRulesReferenceFixture& fixture,const char* directory):f(fixture){
  require(!current&&!GetModuleHandleA("datacache.dll"),"exclusive cache load after genuine full server setup");current=this;
  const auto path=std::filesystem::canonical(std::filesystem::path(directory)/"datacache.dll");require(path.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private cache path");
  module=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(module,"normal private cache initialization");
  std::array<wchar_t,32768> actual{};require(GetModuleFileNameW(module,actual.data(),DWORD(actual.size()))!=0&&std::filesystem::equivalent(path,actual.data()),"exact private module loaded");
  auto* base=reinterpret_cast<const uint8_t*>(module);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
  require(nt->FileHeader.Machine==IMAGE_FILE_MACHINE_I386,"reference cache x86");for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({base+s.VirtualAddress,std::vector<uint8_t>(base+s.VirtualAddress,base+s.VirtualAddress+s.Misc.VirtualSize)});}
  auto factory=reinterpret_cast<Factory>(GetProcAddress(module,"CreateInterface"));require(factory,"real cache factory");int status=-77;
  data=factory("VDataCache003",&status);require(data&&status==0,"actual backing singleton");mdl=factory("MDLCache004",&status);require(mdl&&status==0,"actual model singleton");
  using Connect=bool(__thiscall*)(void*,Factory);using Init=int(__thiscall*)(void*);
  require(reinterpret_cast<Connect>(table(data)[0])(data,services)&&reinterpret_cast<Connect>(table(mdl)[0])(mdl,services),"genuine cache Connect");
  require(reinterpret_cast<Init>(table(data)[3])(data)==1&&reinterpret_cast<Init>(table(mdl)[3])(mdl)==1,"genuine cache Init");
  f.crt.bind(0x106de26c,uint32_t(uintptr_t(mdl)));
  auto tier=GetModuleHandleA("tier0.dll");auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(tier,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto id=GetProcAddress(tier,"?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A");require(get&&id,"genuine thread index exports");thread=unsigned(uintptr_t(get(id)));require(thread<32,"actual main thread slot");
  for(unsigned i=0;i<3;++i){parts[i]=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(mdl,0xc+4*i)));require(parts[i]&&rd<uint32_t>(parts[i],0xb4)==uintptr_t(mdl)+8&&rd<uint32_t>(parts[i],0xbc)==uintptr_t(data),"actual model-owned section provenance");}
  require(rd<uint8_t>(f.server.at(0x10638a34),0)==0&&rd<uint32_t>(f.server.at(0x10638a44),0)==uintptr_t(f.server.at(0x10638418))&&rd<uint32_t>(f.server.at(0x10638a48),0)==0,"genuine nonempty ordinary startup input");
  {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(f.server.at(0x103ebfce))),0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(f.server.at(0x1041dc50))();reinterpret_cast<void(__cdecl*)()>(f.server.at(0x1041dc80))();observer.configure(false);}
 }
 void verify()const{for(const auto& span:code)require(std::memcmp(span.first,span.second.data(),span.second.size())==0,"cache executable code intact");f.server.verify();guards();}
 void start(){
  require(calls.empty()&&!closed,"one real startup");const auto base=uintptr_t(module);
  {PrivateX86BoundaryObserverFixture observer{{uint32_t(base+0x1f10),uint32_t(base+0x2080),uint32_t(uintptr_t(f.server.at(0x102468e0))),0},observe};observer.configure(true);require(reinterpret_cast<bool(__cdecl*)()>(f.server.at(0x101637d0))(),"actual nonempty startup succeeds");observer.configure(false);}
  require(calls.size()==7&&rd<uint8_t>(f.server.at(0x10638a34),0)==1,"actual startup/init executed");verify();
 }
 unsigned identity(uintptr_t p)const{
  if(!p)return 0;if(p==0xa5a5a5a5u)return 0xa5a5a5a5u;if(p==uintptr_t(f.server.at(0x10638418)))return 1;
  require(rulesIdentity&&p==rulesIdentity,"actual active or retained rules identity");return 2;
 }
 void snapshot(std::ostream& out,unsigned phase){
  require(phase<=6&&collectionsClosed==(phase==6),"explicit started collection lifecycle");if(!phase)lifecycleWire=&out;if(f.rules)rulesIdentity=uintptr_t(f.rules);
  emit(out,uint32_t(phase));emit(out,uint32_t(rd<uint8_t>(f.server.at(0x10638a34),0)));emit(out,uint32_t(identity(rd<uint32_t>(f.server.at(0x10638a44),0))));emit(out,uint32_t(identity(rd<uint32_t>(f.server.at(0x10638a48),0))));
  for(unsigned n=0;n<2;++n){auto* collection=f.server.at(n?0x105b33dc:0x105b33c8);const auto capacity=rd<uint32_t>(collection,4),count=rd<uint32_t>(collection,12);require(count<=capacity&&capacity<=4,"bounded actual system vectors");emit(out,capacity);emit(out,count);
   auto* memory=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(collection,0)));if(!collectionsClosed&&capacity){require(memory&&live(memory)&&block(memory).size==capacity*4&&rd<uint32_t>(collection,16)==uintptr_t(memory),"whole actual collection owner");buffers[n]=memory;for(unsigned i=0;i<capacity;++i)emit(out,uint32_t(identity(rd<uint32_t>(memory,4*i))));}
   if(collectionsClosed)require(!capacity&&!count&&!live(buffers[n]),"collection buffers genuinely freed once");
  }
  for(auto* part:parts){const auto frame=rd<uint32_t>(part,0xc+thread*4);emit(out,uint32_t(frame?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),0):0));emit(out,rd<uint32_t>(part,0xd4));require(!frame,"snapshot outside cache frame");for(unsigned i=0;i<32;++i)require(rd<uint32_t>(part,0xc+4*i)==0,"no hidden cache frames");}
  emit(out,uint32_t(calls.size()));for(const auto& row:calls)for(auto value:row)emit(out,value);verify();require(bool(out),"started wire write");
 }
 void closeCollections(){require(!closed&&!collectionsClosed&&!f.rules,"rules retire before collection storage");for(auto address:{0x105b33c8u,0x105b33dcu})require(rd<uint32_t>(f.server.at(address),12)==0,"actual config and rules removed before freeing collections");for(size_t i=cleanups.size();i>0;--i)reinterpret_cast<void(__cdecl*)()>(cleanups[i-1])();collectionsClosed=true;verify();}
 void stop(){require(collectionsClosed&&!closed,"systems retire before cache providers");using Fn=void(__thiscall*)(void*);reinterpret_cast<Fn>(table(mdl)[4])(mdl);reinterpret_cast<Fn>(table(data)[4])(data);reinterpret_cast<Fn>(table(mdl)[1])(mdl);reinterpret_cast<Fn>(table(data)[1])(data);verify();require(FreeLibrary(module)!=0,"normal cache provider unload");module=nullptr;closed=true;current=nullptr;}
 ~StartedPublicRulesReferenceCache(){if(module&&!std::uncaught_exceptions())FreeLibrary(module);}
};
void observeStartedRulesRetired(FinalRulesReferenceFixture& f){
 auto* service=StartedPublicRulesReferenceCache::current;require(service&&&service->f==&f&&service->lifecycleWire&&!f.rules,"real completed rules deletion before config cleanup");
 service->snapshot(*service->lifecycleWire,4);
}
