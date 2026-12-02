#pragma once
// TEST ONLY extension to the frozen real-provider Connect probe. Empty owners
// come from actual constructors/normal DLL initialization,never authored ready
// flags or installed substitute vtables. No native64 cache implementation claim.
struct EngineCacheOwnersReferenceFixture {
 NativePrivateWorldImageFixture& image;
 inline static EngineCacheOwnersReferenceFixture* active=nullptr;
 std::array<uint32_t,2> cleanups{};unsigned registered=0;
 std::array<unsigned,4> hits{};void* materialObject=nullptr;void* shaderObject=nullptr;void* textureObject=nullptr;void* contextObject=nullptr;
 uintptr_t matBase=0,shaderBase=0,cacheBase=0;unsigned cycle=0;bool retired=false;
 std::array<uint8_t,0x80> renderBytes(bool final)const{
  std::array<uint8_t,0x80> b{};wr<uint32_t>(b.data(),0,0x1034086c);wr<uint32_t>(b.data(),4,final?0x1034055c:0x10340860);
  wr<uint32_t>(b.data(),0x18,UINT32_MAX);wr<uint32_t>(b.data(),0x1c,0xffff);wr<uint16_t>(b.data(),0x22,0xffff);wr<uint32_t>(b.data(),0x30,0x1000ce30);
  for(size_t p:{0x40u,0x48u,0x4cu,0x78u})wr<uint32_t>(b.data(),p,UINT32_MAX);wr<uint32_t>(b.data(),0x5c,final?0x10340134:0x103407e8);return b;
 }
 std::array<uint8_t,0x19c> loaderBytes(bool final)const{
  std::array<uint8_t,0x19c> b{};wr<uint32_t>(b.data(),0,0x10342b8c);wr<uint32_t>(b.data(),4,0x10004380);wr<uint32_t>(b.data(),0x14,0xffff);wr<uint32_t>(b.data(),0x18,UINT32_MAX);
  wr<uint32_t>(b.data(),0x20,324);wr<uint32_t>(b.data(),0x24,1024);wr<uint32_t>(b.data(),0x28,1);wr<uint16_t>(b.data(),0x38,1);wr<uint32_t>(b.data(),0x3c,0x10342b68);
  uintptr_t blob=0x105ce640;if(!final){blob=uintptr_t(poolBacking());wr<uint32_t>(b.data(),0x2c,uint32_t(blob+12));wr<uint16_t>(b.data(),0x3a,1);}wr<uint32_t>(b.data(),0x40,uint32_t(blob));wr<uint32_t>(b.data(),0x44,uint32_t(blob));return b;
 }
 void* poolBacking()const{void* result=nullptr;for(const auto& blockValue:blocks)if(blockValue.live&&blockValue.size==324u*1024+15){require(!result,"one actual eager model pool backing");result=blockValue.bytes.get()+32;}require(result,"actual live eager pool allocation");return result;}
 static void capture(unsigned slot,CONTEXT& c){auto& self=*active;require(slot==0&&self.registered<2,"exact two registered owner cleanups");const auto target=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);const uint32_t expected[]={0x103158b0,0x10315db0};require(target==expected[self.registered],"actual ordered render/model cleanup target");self.cleanups[self.registered++]=target;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
 explicit EngineCacheOwnersReferenceFixture(NativePrivateWorldImageFixture& im):image(im){
  require(!active,"exclusive reference cache owner fixture");active=this;
  for(size_t i=0;i<0x80;++i)require(image.base[0x5cb978+i]==0,"actual render owner initially BSS");for(size_t i=0;i<0x19c;++i)require(image.base[0x5ce600+i]==0,"actual loader owner initially BSS");
  {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10308e70)();reinterpret_cast<void(__cdecl*)()>(0x10309b80)();observer.configure(false);}
  require(registered==2,"actual constructors registered both cleanups");check(false);
 }
 void check(bool final)const{
  const auto render=renderBytes(final);const auto loader=loaderBytes(final);require(std::memcmp(reinterpret_cast<void*>(0x105cb978),render.data(),render.size())==0,"entire independently predicted render-owner window");require(std::memcmp(reinterpret_cast<void*>(0x105ce600),loader.data(),loader.size())==0,"entire independently predicted loader-owner window");
  if(!final){auto* raw=poolBacking();require(liveCount()==2,"only genuine CRT and eager pool selected owners");std::vector<uint8_t> expected(324u*1024+15,0xa5);wr<uint32_t>(expected.data(),0,0x105ce640);wr<uint32_t>(expected.data(),4,0x105ce640);wr<uint32_t>(expected.data(),8,324u*1024);for(unsigned i=0;i<1024;++i)wr<uint32_t>(expected.data(),12+i*324,i+1<1024?uint32_t(uintptr_t(raw)+12+(i+1)*324):0);require(std::memcmp(raw,expected.data(),expected.size())==0,"entire eager model slab preserved through cache calls");}else require(liveCount()==1,"registered cleanup leaves selected CRT owner only");guards();image.verify();
 }
 std::array<uint8_t,0xa4> textureBytes()const{
  std::array<uint8_t,0xa4> b{};wr<uint32_t>(b.data(),0,uint32_t(matBase+0x9cc74));for(size_t p:{4u,0x20u,0x3cu}){wr<uint32_t>(b.data(),p,uint32_t(matBase+0x367b0));wr<uint32_t>(b.data(),p+0x10,0xffff);wr<uint32_t>(b.data(),p+0x14,UINT32_MAX);}return b;
 }
 void* tlsContext()const{const auto entry=rd<uint32_t>(reinterpret_cast<void*>(matBase+0x951a4),0);return reinterpret_cast<void*(__thiscall*)(void*)>(entry)(reinterpret_cast<void*>(matBase+0x105f84));}
 static void observeModel(unsigned slot,CONTEXT& c){auto& self=*active;const uint32_t receivers[]={0x105ce600,0x105cb978,0x105cb978,uint32_t(uintptr_t(actualModel))};require(slot<4&&c.Ecx==receivers[slot],"genuine complete model cache dispatch receivers");if(slot==0)require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==1,"whole model invalidation caller boolean");if(slot==3)require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==0x7ffffffb,"whole actual MDLCache flush mask");++self.hits[slot];c.EFlags|=0x10000;}
 static void observeMaterial(unsigned slot,CONTEXT& c){auto& self=*active;require(slot<4&&c.Ecx==uintptr_t(slot==3?self.textureObject:self.materialObject),"genuine material cache/lock/texture receivers");if(slot==2)require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==uintptr_t(self.contextObject),"whole unlock receives genuine saved hardware context");++self.hits[slot];c.EFlags|=0x10000;}
 static void observeDetail(unsigned slot,CONTEXT& c){auto& self=*active;require(slot<4,"cache detail observer index");
  if(slot==0)require(c.Ecx==uintptr_t(self.materialObject),"whole material invalidation entered with real owner");
  else if(slot==1)require(c.Ecx==uintptr_t(self.shaderObject),"actual shader flush receiver");
  else if(slot==2)require(c.Ecx==uintptr_t(self.contextObject)&&rd<uint8_t>(reinterpret_cast<void*>(c.Esp),4)==1,"actual hardware context flush(true)");
  else{require(c.Ecx==uintptr_t(self.shaderObject),"actual shader lock/unlock receiver");const auto caller=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),0);require(caller==self.matBase+0xee6c||caller==self.matBase+0xe5f6,"actual shader lock/unlock caller identities");require(rd<uint32_t>(reinterpret_cast<void*>(self.matBase+0x108a74),0)==1,"genuine material recursive lock depth during shader callbacks");}
  ++self.hits[slot];c.EFlags|=0x10000;
 }
 void run(void* material,HMODULE matModule,HMODULE shaderModule,HMODULE cacheModule,const std::string& wire){
  materialObject=material;matBase=uintptr_t(matModule);shaderBase=uintptr_t(shaderModule);cacheBase=uintptr_t(cacheModule);textureObject=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(matBase+0x101a84),0)));contextObject=static_cast<uint8_t*>(material)+0x2280;
  require(uintptr_t(textureObject)==matBase+0x11b370&&methods(textureObject)==reinterpret_cast<uintptr_t*>(matBase+0x9cc74),"actual normally constructed CTextureManager global");const auto texture=textureBytes();require(std::memcmp(textureObject,texture.data(),texture.size())==0,"whole constructor-predicted empty texture manager window");
  require(methods(contextObject)==reinterpret_cast<uintptr_t*>(matBase+0x9a6ac)&&methods(contextObject)[4]==matBase+0x26130,"actual normally constructed embedded hardware context and Flush");
  int shaderStatus=-1;auto factory=reinterpret_cast<AppFactory>(GetProcAddress(shaderModule,"CreateInterface"));require(factory,"actual ShaderAPI factory");shaderObject=factory("ShaderApi030",&shaderStatus);require(shaderObject&&shaderStatus==0&&rd<uint32_t>(reinterpret_cast<void*>(matBase+0x11b098),0)==uintptr_t(shaderObject)&&methods(shaderObject)==reinterpret_cast<uintptr_t*>(shaderBase+0xfcedc),"material acquired genuine ShaderApi030 owner");
  require(methods(shaderObject)[84]==shaderBase+0x19a10&&methods(shaderObject)[193]==shaderBase+0x63f0&&methods(shaderObject)[194]==shaderBase+0x63f0,"actual shader flush and lock/unlock methods");require(methods(actualModel)[26]==cacheBase+0xc400,"actual MDLCache whole flush virtual identity");
  require(rd<uint32_t>(image.base,0x4b5594)==0&&rd<uint32_t>(image.base,0x66ca84)==0,"genuine unavailable optional client cache receivers,not overwritten");
  require(rd<uint32_t>(material,0x29c4)==0&&rd<uint32_t>(material,0x2ab8)==0,"genuine direct thread mode and no outstanding job");
  std::vector<uint8_t> modelCache(static_cast<uint8_t*>(actualModel),static_cast<uint8_t*>(actualModel)+0xa4);
  std::ofstream out(wire,std::ios::binary);require(bool(out),"cache wire opens");
  for(cycle=0;cycle<4;++cycle){
   check(false);hits.fill(0);
   {PrivateX86BoundaryObserverFixture observer{{0x100e66a0,0x100d6fc0,0x100d8f10,uint32_t(methods(actualModel)[26])},observeModel};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*,bool)>(0x100e66a0)(reinterpret_cast<void*>(0x105ce600),true);observer.configure(false);}
   require(hits==std::array<unsigned,4>{{1,1,1,1}},"complete model invalidation enters all genuine transitive empty-owner calls");const auto modelHits=hits;require(std::memcmp(actualModel,modelCache.data(),modelCache.size())==0,"whole empty MDLCache object preserved");
   const auto previous=tlsContext();require(!previous||previous==contextObject,"admitted genuine current hardware/absent TLS context");require(rd<uint32_t>(reinterpret_cast<void*>(matBase+0x108a70),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(matBase+0x108a74),0)==0,"actual material lock initially free");
   hits.fill(0);
   if(cycle<2){PrivateX86BoundaryObserverFixture observer{{uint32_t(matBase+0xfed0),uint32_t(matBase+0xede0),uint32_t(matBase+0xe5d0),uint32_t(matBase+0x42490)},observeMaterial};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(methods(material)[71])(material);observer.configure(false);require(hits==std::array<unsigned,4>{{1,1,1,1}},"whole material71 invokes genuine lock/unlock/texture retirement");}
   else{PrivateX86BoundaryObserverFixture observer{{uint32_t(matBase+0xfed0),uint32_t(shaderBase+0x19a10),uint32_t(matBase+0x26130),uint32_t(shaderBase+0x63f0)},observeDetail};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(methods(material)[71])(material);observer.configure(false);require(hits==std::array<unsigned,4>{{1,2,1,2}},"whole material71 executes real Flush(true),two shader flushes and shader lock/unlock");}
   require(tlsContext()==contextObject,"genuine saved default context retained in TLS after unlock");require(rd<uint32_t>(reinterpret_cast<void*>(matBase+0x108a70),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(matBase+0x108a74),0)==0,"actual material recursive lock fully released");require(std::memcmp(textureObject,texture.data(),texture.size())==0,"whole empty texture manager preserved");
   require(reinterpret_cast<uint16_t(__thiscall*)(void*)>(methods(material)[78])(material)==0xffff&&reinterpret_cast<uint16_t(__thiscall*)(void*)>(methods(material)[80])(material)==0xffff,"actual public empty material handle enumeration");
   check(false);emit(out,uint32_t(cycle));for(auto value:modelHits)emit(out,uint32_t(value));emit(out,uint32_t(cycle>=2));for(auto value:hits)emit(out,uint32_t(value));emit(out,uint32_t(tlsContext()==contextObject));emit(out,rd<uint32_t>(reinterpret_cast<void*>(matBase+0x108a74),0));emit(out,uint32_t(reinterpret_cast<uint16_t(__thiscall*)(void*)>(methods(material)[78])(material)));
  }
  out.close();require(bool(out),"cache wire closes");
 }
 void stop(){require(!retired&&registered==2,"one genuine owner retirement");reinterpret_cast<void(__cdecl*)()>(cleanups[1])();reinterpret_cast<void(__cdecl*)()>(cleanups[0])();retired=true;check(true);}
 void predictRetired(std::vector<uint8_t>& expected)const{
  require(retired,"cache owners retired before whole-image verification");const auto render=renderBytes(true);const auto loader=loaderBytes(true);std::memcpy(expected.data()+0x5cb978,render.data(),render.size());std::memcpy(expected.data()+0x5ce600,loader.data(),loader.size());for(size_t p:{0x5cbd40u,0x5cbd44u,0x5cbd48u})wr<uint32_t>(expected.data(),p,UINT32_MAX);wr<uint32_t>(expected.data(),0x5cbd4c,1);wr<uint32_t>(expected.data(),0x5cbd50,1);
 }
 ~EngineCacheOwnersReferenceFixture(){active=nullptr;}
};
