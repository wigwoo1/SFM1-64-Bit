#pragma once
#ifdef _WIN64
#include "source_map_whitelist_candidate.h"
#endif
#include <cmath>
#include <tuple>
struct MapWhitelistRequestLog {
 std::vector<std::pair<std::string,uint32_t>> calls;std::vector<std::string> candidates;uint32_t hashes=0;
 static std::string normalize(std::string s){for(char& c:s){if(c=='/')c='\\';else if(c>='A'&&c<='Z')c=char(c+32);}return s;}
 void requested(const std::string& s,uint32_t mode){calls.push_back({normalize(s),mode});}
 void considered(const std::string& s){candidates.push_back(normalize(s));}
 void hashed(const std::string&){++hashes;}
 void write(std::ostream& out){emit(out,uint32_t(calls.size()));for(const auto& v:calls){text(out,v.first);emit(out,v.second);}std::sort(candidates.begin(),candidates.end());emit(out,uint32_t(candidates.size()));for(const auto& s:candidates)text(out,s);emit(out,hashes);}
};
struct MapWhitelistStep {int32_t clients,mode,trace;uint32_t flags;const char* map;};
inline const std::array<MapWhitelistStep,10> mapWhitelistSteps{{
 {0,0,0,0,"bench"},{2,1,0,0,"bench"},{2,1,1,0,"second"},{2,2,-1,7,"bench"},
 {1,1,1,7,"bench"},{2,0,0,0,"bench"},{2,1,2,0x80000000u,"missing"},
 {2,1,0,0,"bench.bsp"},{2,1,-1,7,"bench"},{1,0,0,0,"bench"}}};
inline const std::array<const char*,9> mapWhitelistQueries{{"materials/keep.txt","materials/skip.txt","materials/deep/hidden.txt","exact.dat","sub/one.dat","sub/deep/two.dat","maponly.txt","other.dat","missing.dat"}};

#ifndef _WIN64
#include "game_server_storage_reference_fixture.h"
#include "pure_whitelist_files_test_fixture.h"
// Named composition of existing test services. The server allocation callback
// remains restricted to the actual constructor phase; retirement dispatches by
// its exact owner identity, never by an allocation's byte count.
struct FpsMapCompositionReferenceFixture {
 inline static FpsMapCompositionReferenceFixture* active=nullptr;
 WholeOuterStartupReferenceFixture& outer;NativePrivateWorldImageFixture& image;void* fs;uintptr_t fsBase,msg,timer;
 uintptr_t priorRelease=0,pureExit=0,traceExit=0,fpsExit=0;uint32_t fpsPayload=0;unsigned captures=0,releases=0,timers=0,cacheCalls=0,flagAtCache=0;
 uint32_t loadReturn=0,inputFilename=0,lastFilename=0;void* inputRoot=nullptr;bool loading=false;std::string loadName,loadId;
 std::vector<std::tuple<std::string,std::string,uint32_t>> loads;
 std::vector<std::pair<uint32_t,int32_t>> events;MapWhitelistRequestLog requests;
 double begin=0,end=0;std::array<uint8_t,10> end80{};std::vector<uint8_t> retiredServer;
 size_t backgroundCount=0;std::vector<void*> backgroundOwners;std::vector<const void*> parsedOwners;
 explicit FpsMapCompositionReferenceFixture(WholeOuterStartupReferenceFixture& o):outer(o),image(o.search.image),fs(o.search.addon.fs),fsBase(o.search.addon.fsBase){
  require(!active,"exclusive map composition fixture");active=this;
  for(const auto& b:blocks)if(b.live)backgroundOwners.push_back(b.bytes.get()+32);
  auto tier=o.search.tier;msg=uintptr_t(GetProcAddress(tier,"Msg"));timer=uintptr_t(GetProcAddress(tier,"Plat_FloatTime"));require(msg&&timer,"real clock/logging exports");
  wr<uint32_t>(image.base,0x31a4d8,uint32_t(msg));wr<uint32_t>(image.base,0x31a530,uint32_t(timer));
  priorRelease=table[5];table[1]=uintptr_t(&serverAllocate);table[5]=uintptr_t(&freeOwner);
  {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030b400)();table[1]=uintptr_t(&allocateBoundary);reinterpret_cast<void(__cdecl*)()>(0x1030b420)();reinterpret_cast<void(__cdecl*)()>(0x1030b480)();reinterpret_cast<void(__cdecl*)()>(0x10310ae0)();observer.configure(false);fpsPayload=rd<uint32_t>(reinterpret_cast<void*>(0x1066d678),36);require(live(reinterpret_cast<void*>(uintptr_t(fpsPayload)))&&rd<uint32_t>(image.base,0x6a7630)==0x1066d678,"fps owns payload and is real pending head before registration");}
  require(captures==4&&serverAllocations==1&&live(serverBuffer),"actual server/pure/trace construction");
  require(reinterpret_cast<int(__cdecl*)()>(0x101ce440)()==1,"real public combined console registration");
  require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(methods(query("VEngineCvar007"))[13])(query("VEngineCvar007"),"sv_pure")==reinterpret_cast<void*>(0x10621770),"real registered pure command");
  retiredServer.assign(static_cast<uint8_t*>(serverObject),static_cast<uint8_t*>(serverObject)+serverWindowBytes);
  backgroundCount=liveCount();require(backgroundCount==backgroundOwners.size()+3,"only real server buffer and trace string added to accepted outer owner domains");
 }
 static void __fastcall freeOwner(void* self,void* unused,void* p){auto& f=*active;if(p&&p==serverBuffer)serverRelease(self,unused,p);else reinterpret_cast<void(__fastcall*)(void*,void*,void*)>(f.priorRelease)(self,unused,p);}
 static void capture(unsigned slot,CONTEXT& c){auto& f=*active;require(slot==0,"cleanup registration observation");const auto p=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);if(p==0x10316a00)captureServerExit(slot,c);else{if(p==0x10318a30)f.fpsExit=p;else if(p==0x10316830)f.pureExit=p;else{require(p==0x10316850,"actual trace cleanup");f.traceExit=p;}PrivateX86BoundaryObserverFixture::returnCdecl(c);}++f.captures;}
 void controls(const MapWhitelistStep& s,unsigned i){
  if(i)reinterpret_cast<void(__thiscall*)(void*,int)>(0x1012da80)(serverObject,s.clients);
  auto line=std::string("sv_pure ")+std::to_string(s.mode);std::array<uint8_t,0x508> args{};reinterpret_cast<void*(__thiscall*)(void*)>(0x1024f390)(args.data());require(reinterpret_cast<bool(__thiscall*)(void*,const char*,void*)>(0x1024f6f0)(args.data(),line.c_str(),nullptr),"real pure setter arguments");auto before=args;reinterpret_cast<void(__thiscall*)(void*,const void*)>(methods(reinterpret_cast<void*>(0x10621770))[14])(reinterpret_cast<void*>(0x10621770),args.data());require(args==before,"pure setter immutable arguments");
  auto value=std::to_string(s.trace);reinterpret_cast<void(__thiscall*)(void*,const char*)>(methods(reinterpret_cast<void*>(0x10621810))[12])(reinterpret_cast<void*>(0x10621810),value.c_str());
  reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(methods(fs)[101])(fs,s.flags);
  require(rd<int32_t>(serverObject,0x104)==s.clients&&rd<int32_t>(image.base,0x60d21c)==s.mode&&rd<int32_t>(reinterpret_cast<void*>(0x10621810),48)==s.trace,"actual controls before whole map call");
 }
 static void points(CONTEXT& c,std::array<uint32_t,4> v){WholeAddonAdjustmentReferenceFixture::points(c,v);}
 void checkBackground(const MapWhitelistStep& s){for(auto* p:backgroundOwners)require(live(p),"accepted outer owner remains live");require(live(serverBuffer),"server backing remains live");auto* payload=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(0x10621810),36)));require(live(payload)&&payload!=serverBuffer&&std::find(backgroundOwners.begin(),backgroundOwners.end(),payload)==backgroundOwners.end(),"separate live trace payload identity");for(size_t i=0;i<serverBufferBytes;++i)require(static_cast<uint8_t*>(serverBuffer)[i]==0xa5,"every server backing byte retained");auto expected=retiredServer;wr<int32_t>(expected.data(),0x104,s.clients);wr<uint32_t>(expected.data(),0x1427c,rd<uint32_t>(serverObject,0x1427c));require(std::memcmp(serverObject,expected.data(),expected.size())==0,"entire active server unchanged except actual limit and whitelist owner");}
 static double clockReturn(CONTEXT& c,std::array<uint8_t,10>& raw){require((c.ContextFlags&CONTEXT_EXTENDED_REGISTERS)==CONTEXT_EXTENDED_REGISTERS,"actual floating return context");std::memcpy(raw.data(),c.ExtendedRegisters+32,10);const auto mantissa=rd<uint64_t>(raw.data(),0);const auto exponent=rd<uint16_t>(raw.data(),8);require(!(exponent&0x8000)&&(exponent&0x7fff)>0&&(exponent&0x7fff)<0x7fff,"finite positive real clock return");return std::ldexp(double(mantissa),int(exponent&0x7fff)-16383-63);}
 static void observe(unsigned,CONTEXT& c){auto& f=*active;auto* sp=reinterpret_cast<void*>(c.Esp);const auto ip=c.Eip;
  std::cerr<<"MAP_BOUNDARY "<<std::hex<<ip<<std::dec<<'\n';
  if(ip==0x101b35c0){auto* old=reinterpret_cast<void*>(c.Ecx);require(old==originalOwner&&live(old)&&rd<uint32_t>(old,4)==1,"whole map releases exact prior owner");++f.releases;}
  else if(ip==0x10255320){require(!f.loading&&rd<uint32_t>(sp,4)==uintptr_t(static_cast<uint8_t*>(f.fs)+4)&&!rd<uint32_t>(sp,16),"real complete file loader ABI");f.inputFilename=rd<uint32_t>(sp,8);f.loadName=reinterpret_cast<const char*>(uintptr_t(f.inputFilename));auto id=rd<uint32_t>(sp,12);f.loadId=id?reinterpret_cast<const char*>(uintptr_t(id)):"";require((f.loads.empty()&&f.loadName=="pure_server_whitelist.txt"&&f.loadId=="game")||(!f.loads.empty()&&f.loadName.rfind("maps\\",0)==0&&f.loadId.empty()),"whole map filename/pathID ordering");f.inputRoot=reinterpret_cast<void*>(c.Ecx);f.loadReturn=rd<uint32_t>(sp,0);f.loading=true;auto next=PrivateX86BoundaryObserverFixture::active->entries;next[1]=f.loadReturn;points(c,next);}
  else if(f.loading&&ip==f.loadReturn){const auto success=uint32_t((c.Eax&255)!=0);f.loads.push_back({f.loadName,f.loadId,success});if(success){require(rd<uint32_t>(f.image.base,0x4124e8)==f.inputFilename,"whole loader publishes its actual borrowed filename argument at10255361");f.lastFilename=f.inputFilename;}std::vector<const void*> owners;auto tree=extract(f.inputRoot,owners);f.parsedOwners.insert(f.parsedOwners.end(),owners.begin(),owners.end());require(tree.kind==0,"actual file root is a block");f.loading=false;auto next=PrivateX86BoundaryObserverFixture::active->entries;next[1]=0x10255320;points(c,next);}
  else if(ip==f.msg){const auto format=rd<uint32_t>(sp,4);if(format==0x103478b4)f.events.push_back({0,0});else if(format==0x1034782c)f.events.push_back({1,0});else if(format==0x103477f0)f.events.push_back({2,rd<int32_t>(sp,8)});}
  else if(ip==f.timer){++f.timers;const auto ret=rd<uint32_t>(sp,0);require(ret==(f.timers==1?0x1011d11bu:0x1011d183u),"two genuine timer calls at whole-map boundaries");if(f.timers==1)points(c,{{0,0x101b3360,uint32_t(f.msg),0x1011d11b}});else points(c,{{0,0,uint32_t(f.msg),0x1011d183}});}
  else if(ip==0x1011d11b){std::array<uint8_t,10> raw{};f.begin=clockReturn(c,raw);points(c,{{0,0x101b3360,uint32_t(f.msg),0x1011d121}});}
  else if(ip==0x1011d121){require(rd<float>(reinterpret_cast<void*>(c.Ebp-268),0)==float(f.begin),"genuine float32 first sample store");points(c,{{0,0x101b3360,uint32_t(f.msg),uint32_t(f.timer)}});}
  else if(ip==0x101b3360){require(c.Ecx==rd<uint32_t>(serverObject,0x1427c),"actual cache driver receives server-owned whitelist");f.flagAtCache=reinterpret_cast<uint32_t(__thiscall*)(void*)>(methods(f.fs)[100])(f.fs);++f.cacheCalls;points(c,{{0x101b310a,0x101b3540,uint32_t(f.fsBase+0x183e0),uint32_t(f.timer)}});}
  else if(ip==0x101b310a){auto* owner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(serverObject,0x1427c)));require(c.Ecx==uintptr_t(f.fs)&&rd<uint32_t>(sp,8)==uintptr_t(owner)+128,"genuine borrowed CRC callback");f.requests.requested(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(sp,0))),rd<uint32_t>(sp,4));}
  else if(ip==0x101b3540)f.requests.considered(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(sp,4))));
  else if(ip==f.fsBase+0x183e0)++f.requests.hashes;
  else if(ip==0x1011d183){f.end=clockReturn(c,f.end80);points(c,{{0,0,uint32_t(f.msg),0}});}
  else throw std::runtime_error("unexpected whole-map observation boundary");c.EFlags|=0x10000;
 }
 void freshExpectation(){originalFresh.fill(0xa5);wr<uint16_t>(originalFresh.data(),0,0);wr<uint32_t>(originalFresh.data(),4,1);for(size_t base:{8u,44u,80u}){for(size_t j=0;j<36;j+=4)wr<uint32_t>(originalFresh.data(),base+j,0);wr<uint32_t>(originalFresh.data(),base,0x1000ce30);for(size_t j:{16u,24u,28u})wr<uint32_t>(originalFresh.data(),base+j,UINT32_MAX);}wr<uint32_t>(originalFresh.data(),116,uint32_t(uintptr_t(fs)));for(auto p:std::array<std::pair<size_t,uint32_t>,4>{{{120,0x1035e698},{124,uint32_t(uintptr_t(originalOwner))},{128,0x1035e6a4},{132,uint32_t(uintptr_t(originalOwner))}}})wr<uint32_t>(originalFresh.data(),p.first,p.second);originalFresh[136]=0;}
 void run(const char* wire){std::ofstream out(wire,std::ios::binary);require(bool(out),"map wire opens");emit(out,uint32_t(mapWhitelistSteps.size()));
  for(unsigned i=0;i<mapWhitelistSteps.size();++i){std::cerr<<"MAP_STEP "<<i<<" controls\n";const auto& s=mapWhitelistSteps[i];controls(s,i);if(originalOwner){auto rows=fileOriginalRows(backgroundCount-1);(void)rows;}else require(liveCount()==backgroundCount,"all selected non-rule owners accounted before map call");
   releases=timers=cacheCalls=0;requests={};loads.clear();events.clear();parsedOwners.clear();begin=end=0;end80.fill(0);auto* previous=originalOwner;
   std::cerr<<"MAP_STEP "<<i<<" complete call\n";{PrivateX86BoundaryObserverFixture observer{{0x101b35c0,0x10255320,uint32_t(msg),uint32_t(timer)},observe};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*,const char*)>(0x1011cf50)(serverObject,s.map);observer.configure(false);}std::cerr<<"MAP_STEP "<<i<<" returned\n";
   require(releases==unsigned(previous!=nullptr)&&(!previous||!live(previous)),"whole previous owner retirement before new policy");
   for(auto* p:parsedOwners)require(!live(p),"whole helper retired all parsed input storage");originalOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(serverObject,0x1427c)));const bool enabled=s.clients>1&&s.mode!=0;require(bool(originalOwner)==enabled&&timers==unsigned(enabled)*2&&cacheCalls==unsigned(enabled),"complete map guards and actual timed cache path");
   checkBackground(s);auto finalFlags=reinterpret_cast<uint32_t(__thiscall*)(void*)>(methods(fs)[100])(fs);require(finalFlags==s.flags,"whole helper restores original flags");if(enabled)require(flagAtCache==(s.flags|(s.trace>0?1u:0u)),"signed trace control changes flags only inside cache");
   emit(out,i);emit(out,uint32_t(enabled));emit(out,releases);emit(out,finalFlags);emit(out,enabled?flagAtCache:0u);emit(out,uint32_t(loads.size()));for(const auto& v:loads){text(out,std::get<0>(v));text(out,std::get<1>(v));emit(out,std::get<2>(v));}
   std::vector<Row> rows;if(enabled){freshExpectation();rows=fileOriginalRows(backgroundCount-1);}else require(liveCount()==backgroundCount,"skipped map leaves only declared background owners");
   emit(out,enabled?uint32_t(rd<uint16_t>(originalOwner,0)):0u);emit(out,enabled?uint32_t(rd<uint8_t>(originalOwner,136)):0u);emit(out,uint32_t(rows.size()));for(const auto& row:rows){emit(out,row.category);text(out,row.key);emit(out,row.sequence);emit(out,row.disk);emit(out,row.crc);}
   for(const auto* q:mapWhitelistQueries){std::cerr<<"MAP_QUERY "<<i<<" "<<q<<'\n';uint32_t crc=0x9e3779b9;auto found=reinterpret_cast<bool(__thiscall*)(void*,const char*,const char*,uint32_t*)>(methods(fs)[98])(fs,"GAME",q,&crc);emit(out,uint32_t(found));emit(out,crc);}
   requests.write(out);emit(out,uint32_t(events.size()));for(auto e:events){emit(out,e.first);emit(out,e.second);}emit(out,begin);emit(out,end);out.write(reinterpret_cast<const char*>(end80.data()),10);guards();
  }out.close();require(bool(out),"complete map wire closes");
 }
 void fpsRun(const char* path){
  auto* primary=reinterpret_cast<void*>(0x1066d678);auto* iface=reinterpret_cast<void*>(0x1066d690);auto* console=query("VEngineCvar007");
  require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(methods(console)[13])(console,"fps_max")==primary,"real registered fps lookup");
  require(rd<uint32_t>(primary,28)==uintptr_t(primary)&&rd<uint32_t>(iface,0)==0x103b6ed8&&rd<uint32_t>(image.base,0x6a7630)==0,"sole parent/interface alias and drained pending head");
  std::ofstream out(path,std::ios::binary);require(bool(out),"fps output opens");emit(out,uint32_t(5));
  auto record=[&](unsigned step,int expected,const char* textValue){require(rd<int32_t>(primary,48)==expected&&rd<float>(primary,44)==float(expected),"fps actual integer/number");require(rd<uint32_t>(primary,36)==fpsPayload&&rd<uint32_t>(primary,40)==4&&std::strcmp(reinterpret_cast<char*>(uintptr_t(fpsPayload)),textValue)==0,"fps original payload and exact value");emit(out,step);emit(out,rd<int32_t>(primary,48));emit(out,rd<float>(primary,44));text(out,reinterpret_cast<char*>(uintptr_t(fpsPayload)));guards();};
  record(0,300,"300");reinterpret_cast<void(__thiscall*)(void*,int)>(0x10198a80)(iface,30);record(1,30,"30");reinterpret_cast<void(__thiscall*)(void*,int)>(0x10198a80)(iface,30);record(2,30,"30");reinterpret_cast<void(__thiscall*)(void*)>(0x1024ee80)(primary);record(3,300,"300");reinterpret_cast<void(__thiscall*)(void*)>(0x1024ee80)(primary);record(4,300,"300");out.close();require(bool(out),"fps output closes");
 }
 void close(){require(!originalOwner,"whole guard call must retire final whitelist");reinterpret_cast<void(__cdecl*)()>(0x101ce460)();require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(methods(query("VEngineCvar007"))[13])(query("VEngineCvar007"),"fps_max"),"fps no longer exposed after module unregister");reinterpret_cast<void(__cdecl*)()>(fpsExit)();require(!live(reinterpret_cast<void*>(uintptr_t(fpsPayload))),"fps payload really retired");reinterpret_cast<void(__cdecl*)()>(traceExit)();reinterpret_cast<void(__cdecl*)()>(pureExit)();reinterpret_cast<void(__cdecl*)()>(serverExit)();require(serverFrees==1&&!live(serverBuffer),"actual constructed server storage retirement");table[5]=priorRelease;}
 void predict(std::vector<uint8_t>& expected,const char* parser){
  // Predict declared imported timer binding and actual loader argument identity;
  // never copy an observed-difference range from the retired image.
  wr<uint32_t>(expected.data(),0x31a530,uint32_t(timer));require(lastFilename&&rd<uint32_t>(image.base,0x4124e8)==lastFilename,"retained actual successful filename argument identity");wr<uint32_t>(expected.data(),0x4124e8,lastFilename);
  auto server=retiredServer;wr<uint32_t>(server.data(),0,0x103234b0);for(auto p:{0x12c,0x130,0x13c,0x1427c})wr<uint32_t>(server.data(),p,0);wr<int32_t>(server.data(),0x104,1);require(std::memcmp(serverObject,server.data(),server.size())==0,"entire actual server retired state after whole map calls");std::memcpy(expected.data()+0x60d4e8,server.data(),server.size());
  std::array<uint8_t,36> pure{};wr<uint32_t>(pure.data(),0,0x103b6cac);wr<uint32_t>(pure.data(),12,0x10348b80);wr<uint32_t>(pure.data(),16,0x10348b88);wr<uint32_t>(pure.data(),24,0x1011cda0);wr<uint32_t>(pure.data(),28,0x101c4bb0);pure[32]=2;std::memcpy(expected.data()+0x621770,pure.data(),pure.size());
  std::array<uint8_t,88> trace{};for(auto v:std::array<std::pair<size_t,uint32_t>,9>{{{0,0x103b6cac},{12,0x10348c24},{16,0x10348c38},{20,0x80000},{24,0x103b6ed8},{28,0x10621810},{32,0x1031ebfc},{36,0},{40,3}}})wr<uint32_t>(trace.data(),v.first,v.second);std::memcpy(expected.data()+0x621810,trace.data(),trace.size());
  std::array<uint8_t,88> fps{};for(auto v:std::array<std::pair<size_t,uint32_t>,7>{{{0,0x103b6cac},{12,0x103618f8},{16,0x10361900},{24,0x103b6ed8},{28,0x1066d678},{32,0x103233e4},{40,4}}})wr<uint32_t>(fps.data(),v.first,v.second);wr<float>(fps.data(),44,300.0f);wr<int32_t>(fps.data(),48,300);std::memcpy(expected.data()+0x66d678,fps.data(),fps.size());
  wr<uint32_t>(expected.data(),0x6a7634,0x10412450);std::memset(expected.data()+0x6a7530,0,256);for(unsigned char c:std::string("{}()':"))wr<uint8_t>(expected.data(),0x6a7530+c,1);wr<uint8_t>(expected.data(),0x6a763d,1);
  for(size_t i=0;i<5;++i)wr<uint32_t>(expected.data(),0x667cbc+i*4,i<3?UINT32_MAX:1u);
  std::ifstream in(parser,std::ios::binary);in.read(reinterpret_cast<char*>(expected.data()+0x6a77c8),32768);require(in.gcount()==32768,"independent combined parser token history");
  auto word=[&](){uint32_t v=0;in.read(reinterpret_cast<char*>(&v),4);require(bool(in),"parser prediction scalar");return v;};
  for(unsigned i=0;i<64;++i){auto kind=word();require(kind<=2,"parser prediction frame");uint32_t value=kind==2?UINT32_MAX:0;if(kind==1){auto n=word();require(n&&n<256,"bounded predicted symbol");std::string key(n,'\0');in.read(key.data(),n);auto found=std::find_if(::symbols.rbegin(),::symbols.rend(),[&](const auto& v){return v.name==key;});require(found!=::symbols.rend(),"predicted symbol was genuinely interned");value=found->cs;}wr<uint32_t>(expected.data(),0x412500+i*4,value);}require(in.peek()==std::char_traits<char>::eof(),"complete parser prediction");
 }
 ~FpsMapCompositionReferenceFixture(){table[1]=uintptr_t(&allocateBoundary);table[5]=priorRelease;active=nullptr;}
};
LONG WINAPI mapWhitelistFault(EXCEPTION_POINTERS* p){if(p&&p->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION){auto& c=*p->ContextRecord;std::cerr<<"MAP_FAULT_STACK "<<std::hex;auto frame=c.Ebp;for(unsigned i=0;i<12&&frame;++i){MEMORY_BASIC_INFORMATION info{};if(!VirtualQuery(reinterpret_cast<void*>(frame),&info,sizeof(info))||info.State!=MEM_COMMIT||(info.Protect&(PAGE_NOACCESS|PAGE_GUARD))||frame+8>uintptr_t(info.BaseAddress)+info.RegionSize)break;auto next=rd<uint32_t>(reinterpret_cast<void*>(frame),0);auto ret=rd<uint32_t>(reinterpret_cast<void*>(frame),4);std::cerr<<ret<<' ';if(next<=frame)break;frame=next;}std::cerr<<std::dec<<'\n';}return EXCEPTION_CONTINUE_SEARCH;}
#endif
