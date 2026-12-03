#pragma once
// Original-reference composition; filesystem owns the genuine module load.
struct GameModuleAcquisitionReferenceFixture {
 struct Registration {uint32_t node,factory,name;};
 struct Query {std::string name;uint32_t object,vtable;};
 inline static GameModuleAcquisitionReferenceFixture* active=nullptr;
 NativePrivateWorldImageFixture& image;void* filesystem;
 std::filesystem::path modulePath;std::vector<Registration> registrations;std::vector<Query> queries;
 uintptr_t moduleBase=0,gameFactory=0,diagnosticImport=0;unsigned calls=0,loads=0,exports=0,publications=0,unloads=0;
 bool unloading=false;std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;

 static uint32_t word(std::istream& in){uint32_t value=0;in.read(reinterpret_cast<char*>(&value),4);require(bool(in),"complete game oracle scalar");return value;}
 GameModuleAcquisitionReferenceFixture(NativePrivateWorldImageFixture& im,void* fs,const std::filesystem::path& root,const char* oracle,HMODULE tier)
 :image(im),filesystem(fs),modulePath(std::filesystem::canonical(root/"game/mod/bin/server.dll")){
  require(!active,"exclusive real module acquisition fixture");active=this;
  require(modulePath.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private game module input");
  std::ifstream in(oracle,std::ios::binary);require(bool(in),"independent server registration oracle");
  const auto count=word(in);require(count==24,"authenticated registry extent");
  for(unsigned i=0;i<count;++i){Registration row{};row.node=word(in);row.factory=word(in);row.name=word(in);registrations.push_back(row);}
  require(word(in)==6,"exact acquisition query corpus");
  for(unsigned i=0;i<6;++i){const auto n=word(in);require(n&&n<64,"bounded real interface name");Query item;item.name.resize(n);in.read(item.name.data(),n);require(bool(in),"complete interface name");item.object=word(in);item.vtable=word(in);queries.push_back(std::move(item));}
  require(in.peek()==std::char_traits<char>::eof(),"complete immutable oracle input");
  const auto diagnostic=GetProcAddress(tier,"?ConMsg@@YAXPBDZZ");require(diagnostic,"actual optional-interface diagnostic export");diagnosticImport=uintptr_t(diagnostic);
  wr<uint32_t>(image.base,0x31a484,uint32_t(diagnosticImport));
  require(rd<uint32_t>(image.base,0x66ca74)==uintptr_t(&appFactory),"genuine engine Connect published its live app factory");
  auto kernel=GetModuleHandleW(L"kernel32.dll");
  require(rd<uint32_t>(image.base,0x31a228)==uintptr_t(GetProcAddress(kernel,"GetProcAddress"))&&rd<uint32_t>(image.base,0x31a22c)==uintptr_t(GetProcAddress(kernel,"FreeLibrary")),"genuine OS module imports already bound by accepted I/O fixture");
 }
 static void observe(unsigned,CONTEXT& context){auto& self=*active;auto* stack=reinterpret_cast<void*>(context.Esp);
  if(self.unloading){require(context.Eip==0x101cb4a0,"actual normal game unload entry");++self.unloads;}
  else if(context.Eip==0x101caca0){require(std::strcmp(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))),"server.dll")==0,"whole acquisition receives owned filename");++self.calls;}
  else if(context.Eip==methods(self.filesystem)[0x70/4]){require(context.Ecx==uintptr_t(self.filesystem)&&std::strcmp(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8))),"GAMEBIN")==0,"actual filesystem module-load path ID");++self.loads;}
  else if(context.Eip==0x101cacfc){require(!self.moduleBase&&context.Eax,"first actual exported game factory");self.moduleBase=rd<uint32_t>(reinterpret_cast<void*>(context.Ebp-4),0);++self.exports;self.snapshotCode();}
  else {require(context.Eip==0x101cae98&&context.Ecx==self.moduleBase,"actual successful module publication");++self.publications;}
  context.EFlags|=0x10000;
 }
 uint32_t relative(uint32_t pointer)const{return pointer?uint32_t(uintptr_t(pointer)-moduleBase):0;}
 void snapshotCode(){require(moduleBase&&code.empty(),"one live game code snapshot before factory use");auto* bytes=reinterpret_cast<const uint8_t*>(moduleBase);auto* pe=reinterpret_cast<const IMAGE_NT_HEADERS32*>(bytes+reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes)->e_lfanew);for(unsigned i=0;i<pe->FileHeader.NumberOfSections;++i){const auto& section=IMAGE_FIRST_SECTION(pe)[i];if(section.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({bytes+section.VirtualAddress,std::vector<uint8_t>(bytes+section.VirtualAddress,bytes+section.VirtualAddress+section.Misc.VirtualSize)});}require(!code.empty(),"actual executable provider sections");}
 void record(std::ostream& out,uint32_t stage){emit(out,stage);emit(out,uint32_t(rd<uint32_t>(image.base,0x66ca80)!=0));emit(out,relative(rd<uint32_t>(image.base,0x66c738)));emit(out,uint32_t(rd<uint8_t>(image.base,0x66c73c)));emit(out,rd<uint32_t>(image.base,0x66ca90));for(auto at:{0x66ca84,0x66ca88,0x66ca8c,0x66ca94,0x66ca98,0x66ca9c})emit(out,relative(rd<uint32_t>(image.base,size_t(at))));}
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
  for(const auto& section:code)require(std::memcmp(section.first,section.second.data(),section.second.size())==0,"actual server executable sections unchanged before unload");
  unloading=true;{PrivateX86BoundaryObserverFixture observer{{0x101cb4a0,0,0,0},observe};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x101cb4a0)();observer.configure(false);}
  require(unloads==1&&!GetModuleHandleW(modulePath.c_str()),"whole normal unload really retires module");
  for(auto at:{0x66ca78,0x66ca80,0x66ca84,0x66ca88,0x66ca8c})require(!rd<uint32_t>(image.base,size_t(at)),"actual selected aliases cleared on unload");
  record(out,1);out.close();require(bool(out),"complete acquisition wire");guards();
 }
 void predict(std::vector<uint8_t>& expected){
  require(moduleBase&&unloads==1,"completed real module lifetime");
  wr<uint32_t>(expected.data(),0x31a484,uint32_t(diagnosticImport));
  wr<uint32_t>(expected.data(),0x66c738,uint32_t(gameFactory));wr<uint8_t>(expected.data(),0x66c73c,1);wr<uint32_t>(expected.data(),0x66ca90,4);
  for(unsigned i=3;i<queries.size();++i)wr<uint32_t>(expected.data(),0x66ca94+(i-3)*4,queries[i].object?uint32_t(moduleBase+queries[i].object):0);
 }
 ~GameModuleAcquisitionReferenceFixture(){active=nullptr;}
};
