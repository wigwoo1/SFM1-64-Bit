#pragma once
#include "empty_plugin_discovery_reference_fixture.h"
#include "game_factory_query_reference_fixture.h"
// ONE genuine module lifetime. Original service-binding/retirement only.
struct ServerServiceBindingReferenceFixture:EmptyPluginDiscoveryReferenceFixture {
 using EmptyPluginDiscoveryReferenceFixture::EmptyPluginDiscoveryReferenceFixture;
 struct Alias {std::string name;uint32_t cell;void* value=nullptr;};
 const char* bindingOracle=nullptr;std::vector<Alias> aliases;
 inline static ServerServiceBindingReferenceFixture* bindingActive=nullptr;
 GameFactoryQueryReferenceFixture* queryAdmission=nullptr;unsigned trampolines=0,binders=0,disconnects=0,bindingQueries=0;
 static void bindingObserve(unsigned slot,CONTEXT& c){auto& s=*bindingActive;s.queryAdmission->admit();auto* sp=reinterpret_cast<void*>(c.Esp);
  if(slot==0){require(c.Eip==s.moduleBase+0x38ba50&&rd<uint32_t>(sp,8)==1,"genuine trampoline and factory count");auto* factories=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(sp,4)));require(rd<uint32_t>(factories,0)==0x101caa70,"actual original engine-facing factory argument");++s.trampolines;}
  else if(slot==1){require(c.Eip==s.moduleBase+0x3608c0,"whole real binder");++s.binders;}
  else if(slot==2){require(c.Eip==s.moduleBase+0x360a10,"whole matching disconnect");++s.disconnects;}
  else {require(c.Eip==0x101caa70&&s.bindingQueries<s.aliases.size()&&rd<uint32_t>(sp,8)==0,"actual binder query uses null status");require(s.aliases[s.bindingQueries].name==reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(sp,4))),"actual binder table query order");++s.bindingQueries;}
  c.EFlags|=0x10000;
 }
 void bindServices(const char* wire){
  require(bindingOracle&&!bindingActive,"exclusive binding input/lifetime");bindingActive=this;
  require(GetModuleHandleW(modulePath.c_str())==reinterpret_cast<HMODULE>(moduleBase),"binding occurs inside genuine module lifetime");
  auto* base=reinterpret_cast<uint8_t*>(moduleBase);
  std::ifstream in(bindingOracle,std::ios::binary);require(bool(in)&&word(in)==56,"complete independent binding table");
  for(unsigned i=0;i<56;++i){const auto n=word(in);require(n&&n<128,"bounded binding name");Alias row;row.name.resize(n);in.read(row.name.data(),n);require(bool(in),"binding name bytes");row.cell=word(in);require(row.cell>=0x6de1b0&&row.cell<=0x6de290,"alias inside authenticated service window");require(std::strcmp(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(base,0x5f1d00+i*8))),row.name.c_str())==0,"actual table name agrees with oracle");require(rd<uint32_t>(base,0x5f1d04+i*8)==moduleBase+row.cell,"actual table alias agrees with independent oracle");require(!rd<uint32_t>(base,row.cell),"initial server alias genuinely empty");aliases.push_back(std::move(row));}
  require(in.peek()==std::char_traits<char>::eof(),"binding oracle fully consumed");
  require(!rd<uint32_t>(base,0x6de294)&&!rd<uint32_t>(base,0x6de298),"initial actual binding depth/history count zero");
  constexpr size_t first=0x6ddfe8,bytes=0x6de29c-first;
  std::vector<uint8_t> expected(base+first,base+first+bytes);
  for(size_t i=0;i<0x1c8;++i)require(expected[i]==0,"actual initial history storage zero");
  GameFactoryQueryReferenceFixture admission(image);queryAdmission=&admission;
  unsigned successes=0;for(auto& row:aliases){admission.admit();int status=-1;row.value=appFactory(row.name.c_str(),&status);require(status==(row.value?0:1),"genuine provider input identity/status");if(row.value)++successes;}
  require(std::memcmp(base+first,expected.data(),bytes)==0,"provider input query leaves server state unchanged");
  std::ofstream out(wire,std::ios::binary);require(bool(out),"binding wire opens");emit(out,uint32_t(3));
  auto recordStage=[&](unsigned stage){emit(out,uint32_t(stage));emit(out,rd<uint32_t>(base,0x6de294));const auto count=rd<uint32_t>(base,0x6de298);emit(out,count);for(const auto& a:aliases)emit(out,uint32_t(rd<uint32_t>(base,a.cell)!=0));for(unsigned j=0;j<count;++j){emit(out,uint32_t(rd<uint32_t>(base,first+j*8)-moduleBase));emit(out,rd<uint32_t>(base,first+j*8+4));}};
  recordStage(0);
  AppFactory factory=reinterpret_cast<AppFactory>(0x101caa70);
  {PrivateX86BoundaryObserverFixture o{{uint32_t(moduleBase+0x38ba50),uint32_t(moduleBase+0x3608c0),uint32_t(moduleBase+0x360a10),0x101caa70},bindingObserve};o.configure(true);reinterpret_cast<void(__cdecl*)(AppFactory*,int)>(moduleBase+0x38ba50)(&factory,1);o.configure(false);}
  unsigned history=0;for(const auto& row:aliases){wr<uint32_t>(expected.data(),row.cell-first,uint32_t(uintptr_t(row.value)));if(row.value){wr<uint32_t>(expected.data(),history*8,uint32_t(moduleBase+row.cell));wr<uint32_t>(expected.data(),history*8+4,0);++history;}}
  wr<uint32_t>(expected.data(),0x6de294-first,1);wr<uint32_t>(expected.data(),0x6de298-first,history);
  require(successes==history&&trampolines==1&&binders==1&&bindingQueries==56&&disconnects==0,"complete genuine binding/query counts");
  require(std::memcmp(base+first,expected.data(),bytes)==0,"entire admitted server history/alias window equals independent pre-operation prediction");recordStage(1);admission.admit();
  {PrivateX86BoundaryObserverFixture o{{uint32_t(moduleBase+0x38ba50),uint32_t(moduleBase+0x3608c0),uint32_t(moduleBase+0x360a10),0x101caa70},bindingObserve};o.configure(true);reinterpret_cast<void(__cdecl*)()>(moduleBase+0x360a10)();o.configure(false);}
  for(const auto& row:aliases)if(row.value)wr<uint32_t>(expected.data(),row.cell-first,0);wr<uint32_t>(expected.data(),0x6de294-first,0);
  require(disconnects==1&&bindingQueries==56&&rd<uint32_t>(base,0x6de298)==history,"disconnect clears aliases but retains real history count/records");require(std::memcmp(base+first,expected.data(),bytes)==0,"entire declared server window retirement independently predicted");recordStage(2);admission.admit();
  emit(out,uint32_t(trampolines));emit(out,uint32_t(binders));emit(out,uint32_t(disconnects));emit(out,uint32_t(bindingQueries));out.close();require(bool(out),"binding wire complete");queryAdmission=nullptr;bindingActive=nullptr;guards();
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
  bindServices((std::string(wire)+".binding.bin").c_str());
  for(const auto& section:code)require(std::memcmp(section.first,section.second.data(),section.second.size())==0,"actual server executable sections unchanged before unload");
  unloading=true;{PrivateX86BoundaryObserverFixture observer{{0x101cb4a0,0,0,0},observe};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x101cb4a0)();observer.configure(false);}
  require(unloads==1&&!GetModuleHandleW(modulePath.c_str()),"whole normal unload really retires module");
  for(auto at:{0x66ca78,0x66ca80,0x66ca84,0x66ca88,0x66ca8c})require(!rd<uint32_t>(image.base,size_t(at)),"actual selected aliases cleared on unload");
  require(rd<uint32_t>(image.base,0x40261c)==uint32_t(moduleBase+0x5c9754),"unload retains numeric helper alias;never dereference retired provider");
  record(out,1);out.close();require(bool(out),"complete acquisition wire");guards();
 }
};
