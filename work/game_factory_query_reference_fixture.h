#pragma once
// Original reference ONLY: real compiled engine factory, exact absent-fallback admission.
struct GameFactoryQueryReferenceFixture {
 inline static GameFactoryQueryReferenceFixture* active=nullptr;
 NativePrivateWorldImageFixture& image;unsigned entries=0,optional=0,accessors=0,getters=0;
 std::array<uint8_t,0xc4> manager{};
 explicit GameFactoryQueryReferenceFixture(NativePrivateWorldImageFixture& im):image(im){require(!active,"exclusive factory query fixture");active=this;admit();std::memcpy(manager.data(),image.base+0x40c988,manager.size());}
 void admit(){
  require(rd<uint32_t>(image.base,0x66ca74)==uintptr_t(&appFactory),"genuine Connect app factory still published");
  require(!rd<uint32_t>(image.base,0x66d53c),"matchmaking factory genuinely absent;never manually cleared");
  require(!rd<uint32_t>(image.base,0x4b558c),"optional client factory genuinely absent;module absence insufficient");
  require(rd<uint32_t>(image.base,0x40c988)==0x1036a3f4&&rd<uint32_t>(image.base,0x36a418)==0x102d9cc0&&!rd<uint32_t>(image.base,0x40c9e0),"admitted static manager getter state");
  for(const auto* module:providerList)require(GetModuleHandleA(module->name.c_str())==module->handle,"all real provider modules remain live");
 }
 static void observe(unsigned slot,CONTEXT& c){auto& s=*active;s.admit();
  if(slot==0){require(c.Eip==0x101caa70,"whole compiled engine game-facing factory");++s.entries;}
  else if(slot==1){require(c.Eip==0x10060b10,"real optional-factory getter");++s.optional;}
  else if(slot==2){require(c.Eip==0x101ebd20,"real static manager accessor");++s.accessors;}
  else {require(c.Eip==0x102d9cc0&&c.Ecx==0x1040c988,"real manager getter receiver");++s.getters;}
  c.EFlags|=0x10000; // Observe and resume original code; no substituted return.
 }
 void run(const char* oracle,const char* wire){
  std::ifstream in(oracle,std::ios::binary);require(bool(in),"independent56name query corpus");uint32_t count=0;in.read(reinterpret_cast<char*>(&count),4);require(count==57,"56 actual names plus owned absent sentinel");
  std::ofstream out(wire,std::ios::binary);require(bool(out),"query evidence opens");emit(out,count);
  for(unsigned i=0;i<count;++i){uint32_t n=0;in.read(reinterpret_cast<char*>(&n),4);require(n>0&&n<128,"bounded service query name");std::string name(n,'\0');in.read(name.data(),n);require(bool(in),"complete query name");const auto before=name;
   admit();int baselineStatus=-7;const auto firstLog=factoryQueries.size();auto* baseline=appFactory(name.c_str(),&baselineStatus);require(factoryQueries.size()==firstLog+1,"one genuine baseline app lookup");const auto source=factoryQueries.back().second;
   require(baselineStatus==(baseline?0:1)&&((source>=0)==bool(baseline)),"actual provider status/source identities");
   const auto oldEntries=entries,oldOptional=optional,oldAccessors=accessors,oldGetters=getters;
   int status=-123;auto* factory=reinterpret_cast<AppFactory>(0x101caa70);void* result=nullptr;void* nullStatus=nullptr;
   {PrivateX86BoundaryObserverFixture o{{0x101caa70,0x10060b10,0x101ebd20,0x102d9cc0},observe};o.configure(true);result=factory(name.c_str(),&status);nullStatus=factory(name.c_str(),nullptr);o.configure(false);}
   require(entries-oldEntries==2&&optional-oldOptional==(baseline?0u:2u)&&accessors-oldAccessors==(baseline?0u:2u)&&getters-oldGetters==(baseline?0u:2u),"exact original success versus absent fallback path counts");
   require(result==baseline&&nullStatus==baseline&&status==baselineStatus,"whole engine factory equals genuine provider identity with both status forms");
   require(factoryQueries.size()==firstLog+3&&factoryQueries.back().second==source&&name==before,"actual dispatch source and immutable input bytes");
   if(i==0||i==1)require(result==query("VEngineCvar007"),"required console alias equals admitted real provider");
   if(i==56)require(!result,"owned sentinel is genuinely absent");
   admit();require(std::memcmp(manager.data(),image.base+0x40c988,manager.size())==0,"admitted manager window unchanged by queries");
   text(out,name);emit(out,uint32_t(bool(result)));emit(out,int32_t(source));emit(out,int32_t(status));emit(out,uint32_t(optional-oldOptional));emit(out,uint32_t(accessors-oldAccessors));emit(out,uint32_t(getters-oldGetters));guards();
  }
  require(in.peek()==std::char_traits<char>::eof(),"complete query corpus consumed");emit(out,uint32_t(entries));emit(out,uint32_t(optional));emit(out,uint32_t(accessors));emit(out,uint32_t(getters));out.close();require(bool(out),"query evidence closes");
 }
 ~GameFactoryQueryReferenceFixture(){active=nullptr;}
};
