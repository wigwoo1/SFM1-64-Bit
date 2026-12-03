#pragma once
#include "game_module_acquisition_reference_fixture.h"
// Reference-only named extension. ONE genuine module owner; no altered returns.
struct EmptyPluginDiscoveryReferenceFixture:GameModuleAcquisitionReferenceFixture {
 inline static EmptyPluginDiscoveryReferenceFixture* pluginActive=nullptr;
 std::filesystem::path root;uintptr_t fsBase=0;unsigned entries=0,purges=0,firsts=0,firstReturns=0,ends=0,factories=0,stores=0,internalRetirements=0;
 std::string mounts;
 EmptyPluginDiscoveryReferenceFixture(NativePrivateWorldImageFixture& im,void* fs,const std::filesystem::path& directory,const char* oracle,HMODULE tier)
 :GameModuleAcquisitionReferenceFixture(im,fs,directory,oracle,tier),root(std::filesystem::canonical(directory)){
  require(!pluginActive,"exclusive empty plugin fixture");pluginActive=this;
  fsBase=uintptr_t(GetModuleHandleW(L"filesystem_stdio.dll"));require(fsBase,"genuine live filesystem provider");
  require(methods(filesystem)[16]==fsBase+0xb6a0&&methods(filesystem)[30]==fsBase+0x1ac0&&methods(filesystem)[31]==fsBase+0xfb90&&methods(filesystem)[33]==fsBase+0x10be0&&methods(filesystem)[34]==fsBase+0x10ff0,"authenticated actual enumeration vtable slots");
 }
 void owner(uint32_t helper){
  require(rd<uint32_t>(image.base,0x4025fc)==0x10402604&&rd<uint32_t>(image.base,0x402604)==0x10349b34,"real shared static plugin owner and vptr");
  for(size_t at=0x402608;at<0x40261c;at+=4)require(!rd<uint32_t>(image.base,at),"empty plugin vector/data/capacity/count/cache remain zero");
  require(rd<uint32_t>(image.base,0x40261c)==helper,"precise borrowed helper state");
 }
 void preflight(){
  // Same null path-ID selection used by the authenticated FindFirst wrapper.
  std::array<char,32768> paths{};
  const auto n=reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(methods(filesystem)[16])(filesystem,nullptr,false,paths.data(),int(paths.size()));
  require(n>1&&n<int(paths.size())&&paths[size_t(n)-1]==0&&std::strlen(paths.data())==size_t(n)-1,"complete actual unrestricted ordinary search-path query");mounts=paths.data();
  const auto prefix=WholeAddonAdjustmentReferenceFixture::lowerPath(root.generic_string())+"/";
  size_t at=0;unsigned count=0;while(at<mounts.size()){
   const auto end=mounts.find(';',at);const auto value=mounts.substr(at,end==std::string::npos?std::string::npos:end-at);require(!value.empty(),"no empty external search root");
   const auto resolved=WholeAddonAdjustmentReferenceFixture::lowerPath(std::filesystem::weakly_canonical(value).generic_string())+"/";require(resolved.rfind(prefix,0)==0,"every discoverable ordinary root is inside owned fixture");++count;
   if(end==std::string::npos)break;at=end+1;
  }require(count>0,"actual owned discovery roots");
  for(const auto& item:std::filesystem::recursive_directory_iterator(root)){
   const auto attr=GetFileAttributesW(item.path().c_str());require(attr!=INVALID_FILE_ATTRIBUTES&&!(attr&FILE_ATTRIBUTE_REPARSE_POINT),"owned fixture has no reparse escapes");
   require(WholeAddonAdjustmentReferenceFixture::lowerPath(item.path().extension().string())!=".vdf","owned fixture contains no possible plugin descriptors");
  }
 }
 static void watch(unsigned slot,uint32_t address,CONTEXT& context){
  auto* observer=PrivateX86BoundaryObserverFixture::active;require(observer&&slot<4,"current-thread breakpoint owner");observer->entries[slot]=address;
  switch(slot){case 0:context.Dr0=address;break;case 1:context.Dr1=address;break;case 2:context.Dr2=address;break;default:context.Dr3=address;break;}
 }
 static void pluginObserve(unsigned slot,CONTEXT& c){
  auto& s=*pluginActive;auto* stack=reinterpret_cast<void*>(c.Esp);const auto eip=c.Eip;
  if(eip==0x10122fe0){require(c.Ecx==0x10402604&&s.entries++==0,"whole original discovery receives real static owner");s.owner(0);watch(slot,uint32_t(methods(s.filesystem)[30]),c);}
  else if(eip==0x10122da0){require(c.Ecx==0x10402608&&s.purges++==0,"whole actual empty-vector purge");watch(slot,0x101ca4f0,c);}
  else if(eip==0x101cb600){require(s.firsts==0&&rd<uint32_t>(s.image.base,0x40b7e8)==0xffffffff&&rd<uint32_t>(stack,4)==0x10349bec&&rd<uint32_t>(stack,8)==0&&rd<uint32_t>(stack,12)==0,"first wrapper literal and initial invalid handle");watch(slot,0x101cb647,c);}
  else if(eip==methods(s.filesystem)[30]){require(c.Ecx==uintptr_t(s.filesystem)&&rd<uint32_t>(stack,4)==0x10349bec&&rd<uint32_t>(stack,8)==0x1040b7e8&&s.firsts++==0,"real FindFirst writes original shared handle");watch(slot,uint32_t(s.fsBase+0x1093c),c);}
  else if(eip==s.fsBase+0x1093c){require(s.internalRetirements++==0,"real no-match search-record retirement branch");watch(slot,0x101ca4b0,c);}
  else if(eip==0x101cb647){require(c.Eax==0&&rd<uint32_t>(s.image.base,0x40b7e8)==0xffffffff&&s.firstReturns++==0,"genuine no-match result and invalid handle");watch(slot,0x10123103,c);}
  else if(eip==0x101ca4f0){require(s.ends++==0&&rd<uint32_t>(s.image.base,0x40b7e8)==0xffffffff,"original enumeration end sees retired invalid handle");watch(slot,uint32_t(s.gameFactory),c);}
  else if(eip==0x10123103){require(c.Eax==s.gameFactory&&c.Esi==0x10402604&&rd<uint32_t>(stack,0)==0x10349bac&&rd<uint32_t>(stack,4)==0,"actual live helper factory call with null status");watch(slot,0x10123109,c);}
  else if(eip==s.gameFactory){require(rd<uint32_t>(stack,0)==0x10123105&&rd<uint32_t>(stack,4)==0x10349bac&&rd<uint32_t>(stack,8)==0&&s.factories++==0,"genuine game factory executes from discovery");watch(slot,uint32_t(methods(s.filesystem)[33]),c);}
  else if(eip==0x10123109){require(c.Eax==s.moduleBase+0x5c9754&&c.Esi==0x10402604&&s.stores++==0,"actual factory result reaches original helper store");s.owner(0);require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(c.Eax)),0)==s.moduleBase+0x4bec00,"live real helper vptr");}
  else {throw std::runtime_error("matched-file/next-file/extra close path forbidden in empty discovery");}
  c.EFlags|=0x10000; // Resume the original instruction; no EIP/ESP/EAX changes.
 }
 void discover(const char* wire){
  require(GetModuleHandleW(modulePath.c_str())==reinterpret_cast<HMODULE>(moduleBase),"module remains genuinely live for helper acquisition");owner(0);preflight();
  require(rd<uint32_t>(image.base,0x40b7e8)==0xffffffff,"unborrowed original enumeration handle");
  {PrivateX86BoundaryObserverFixture observer{{0x10122fe0,0x10122da0,0x101cb600,0x1012300e},pluginObserve};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(0x10122fe0)(reinterpret_cast<void*>(0x10402604));observer.configure(false);}
  require(entries==1&&purges==1&&firsts==1&&firstReturns==1&&ends==1&&factories==1&&stores==1&&internalRetirements==1,"exact resumed empty-discovery boundary counts");
  owner(uint32_t(moduleBase+0x5c9754));require(rd<uint32_t>(image.base,0x40b7e8)==0xffffffff,"final shared enumeration handle invalid");
  std::ofstream out(wire,std::ios::binary);require(bool(out),"plugin evidence opens");emit(out,uint32_t(1));for(auto n:{entries,purges,firsts,firstReturns,ends,factories,stores,internalRetirements})emit(out,uint32_t(n));emit(out,uint32_t(0x5c9754));emit(out,uint32_t(0x4bec00));emit(out,uint32_t(0xffffffff));text(out,mounts);out.close();require(bool(out),"plugin evidence complete");
 }
 void run(const char* wire){
  require(!GetModuleHandleW(modulePath.c_str()),"game module absent before filesystem acquisition");
  for(auto at:{0x66c738,0x66ca78,0x66ca80,0x66ca84,0x66ca88,0x66ca8c,0x66ca90,0x66ca94,0x66ca98,0x66ca9c})require(!rd<uint32_t>(image.base,size_t(at)),"initial module/factory/selected aliases empty");
  require(rd<uint8_t>(image.base,0x66c73c)==0,"initial game-factory acquired flag");
  std::array<char,16> filename{};std::memcpy(filename.data(),"server.dll",11);const auto unchanged=filename;
  {PrivateX86BoundaryObserverFixture observer{{0x101caca0,uint32_t(methods(filesystem)[0x70/4]),0x101cae98,0x101cacfc},observe};observer.configure(true);require(reinterpret_cast<bool(__cdecl*)(const char*)>(0x101caca0)(filename.data()),"whole original game acquisition succeeds");observer.configure(false);}
  require(filename==unchanged&&calls==1&&loads==1&&exports==1&&publications==1,"actual acquisition effects and immutable filename");
  require(moduleBase!=0&&rd<uint32_t>(image.base,0x66ca80)==moduleBase,"real published module owner");
  std::array<wchar_t,32768> loaded{};require(GetModuleFileNameW(reinterpret_cast<HMODULE>(moduleBase),loaded.data(),DWORD(loaded.size()))&&std::filesystem::equivalent(modulePath,std::filesystem::path(loaded.data())),"filesystem loaded exact owned server copy");
  gameFactory=uintptr_t(GetProcAddress(reinterpret_cast<HMODULE>(moduleBase),"CreateInterface"));require(gameFactory==moduleBase+0x3895a0&&rd<uint32_t>(image.base,0x66c738)==gameFactory,"genuine resolved exported game factory published");
  auto* cursor=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(moduleBase),0x7037c0)));
  for(const auto& row:registrations){require(uintptr_t(cursor)==moduleBase+row.node&&rd<uint32_t>(cursor,0)==moduleBase+row.factory&&rd<uint32_t>(cursor,4)==moduleBase+row.name,"entire genuine registration chain matches independent CRT order");cursor=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(cursor,8)));}require(!cursor,"no undeclared interface registrations");
  const auto factory=reinterpret_cast<AppFactory>(gameFactory);const std::array<uint32_t,6> cells{{0x66ca84,0x66ca88,0x66ca8c,0x66ca94,0x66ca98,0x66ca9c}};
  for(unsigned i=0;i<queries.size();++i){const auto& item=queries[i];int status=-1;auto* result=factory(item.name.c_str(),&status);require(uintptr_t(result)==(item.object?moduleBase+item.object:0)&&status==(item.object?0:1),"actual factory result/status agrees with static registration selection");require(rd<uint32_t>(image.base,cells[i])==uintptr_t(result),"whole acquisition published every actual queried interface");if(item.vtable)require(rd<uint32_t>(result,0)==moduleBase+item.vtable,"actual file-backed interface vptr identity");}
  require(rd<uint32_t>(image.base,0x66ca90)==4,"actual004 client version selected");
  std::ofstream out(wire,std::ios::binary);require(bool(out),"acquisition wire opens");emit(out,uint32_t(2));record(out,0);
  discover((std::string(wire)+".plugin.bin").c_str());
  for(const auto& section:code)require(std::memcmp(section.first,section.second.data(),section.second.size())==0,"actual server executable sections unchanged before unload");
  unloading=true;{PrivateX86BoundaryObserverFixture observer{{0x101cb4a0,0,0,0},observe};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x101cb4a0)();observer.configure(false);}
  require(unloads==1&&!GetModuleHandleW(modulePath.c_str()),"whole normal unload really retires module");
  for(auto at:{0x66ca78,0x66ca80,0x66ca84,0x66ca88,0x66ca8c})require(!rd<uint32_t>(image.base,size_t(at)),"actual selected aliases cleared on unload");
  require(rd<uint32_t>(image.base,0x40261c)==uint32_t(moduleBase+0x5c9754),"unload retains numeric helper alias;never dereference retired provider");
  record(out,1);out.close();require(bool(out),"complete acquisition wire");guards();
 }
 void predict(std::vector<uint8_t>& expected){
  GameModuleAcquisitionReferenceFixture::predict(expected);
  require(stores==1,"completed empty-discovery helper store");
  // Authenticated original store survives original module unload as NUMERIC alias.
  wr<uint32_t>(expected.data(),0x40261c,uint32_t(moduleBase+0x5c9754));
 }
 ~EmptyPluginDiscoveryReferenceFixture(){pluginActive=nullptr;}
};
