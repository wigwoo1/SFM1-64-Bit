#pragma once
// Real provider lifecycle and registered debug inspection. Requires shared
// genuine KeyValues/CRT/debug fixtures. No original code bytes or mock registry.
#ifndef _WIN64
struct EngineConsoleRegistrationReferenceFixture {
 NativePrivateWorldImageFixture& image;Providers& providers;void* object=nullptr;
 uintptr_t* methods=nullptr;uintptr_t base=0,findCommand=0;std::array<uint8_t,36> borrowedFind{};
 using Factory=void*(__cdecl*)(const char*,int*);Factory factory=nullptr;unsigned state=0;
 unsigned handles=0,initializers=0,accesses=0,registrations=0,splitRemovals=0,bulkRemovals=0;
 inline static EngineConsoleRegistrationReferenceFixture* current=nullptr;
 explicit EngineConsoleRegistrationReferenceFixture(NativePrivateWorldImageFixture& im,Providers& p):image(im),providers(p){
  require(!current,"exclusive console fixture");current=this;factory=reinterpret_cast<Factory>(GetProcAddress(providers.standard,"CreateInterface"));require(factory!=nullptr,"real provider interface factory");int status=-1;object=factory("VEngineCvar007",&status);require(object&&status==0,"real VEngineCvar007");methods=*reinterpret_cast<uintptr_t**>(object);base=uintptr_t(providers.standard);
  for(const auto& pair:std::vector<std::pair<unsigned,uint32_t>>{{0,0x1bf0},{1,0x1c30},{8,0x1cc0},{9,0x63f0},{11,0x6e80},{13,0x3590},{15,0x1cd0},{31,0x71b0},{32,0x74e0},{40,0x6d10}})require(methods[pair.first]==base+pair.second,"actual provider vtable identity");
  require(rd<uint32_t>(object,0x2c)==0&&rd<uint32_t>(object,0x30)==0,"genuine provider constructor state");require(reinterpret_cast<bool(__thiscall*)(void*,Factory)>(methods[0])(object,factory),"real provider Connect");require(rd<uint32_t>(object,0x2c)==1&&rd<uint32_t>(object,0xa4)==1&&rd<uint32_t>(object,0xd0)==0,"real provider own module/no split controls/no queued setters");
  findCommand=lookup("find",false);require(findCommand&&lookup("find",true)==0&&rd<uint32_t>(object,0x30)==findCommand&&rd<uint32_t>(reinterpret_cast<void*>(findCommand),4)==0,"real pre-existing find command only");std::memcpy(borrowedFind.data(),reinterpret_cast<void*>(findCommand),borrowedFind.size());wr<uint32_t>(image.base,0x69414c,uint32_t(uintptr_t(object)));
 }
 ~EngineConsoleRegistrationReferenceFixture(){current=nullptr;}
 uintptr_t lookup(const char* name,bool variable){using F=void*(__thiscall*)(void*,const char*);return uintptr_t(reinterpret_cast<F>(methods[variable?15:13])(object,name));}
 uint32_t id(uintptr_t p)const{if(!p)return 0;if(p==0x106444f0)return 1;if(p==0x10644370)return 2;require(p==findCommand,"known console node identity");return 3;}
 void unchangedBorrowed()const{require(std::memcmp(reinterpret_cast<void*>(findCommand),borrowedFind.data(),borrowedFind.size())==0,"borrowed provider command36byte prefix unchanged");}
 static void observeRegister(unsigned slot,CONTEXT& c){auto& f=*current;auto* stack=reinterpret_cast<void*>(c.Esp);
  if(slot==0){require(c.Eax==1&&rd<uint8_t>(f.image.base,0x6a763c)==1&&rd<uint32_t>(f.image.base,0x6a7634)==0,"real module ID returned after registered flag before access selection");++f.handles;}
  else if(slot==1){require(f.id(c.Ecx)==1||f.id(c.Ecx)==2,"actual pending node initializer");++f.initializers;}
  else if(slot==2){require(c.Ecx==0x10412450&&(f.id(rd<uint32_t>(stack,4))==1||f.id(rd<uint32_t>(stack,4))==2),"real fallback access receiver/borrowed node");++f.accesses;}
  else{require(c.Ecx==uintptr_t(f.object)&&(f.id(rd<uint32_t>(stack,4))==1||f.id(rd<uint32_t>(stack,4))==2),"real provider registration receiver/borrowed node");++f.registrations;}c.EFlags|=0x10000;
 }
 static void observeShutdown(unsigned slot,CONTEXT& c){auto& f=*current;if(slot<2){require(c.Ecx==uintptr_t(f.object)&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==1,"actual module retirement receiver/ID");if(slot==0){require(rd<uint32_t>(f.object,0xa4)==1,"actual split retirement trivial domain");++f.splitRemovals;}else ++f.bulkRemovals;}else throw std::runtime_error("unexpected shutdown observation");c.EFlags|=0x10000;}
 void start(){PrivateX86BoundaryObserverFixture observer{{0x1024e4a4,0x1024e980,0x1024f340,uint32_t(base+0x63f0)},observeRegister};observer.configure(true);require(reinterpret_cast<int(__cdecl*)()>(0x101ce440)()==1,"actual engine app-system Init wrapper");observer.configure(false);state=1;require(handles==1&&initializers==2&&accesses==2&&registrations==2,"all genuine registration layers executed");}
 void stop(){PrivateX86BoundaryObserverFixture observer{{uint32_t(base+0x74e0),uint32_t(base+0x6e80),0,0},observeShutdown};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x101ce460)();observer.configure(false);state=2;require(splitRemovals==1&&bulkRemovals==1,"real complete module unregistration");}
 std::array<uint8_t,88> debugExpected(const EngineEventDebugReferenceFixture& debug,unsigned i)const{auto a=debug.expected(i);if(debug.phase[i]&&state){wr<uint32_t>(a.data(),4,state==1?(i?uint32_t(findCommand):0x10644370):0);a[8]=uint8_t(state==1);}return a;}
 void checkDebug(const EngineEventDebugReferenceFixture& debug,unsigned i)const{auto a=debugExpected(debug,i);require(std::memcmp(reinterpret_cast<void*>(debug.address[i]),a.data(),a.size())==0,"all registered/unregistered88byte debug object fields");if(debug.phase[i]==1){auto* p=reinterpret_cast<void*>(debug.payload[i]);require(live(p)&&block(p).size==2&&rd<uint16_t>(p,0)==0x30,"owned debug string survives public registration");}else if(debug.phase[i]==2)require(!live(reinterpret_cast<void*>(debug.payload[i])),"retired registered debug string");}
 std::array<uint8_t,88> normalizedDebug(const EngineEventDebugReferenceFixture& debug,unsigned i)const{checkDebug(debug,i);auto a=debugExpected(debug,i);if(debug.phase[i]){wr<uint32_t>(a.data(),0,debug.phase[i]);wr<uint32_t>(a.data(),4,id(rd<uint32_t>(a.data(),4)));wr<uint32_t>(a.data(),12,0xe101+i);wr<uint32_t>(a.data(),16,0xe201+i);wr<uint32_t>(a.data(),24,0xe301);wr<uint32_t>(a.data(),28,i+1);wr<uint32_t>(a.data(),32,0xe401);wr<uint32_t>(a.data(),36,debug.phase[i]==1?0xe501+i:0);}return a;}
 void retireDebug(EngineEventDebugReferenceFixture& debug,unsigned i){require(state==2&&debug.phase[i]==1,"unregister before registered debug destruction");reinterpret_cast<void(__cdecl*)()>(debug.cleanup[i])();debug.phase[i]=2;checkDebug(debug,i);}
 void disconnect(){unchangedBorrowed();require(state==2&&rd<uint32_t>(object,0x30)==findCommand,"only original provider command survives engine retirement");reinterpret_cast<void(__thiscall*)(void*)>(methods[4])(object);reinterpret_cast<void(__thiscall*)(void*)>(methods[1])(object);require(rd<uint32_t>(reinterpret_cast<void*>(base),0x32d30)==0&&rd<uint32_t>(object,0x30)==0,"actual provider Disconnect unregisters own module");}
};
#endif
