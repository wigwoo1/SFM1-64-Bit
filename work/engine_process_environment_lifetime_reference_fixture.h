#pragma once
// TEST ONLY. Genuine acquisition/initialization, explicit retained owner domain.
// Include engine_keyvalues_reference_fixture.h first. Never zero readiness,
// fabricate a table, or pretend host disposal is original environment cleanup.
#ifndef _WIN64
struct EngineProcessEnvironmentLifetimeReferenceFixture {
 inline static EngineProcessEnvironmentLifetimeReferenceFixture* active=nullptr;
 NativePrivateWorldImageFixture& image;
 std::vector<std::string> expectedEntries;std::vector<void*> strings;
 void* tableOwner=nullptr;void* codepage=nullptr;uintptr_t wideBlock=0;
 unsigned acquisitions=0,releases=0,conversions=0;bool imageRetired=false,threadRetired=false;
 explicit EngineProcessEnvironmentLifetimeReferenceFixture(NativePrivateWorldImageFixture& value,std::vector<std::string> expected):image(value),expectedEntries(std::move(expected)){
  require(!active,"exclusive environment lifetime observer");active=this;
  auto* kernel=GetModuleHandleW(L"kernel32.dll");void* source=nullptr;
  require(!rd<uint32_t>(image.base,0x6c1230)&&!rd<uint32_t>(image.base,0x6c0448)&&!rd<uint32_t>(image.base,0x6c0470),"genuine initially unready environment state");
  {PrivateX86BoundaryObserverFixture observer{{uint32_t(uintptr_t(GetProcAddress(kernel,"GetEnvironmentStringsW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"FreeEnvironmentStringsW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"WideCharToMultiByte"))),0},observe};observer.configure(true);source=reinterpret_cast<void*(__cdecl*)()>(0x102f7994)();observer.configure(false);}
  require(acquisitions==1&&releases==1&&conversions==2&&source&&live(source),"actual OS acquire/ACP conversion/release");
  // Exact caller102E4497 publication of the genuinely acquired block only.
  wr<uint32_t>(image.base,0x6c0470,uint32_t(uintptr_t(source)));
  require(reinterpret_cast<int(__cdecl*)()>(0x102f7663)()==0&&!live(source)&&!rd<uint32_t>(image.base,0x6c0470)&&rd<uint32_t>(image.base,0x6c1230)==1,"actual constructor consumes source and publishes readiness");
  tableOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c0448)));require(live(tableOwner),"genuine live environment table");
  for(size_t i=0;;++i){require((i+1)*4<=block(tableOwner).size,"environment table terminated in owner");auto* p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(tableOwner,i*4)));if(!p)break;require(live(p)&&std::find(strings.begin(),strings.end(),p)==strings.end(),"exclusive live entry allocation");strings.push_back(p);}
  require(strings.size()==expectedEntries.size()&&block(tableOwner).size==(strings.size()+1)*4,"complete exact environment extent");
  // Validate every actual entry against controller-authored OS input,not a
  // snapshot learned from the original output. Sort the expectation into the
  // actual pointer order only after checking unique complete set equality.
  std::vector<std::string> actual;for(auto* p:strings)actual.emplace_back(static_cast<const char*>(p));auto sorted=actual,desired=expectedEntries;std::sort(sorted.begin(),sorted.end());std::sort(desired.begin(),desired.end());require(sorted==desired,"all environment bytes match independent child inputs");expectedEntries=std::move(actual);
  codepage=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x416658)));require(live(codepage)&&block(codepage).size==544,"genuine codepage global owner");checkStorage();
 }
 static void observe(unsigned slot,CONTEXT& c){auto& f=*active;auto* s=reinterpret_cast<void*>(c.Esp);
  if(slot==0)++f.acquisitions;
  else if(slot==1){require(f.wideBlock&&rd<uint32_t>(s,4)==f.wideBlock,"same genuine wide OS owner released");++f.releases;}
  else{require(slot==2&&!rd<uint32_t>(s,4)&&!rd<uint32_t>(s,8),"actual ACP conversion contract");const auto source=rd<uint32_t>(s,12);if(!f.wideBlock)f.wideBlock=source;require(source==f.wideBlock,"same actual wide source");if(!f.conversions)require(!rd<uint32_t>(s,20)&&!rd<uint32_t>(s,24),"actual conversion length pass");else{auto* p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(s,20)));require(live(p)&&block(p).size==rd<uint32_t>(s,24),"actual packed conversion destination");}++f.conversions;}c.EFlags|=0x10000;
 }
 void checkStorage(){require(!imageRetired&&live(tableOwner)&&live(codepage)&&rd<uint32_t>(image.base,0x6c0448)==uintptr_t(tableOwner)&&rd<uint32_t>(image.base,0x6c1230)==1&&rd<uint32_t>(image.base,0x416658)==uintptr_t(codepage),"all genuine process environment publications retained");for(size_t i=0;i<strings.size();++i){require(live(strings[i])&&block(strings[i]).size==expectedEntries[i].size()+1&&rd<uint32_t>(tableOwner,i*4)==uintptr_t(strings[i])&&std::memcmp(strings[i],expectedEntries[i].c_str(),expectedEntries[i].size()+1)==0,"exact original retained environment bytes/identity");}require(!rd<uint32_t>(tableOwner,strings.size()*4),"original table terminator retained");guards();image.verify();}
 char* query(const std::string& name){require(!imageRetired&&!threadRetired,"environment query requires live original thread and image");auto* p=reinterpret_cast<char*(__cdecl*)(const char*)>(0x102e269f)(name.c_str());if(p){auto found=std::find_if(strings.begin(),strings.end(),[&](void* s){return uintptr_t(p)>=uintptr_t(s)&&uintptr_t(p)<uintptr_t(s)+block(s).size;});require(found!=strings.end()&&p==static_cast<char*>(*found)+name.size()+1,"actual getenv returns exact retained owner suffix");}return p;}
 void checkAfterThread(){checkStorage();require(rd<uint32_t>(image.base,0x416228)==UINT32_MAX&&rd<uint32_t>(image.base,0x41622c)==UINT32_MAX&&rd<uint32_t>(codepage,0)==1&&liveCount()==strings.size()+2,"all remaining owners exactly environment entries/table/one codepage reference after actual thread retirement");threadRetired=true;for(const auto& b:blocks)if(b.live){auto* p=b.bytes.get()+32;require(p==tableOwner||p==codepage||std::find(strings.begin(),strings.end(),p)!=strings.end(),"no ignored or unrelated surviving allocation");}}
 void retireImageAndFixtureStorage(){checkAfterThread();auto* old=image.base;const auto size=image.size;require(VirtualFree(old,0,MEM_RELEASE)!=FALSE,"explicit private engine image retirement before backing storage");imageRetired=true;MEMORY_BASIC_INFORMATION memory{};require(VirtualQuery(old,&memory,sizeof(memory))==sizeof(memory)&&memory.State==MEM_FREE&&size>0,"engine memory genuinely unmapped");for(auto* p:strings)release(p);release(tableOwner);release(codepage);require(liveCount()==0,"host fixture disposes declared retained owners only after code and publications cease to exist");guards();}
 ~EngineProcessEnvironmentLifetimeReferenceFixture(){active=nullptr;}
};
#endif
