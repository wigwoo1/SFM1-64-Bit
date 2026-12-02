// TEST ONLY real filesystem enumeration/hash/cache with actual whitelist callback.
#include "pure_whitelist_files_test_fixture.h"
#ifdef _WIN64
#include "source_pure_whitelist_crc_candidate.h"
#endif
struct Requests {
 std::vector<std::pair<std::string,uint32_t>> calls;std::vector<std::string> candidates;uint32_t hashes=0;
 static std::string normalized(std::string s){std::replace(s.begin(),s.end(),'/','\\');return fold(s);}
 void requested(const std::string& path,uint32_t mode){calls.push_back({normalized(path),mode});}
 void considered(const std::string& path){candidates.push_back(normalized(path));}
 void hashed(const std::string&){++hashes;}
 void write(std::ostream& out){emit(out,uint32_t(calls.size()));for(const auto& row:calls){text(out,row.first);emit(out,row.second);}std::sort(candidates.begin(),candidates.end());emit(out,uint32_t(candidates.size()));for(const auto& s:candidates)text(out,s);emit(out,hashes);}
};Requests requests;
#ifndef _WIN64
uintptr_t filesystemBase=0;void* filesystemObject=nullptr;unsigned trackerDestructions=0,trackerRetirements=0;
void crcObservation(unsigned slot,CONTEXT& c){
 if(slot==0){require(c.Ecx==uintptr_t(filesystemObject)&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),8)==uintptr_t(originalOwner)+128&&c.Edx==filesystemBase+0x11010,"actual filesystem cache request and embedded CRC callback");requests.requested(static_cast<char*>(pointer(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),0))),rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));}
 else if(slot==1){require(c.Ecx==uintptr_t(originalOwner)+128&&rd<uint32_t>(originalOwner,4)==1,"genuine borrowed synchronous owner callback");requests.considered(static_cast<char*>(pointer(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4))));}
 else if(slot==2){require(c.Ecx==uintptr_t(filesystemObject)+0x170&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)!=0,"real checksum worker receives tracker and open file");++requests.hashes;}
 else throw std::runtime_error("unexpected checksum observation slot");
 c.EFlags|=0x10000;
}
uint32_t flags(){return reinterpret_cast<uint32_t(__thiscall*)(void*)>(filesystemBase+0x17610)(filesystemObject);}
void flags(uint32_t value){reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(filesystemBase+0x1a30)(filesystemObject,value);}
bool query(const std::string& filename,uint32_t& result){auto* v=*static_cast<uintptr_t**>(filesystemObject);require(v[0x188/4]==filesystemBase+0x19d0,"actual public CRC query adapter");return reinterpret_cast<bool(__thiscall*)(void*,const char*,const char*,uint32_t*)>(v[0x188/4])(filesystemObject,"GAME",filename.c_str(),&result);}
void cache(){PrivateX86BoundaryObserverFixture observer{{0x101b310a,0x101b3540,filesystemBase+0x183e0,0},crcObservation};observer.configure(true);reinterpret_cast<void(__thiscall*)(void*)>(0x101b3360)(originalOwner);observer.configure(false);require(rd<uint32_t>(originalOwner,4)==1,"synchronous caching does not retain/release the caller owner");}
#else
using Cache=SourcePureWhitelistCrcCandidate<Files>;
struct CacheGuard {std::array<uint64_t,4> before;Cache cache;std::array<uint64_t,4> after;explicit CacheGuard(Files& files):cache(files){before.fill(0x1367aacf5bb5e1d3ull);after=before;}void check(){for(auto x:before)require(x==0x1367aacf5bb5e1d3ull,"native cache prefix guard");for(auto x:after)require(x==0x1367aacf5bb5e1d3ull,"native cache suffix guard");require(uintptr_t(&cache)>UINT32_MAX,"native cache owner full-width");for(const auto& row:cache.entries())require(uintptr_t(&row)>UINT32_MAX&&uintptr_t(row.first.c_str())>UINT32_MAX,"native owned checksum/key addresses full-width");}};
#endif
int main(int argc,char** argv){try{require(argc==6,"engine/providers/input/output/disposable root");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream inputFile(argv[3],std::ios::binary);require(bool(inputFile),"authored input");auto cases=profiles(inputFile);auto root=std::filesystem::absolute(argv[5]).lexically_normal();require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable root");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);auto filesystemOwner=std::make_unique<NativeMaterialFileSystemFixture>(argv[2]);auto& files=*filesystemOwner;filesystemBase=uintptr_t(files.module);filesystemObject=files.object;require(files.table[0x184/4]==filesystemBase+0x11010&&files.table[0x190/4]==filesystemBase+0x17610&&files.table[0x194/4]==filesystemBase+0x1a30,"actual checksum/flag interface methods");reinterpret_cast<void(__thiscall*)(void*)>(files.table[12])(files.object);files.add(root.string(),"GAME",0);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(image.base,0x31a4e4,uint32_t(uintptr_t(&warning)));wr<uint32_t>(image.base,0x31a4dc,uint32_t(uintptr_t(&fatal)));EngineCRTReferenceFixture runtime(image);require(flags()==0,"actual initial filesystem flags");
#else
 Files files{root};CacheGuard storage(files);auto& checksumCache=storage.cache;
#endif
 auto readFlags=[&](){
#ifndef _WIN64
 return flags();
#else
 return checksumCache.flags();
#endif
 };
 auto changeFlags=[&](uint32_t value){
#ifndef _WIN64
 flags(value);
#else
 checksumCache.flags(value);
#endif
 };
 auto cacheRules=[&](){
#ifndef _WIN64
 cache();
#else
 checksumCache.cache(*nativeOwner,requests);storage.check();
#endif
 };
 auto checkQueries=[&](const std::vector<std::string>& queries){emit(out,uint32_t(queries.size()));auto before=selectedBytes();for(const auto& filename:queries){std::array<uint32_t,3> result{{0x11223344,0x9e3779b9,0xaabbccdd}};bool found;
#ifndef _WIN64
 found=query(filename,result[1]);
#else
 found=checksumCache.query("GAME",filename,result[1]);
#endif
 require(result[0]==0x11223344&&result[2]==0xaabbccdd&&(found||result[1]==0x9e3779b9),"CRC query exact output extent and miss preservation");emit(out,uint32_t(found));emit(out,result[1]);}unchanged(before);};
 std::vector<std::string> allQueries;
 for(unsigned profile=0;profile<cases.size();++profile){checkBorrowed(files,root);allQueries.insert(allQueries.end(),cases[profile].queries.begin(),cases[profile].queries.end());
#ifndef _WIN64
 createOriginal(files.object);
#else
 nativeOwner=new(allocate(sizeof(Owner)))Owner(memory,files);
#endif
  for(unsigned phase=0;phase<7;++phase){requests={};warnings.clear();if(phase==1){
#ifndef _WIN64
 parseOriginal(cases[profile].batches[0]);parseOriginal(cases[profile].batches[1]);
#else
 auto diagnostics=[](const std::string& s){warnings.push_back(s);};nativeOwner->parse(cases[profile].batches[0],diagnostics);nativeOwner->parse(cases[profile].batches[1],diagnostics);
#endif
 }if(profile==0&&phase==2){
#ifndef _WIN64
 require(rd<uint32_t>(filesystemObject,0x1d4)==UINT32_MAX&&files.table[0x178/4]==filesystemBase+0x19e0,"genuine unconfigured tracking and real enable API");reinterpret_cast<void(__thiscall*)(void*,bool)>(files.table[0x178/4])(filesystemObject,true);require(rd<uint32_t>(filesystemObject,0x1d4)==1,"actual one-time tracking initialization");
#else
 require(checksumCache.trackingState()==-1,"native unconfigured tracking");checksumCache.enableTracking(true);require(checksumCache.trackingState()==1,"native actual tracking configuration");
#endif
 }if(phase==1||phase==2)cacheRules();
 if(phase==3){for(auto value:{0u,1u,7u,0x80000000u,UINT32_MAX,0u}){changeFlags(value);require(readFlags()==value,"actual/native flag round trip");}cacheRules();}
 if(phase==4){
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x101b2d30)(originalOwner);
#else
 nativeOwner->clearForAllFiles();
#endif
 cacheRules();}
 if(phase==5){
#ifndef _WIN64
 parseOriginal(cases[profile].batches[2]);
#else
 auto diagnostics=[](const std::string& s){warnings.push_back(s);};nativeOwner->parse(cases[profile].batches[2],diagnostics);
#endif
 cacheRules();}
 if(phase==6){
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x101b35c0)(originalOwner);originalOwner=nullptr;require(liveCount()==1,"retired rule owner leaves only real CRT selected allocation");
#else
 nativeOwner->~Owner();release(nativeOwner);nativeOwner=nullptr;require(liveCount()==0,"native rule owner retired separately from checksum cache");
#endif
 }
 emit(out,profile);emit(out,phase);emit(out,readFlags());uint32_t sequence=0,mode=0;std::vector<Row> rows;if(phase!=6){
#ifndef _WIN64
 rows=fileOriginalRows(0);sequence=rd<uint16_t>(originalOwner,0);mode=rd<uint8_t>(originalOwner,136);
#else
 rows=nativeRows();sequence=nativeOwner->nextSequence();mode=nativeOwner->allFilesMode();
#endif
 }emit(out,sequence);emit(out,mode);emit(out,uint32_t(rows.size()));for(const auto& row:rows){emit(out,row.category);text(out,row.key);emit(out,row.sequence);emit(out,row.disk);emit(out,row.crc);}checkQueries(cases[profile].queries);requests.write(out);require(warnings.empty(),"authored checksum profile has no modifier diagnostics");guards();
 }
 checkBorrowed(files,root);
 }
 emit(out,uint32_t(3));emit(out,uint32_t(0));checkQueries(allQueries);checkBorrowed(files,root);out.flush();require(bool(out),"complete common wire flushed before provider teardown");
#ifndef _WIN64
 auto expected=runtime.stop();for(size_t i=0;i<5;++i)wr<uint32_t>(expected.data(),0x667cbc+i*4,i<3?UINT32_MAX:1u);require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine outside actual CRT/NIL state unchanged by real filesystem/CRC callbacks");image.verify();providers.verify();files.verify();{PrivateX86BoundaryObserverFixture observer{{filesystemBase+0x1b2c0,filesystemBase+0x10303,0,0},[](unsigned slot,CONTEXT& c){auto* tracker=static_cast<uint8_t*>(filesystemObject)+0x170;if(slot==0){require(c.Ecx==uintptr_t(tracker)&&trackerDestructions==0&&rd<uint32_t>(tracker,0x30)>0,"genuine populated tracker destructor entry");++trackerDestructions;}else{require(slot==1&&c.Esi==uintptr_t(filesystemObject)&&trackerDestructions==1&&trackerRetirements==0,"whole tracker destructor returned to real parent");for(size_t at:{0u,4u,0x20u,0x24u,0x30u})require(rd<uint32_t>(tracker,at)==0,"retired tracker allocations/capacities/counts cleared");++trackerRetirements;}c.EFlags|=0x10000;}};observer.configure(true);filesystemOwner.reset();observer.configure(false);}require(trackerDestructions==1&&trackerRetirements==1&&GetModuleHandleA("filesystem_stdio.dll")==nullptr,"actual populated provider cleanup and normal module unload");require(std::memcmp(image.base,expected.data(),image.size)==0,"late provider retirement does not touch retired engine/whitelist owners");providers.verify();{std::ofstream lifetime(std::string(argv[4])+".lifetime",std::ios::binary);emit(lifetime,uint32_t(trackerDestructions));emit(lifetime,uint32_t(trackerRetirements));emit(lifetime,uint32_t(1));lifetime.close();require(bool(lifetime),"actual cleanup proof closes");}
#else
 checksumCache.clear();storage.check();require(checksumCache.entries().empty(),"native populated checksum cache actually releases its entries");
#endif
 guards();require(liveCount()==0,"all selected storage balanced");out.close();require(bool(out),"wire closes");std::cout<<"{\"passed\":true,\"profiles\":3,\"states\":22}\n";
 }catch(const std::exception& e){std::cerr<<"PURE_CRC_FAILED: "<<e.what()<<'\n';return 1;}}
