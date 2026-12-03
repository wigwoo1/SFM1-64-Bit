#pragma once
// ORIGINAL ONLY named composition. No substituted limits/callback returns.
struct DerivedNormalPlayerLimitReferenceFixture {
 inline static DerivedNormalPlayerLimitReferenceFixture* active=nullptr;
 MapWhitelistCompositionReferenceFixture& map;ConnectModule provider;void* client=nullptr;
 uintptr_t deathCleanup=0;uint32_t deathPayload=0;uintptr_t cleanup=0;unsigned callbacks=0,initializers=0,setters=0;uint32_t payload=0;
 uintptr_t diagnosticEntry=0;std::vector<std::pair<std::string,int32_t>> diagnostics;std::ofstream events;
 explicit DerivedNormalPlayerLimitReferenceFixture(MapWhitelistCompositionReferenceFixture& m,const std::filesystem::path& directory):map(m),provider(directory,"server.dll"){
  require(!active,"exclusive normal limit fixture");active=this;int status=-1;client=provider.factory("ServerGameClients004",&status);
  require(status==0&&uintptr_t(client)==uintptr_t(provider.handle)+0x5b1ca0&&methods(client)[0]==uintptr_t(provider.handle)+0x2f4320,"genuine live game-client provider");
  require(!rd<uint32_t>(map.image.base,0x66ca8c),"fresh borrowed game-client binding boundary");wr<uint32_t>(map.image.base,0x66ca8c,uint32_t(uintptr_t(client)));
  require(methods(serverObject)==reinterpret_cast<uintptr_t*>(0x10348664)&&methods(serverObject)[23]==0x1000bdc0&&methods(serverObject)[38]==0x1011de00,"actual derived mode/client setter dispatch");
  auto diagnostic=GetProcAddress(map.outer.search.tier,"?ConMsg@@YAXPBDZZ");require(diagnostic,"actual diagnostic export");diagnosticEntry=uintptr_t(diagnostic);wr<uint32_t>(map.image.base,0x31a484,uint32_t(diagnosticEntry));
  {PrivateX86BoundaryObserverFixture o{{0x102de494,0,0,0},observe};o.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030e290)();o.configure(false);}
  deathPayload=rd<uint32_t>(reinterpret_cast<void*>(0x10645ab0),36);
  require(deathCleanup==0x103179f0&&live(reinterpret_cast<void*>(uintptr_t(deathPayload)))&&rd<uint32_t>(reinterpret_cast<void*>(0x10645ac8),0)==0x103b6ed8&&rd<uint32_t>(reinterpret_cast<void*>(0x10645acc),0)==0x10645ab0,"actual deathmatch primary/interface alias and owner");
  // Cvar registration stays genuine. Capture ONLY test-child exit registration;
  // callback and initializer observers always resume the actual instructions.
  {PrivateX86BoundaryObserverFixture o{{0x102de494,0x1011df00,0x1011d500,0x1011de00},observe};o.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b7c0)();o.configure(false);}
  require(cleanup==0x10316960,"actual tv_enable cleanup");payload=rd<uint32_t>(reinterpret_cast<void*>(0x10621de8),36);
  require(live(reinterpret_cast<void*>(uintptr_t(payload)))&&rd<uint32_t>(reinterpret_cast<void*>(0x10621de8),28)==0x10621de8&&rd<int32_t>(reinterpret_cast<void*>(0x10621de8),48)==0,"real SourceTV owner/parent/default");
 }
 static void observe(unsigned,CONTEXT& c){auto& f=*active;auto* sp=reinterpret_cast<void*>(c.Esp);
  if(c.Eip==0x102de494){auto cb=rd<uint32_t>(sp,4);if(cb==0x103179f0){require(!f.deathCleanup,"sole deathmatch cleanup");f.deathCleanup=cb;}else{require(!f.cleanup&&cb==0x10316960,"sole tv exit registration");f.cleanup=cb;}PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
  if(c.Eip==0x1011df00){require(rd<uint32_t>(sp,4)==0x10621e00,"actual tv IConVar callback identity");++f.callbacks;}
  else if(c.Eip==0x1011d500){require(c.Ecx==uintptr_t(serverObject),"actual normal initializer receiver");++f.initializers;}
  else if(c.Eip==f.diagnosticEntry){auto* format=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(sp,4)));require(rd<uint32_t>(sp,4)==0x10347e18||rd<uint32_t>(sp,4)==0x10347e54,"real derived diagnostic format");f.diagnostics.push_back({format,rd<int32_t>(sp,8)});}
  else {require(c.Eip==0x1011de00&&c.Ecx==uintptr_t(serverObject),"actual normal setter receiver");++f.setters;}
  c.EFlags|=0x10000;
 }
 void run(const char* wire){std::ofstream out(wire,std::ios::binary);events.open(std::string(wire)+".events",std::ios::binary);require(out&&events,"normal output streams");
  const std::array<int32_t,8> arguments{{-1,0,1,2,24,32,64,INT32_MAX}};emit(out,uint32_t(17));emit(events,uint32_t(17));
  auto* command=reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(map.outer.search.tier,"CommandLine"))();unsigned step=0;
  auto one=[&](int tv,int32_t argument){std::string token=std::to_string(argument);std::vector<const char*> argv{"normal-limit-reference","-NoVConfig","-nobreakpad","-game","mod"};if(argument!=-1){argv.push_back("-maxplayers");argv.push_back(token.c_str());}
   reinterpret_cast<void(__thiscall*)(void*,int,const char*const*)>(methods(command)[0])(command,int(argv.size()),argv.data());
   require(reinterpret_cast<int32_t(__thiscall*)(void*,const char*,int32_t)>(methods(command)[7])(command,"-maxplayers",-1)==argument,"genuine command integer matches admitted input");
   auto before=std::vector<uint8_t>(static_cast<uint8_t*>(serverObject),static_cast<uint8_t*>(serverObject)+serverWindowBytes);
   callbacks=initializers=setters=0;diagnostics.clear();
   {PrivateX86BoundaryObserverFixture o{{0x1011df00,0x1011d500,0x1011de00,uint32_t(diagnosticEntry)},observe};o.configure(true);
    auto* value=reinterpret_cast<void*>(0x10621de8);reinterpret_cast<void(__thiscall*)(void*,const char*)>(methods(value)[12])(value,tv?"1":"0");
    reinterpret_cast<void(__thiscall*)(void*)>(0x1011d500)(serverObject);o.configure(false);}
   require(initializers==setters&&initializers>=1&&initializers<=2,"whole actual callback/direct initializer setter counts");
   const auto lo=rd<int32_t>(serverObject,0x224),hi=rd<int32_t>(serverObject,0x228),chosen=rd<int32_t>(serverObject,0x104);
   wr<int32_t>(before.data(),0x224,lo);wr<int32_t>(before.data(),0x228,hi);wr<int32_t>(before.data(),0x104,chosen);
   require(std::memcmp(before.data(),serverObject,before.size())==0,"entire server changes only normal-limit fields");
   require(rd<int32_t>(reinterpret_cast<void*>(0x10621de8),48)==tv&&rd<uint32_t>(reinterpret_cast<void*>(0x10621de8),40)==2,"tv value and fixed ordinary payload capacity");
   require(rd<int32_t>(reinterpret_cast<void*>(0x10645ab0),48)==int(chosen>1),"real derived deathmatch effect");emit(out,uint32_t(0));emit(out,lo);emit(out,hi);emit(out,chosen);emit(events,step++);emit(events,callbacks);emit(events,initializers);emit(events,setters);emit(events,uint32_t(diagnostics.size()));for(const auto& message:diagnostics){text(events,message.first);emit(events,message.second);}guards();
  };
  for(int tv:{0,1})for(auto argument:arguments)one(tv,argument);one(0,32);
  require(step==17&&rd<int32_t>(serverObject,0x104)==32&&rd<int32_t>(serverObject,0x224)==2&&rd<int32_t>(serverObject,0x228)==32,"declared final normal-limit state");out.close();events.close();require(out&&events,"normal streams close");
 }
 void close(){reinterpret_cast<void(__cdecl*)()>(cleanup)();require(!live(reinterpret_cast<void*>(uintptr_t(payload))),"real tv payload retired");reinterpret_cast<void(__cdecl*)()>(deathCleanup)();require(!live(reinterpret_cast<void*>(uintptr_t(deathPayload))),"actual deathmatch payload retired");wr<uint32_t>(map.image.base,0x66ca8c,0);provider.verify();}
 void predict(std::vector<uint8_t>& expected){
  auto server=map.retiredServer;wr<uint32_t>(server.data(),0,0x103234b0);for(auto p:{0x12c,0x130,0x13c,0x1427c})wr<uint32_t>(server.data(),p,0);wr<int32_t>(server.data(),0x104,32);wr<int32_t>(server.data(),0x224,2);wr<int32_t>(server.data(),0x228,32);
  require(std::memcmp(serverObject,server.data(),server.size())==0,"complete independently declared retired server");std::memcpy(expected.data()+0x60d4e8,server.data(),server.size());
  std::array<uint8_t,36> pure{};for(auto v:std::array<std::pair<size_t,uint32_t>,5>{{{0,0x103b6cac},{12,0x10348b80},{16,0x10348b88},{24,0x1011cda0},{28,0x101c4bb0}}})wr<uint32_t>(pure.data(),v.first,v.second);pure[32]=2;std::memcpy(expected.data()+0x621770,pure.data(),pure.size());
  auto variable=[&](size_t offset,uint32_t name,uint32_t help,uint32_t flags,uint32_t callback){std::array<uint8_t,88> a{};for(auto v:std::array<std::pair<size_t,uint32_t>,9>{{{0,0x103b6cac},{12,name},{16,help},{20,flags},{24,0x103b6ed8},{28,uint32_t(0x10000000+offset)},{32,0x1031ebfc},{40,2},{84,callback}}})wr<uint32_t>(a.data(),v.first,v.second);std::memcpy(expected.data()+offset,a.data(),a.size());};
  variable(0x621810,0x10348c24,0x10348c38,0x80000,0);variable(0x621de8,0x10349344,0x10349350,0x100,0);variable(0x645ab0,0x10358bd4,0x10358be0,0x100,0);wr<float>(expected.data(),0x645ab0+44,1.0f);wr<int32_t>(expected.data(),0x645ab0+48,1);
  auto diagnostic=GetProcAddress(map.outer.search.tier,"?ConMsg@@YAXPBDZZ");wr<uint32_t>(expected.data(),0x31a484,uint32_t(uintptr_t(diagnostic)));wr<uint32_t>(expected.data(),0x31a530,uint32_t(map.timer));std::memcpy(expected.data()+0x6390b8,"mod",4);wr<uint32_t>(expected.data(),0x6a7630,0x10621de8);wr<uint32_t>(expected.data(),0x6a7634,0x10412450);
 }
 ~DerivedNormalPlayerLimitReferenceFixture(){active=nullptr;}
};
