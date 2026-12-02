// TEST ONLY actual effective whitelist interfaces and genuine filesystem conversion.
#include "pure_whitelist_files_test_fixture.h"
#ifdef _WIN64
#include "source_pure_whitelist_policy_candidate.h"
#endif
std::string currentQuery;std::vector<std::pair<bool,std::string>> conversions;uint32_t prefixCalls=0;
std::string expanded(std::string value,const std::filesystem::path& root){
 const std::pair<std::string,std::string> replacements[]={{"@ROOT@",root.generic_string()},{"@ROOT_UPPER@",root.generic_string()},{"@OUTSIDE@",root.generic_string()+"-sibling"}};
 for(const auto& row:replacements)if(value.rfind(row.first,0)==0){auto replacement=row.second;if(row.first=="@ROOT_UPPER@")for(auto& c:replacement)if(c>='a'&&c<='z')c=char(c-'a'+'A');return replacement+value.substr(row.first.size());}return value;
}
#ifndef _WIN64
void* observedFilesystem=nullptr;char* conversionBuffer=nullptr;
void policyObservation(unsigned slot,CONTEXT& c){
 if(slot==0){require(c.Ecx==uintptr_t(observedFilesystem)&&c.Edx==(*static_cast<uintptr_t**>(observedFilesystem))[0x94/4],"real filesystem full-to-relative virtual dispatch");auto* stack=reinterpret_cast<void*>(c.Esp);require(std::string(static_cast<const char*>(pointer(rd<uint32_t>(stack,0))))==currentQuery&&rd<uint32_t>(stack,8)==260,"genuine untruncated original query and260byte output");conversionBuffer=static_cast<char*>(pointer(rd<uint32_t>(stack,4)));}
 else if(slot==1){require(conversionBuffer,"paired actual path conversion return");bool ok=(c.Eax&255)!=0;auto value=std::string(conversionBuffer);if(!ok){require(value==currentQuery.substr(0,259),"real failed conversion retains copied input");value="@unchanged@";}conversions.push_back({ok,value});conversionBuffer=nullptr;}
 else{require(slot==2&&std::string(static_cast<const char*>(pointer(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4))))==currentQuery,"real whole all-mode prefix helper");++prefixCalls;}
 c.EFlags|=0x10000;
}
#else
struct ObservedPaths {
 Files& files;SourcePureWhitelistDirectoryPathsCandidate<Files> service;
 explicit ObservedPaths(Files& context):files(context),service(context){}
 Files& borrowedFilesystem()const noexcept{return files;}
 bool relativeFromAbsolute(const std::string& value,std::string& output){auto result=service.relativeFromAbsolute(value,output);conversions.push_back({result,result?output:"@unchanged@"});return result;}
};
#endif
int main(int argc,char** argv){try{require(argc==6,"engine/providers/input/output/disposable filesystem root");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream in(argv[3],std::ios::binary);require(bool(in),"authored fixture");auto cases=profiles(in);const auto root=std::filesystem::absolute(argv[5]).lexically_normal();require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable filesystem root");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);NativeMaterialFileSystemFixture files(argv[2]);reinterpret_cast<void(__thiscall*)(void*)>(files.table[12])(files.object);files.add(root.string(),"GAME",0);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(image.base,0x31a4e4,uint32_t(uintptr_t(&warning)));wr<uint32_t>(image.base,0x31a4dc,uint32_t(uintptr_t(&fatal)));EngineCRTReferenceFixture runtime(image);
#else
 Files files{root};
#endif
 for(unsigned profile=0;profile<cases.size();++profile){checkBorrowed(files,root);
#ifndef _WIN64
 createOriginal(files.object);
#else
 nativeOwner=new(allocate(sizeof(Owner)))Owner(memory,files);require(&nativeOwner->borrowedFilesystem()==&files,"native borrowed service retained");
#endif
  
#ifdef _WIN64
  ObservedPaths paths(files);SourcePureWhitelistPolicyCandidate<Owner,ObservedPaths> policy(*nativeOwner,paths);
  require(uintptr_t(&paths)>UINT32_MAX&&uintptr_t(&paths.service)>UINT32_MAX&&uintptr_t(&policy)>UINT32_MAX&&&paths.borrowedFilesystem()==&nativeOwner->borrowedFilesystem(),"actual native policy/path service full-width with same borrowed filesystem authority");
#else
  observedFilesystem=files.object;
#endif
  for(unsigned phase=0;phase<7;++phase){warnings.clear();if(phase==1||phase==2||phase==4){const auto& batch=cases[profile].batches[phase==4?2:phase-1];
#ifndef _WIN64
   parseOriginal(batch);
#else
   auto diagnostics=[](const std::string& s){warnings.push_back(s);};nativeOwner->parse(batch,diagnostics);
#endif
  }if(phase==3||(phase==5&&profile==0)){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*)>(0x101b2d30)(originalOwner);
#else
   nativeOwner->clearForAllFiles();
#endif
  }if(phase==6){
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*)>(0x101b35c0)(originalOwner);require(!live(originalOwner)&&liveCount()==1,"genuine populated/cleared owner destructor balances all selected storage");originalOwner=nullptr;
#else
   nativeOwner->~Owner();release(nativeOwner);nativeOwner=nullptr;require(liveCount()==0,"native populated/cleared owner destructor balances storage");
#endif
  }
  emit(out,profile);emit(out,phase);emit(out,uint32_t(phase!=6));uint32_t sequence=0,mode=0;std::vector<Row> rows;if(phase!=6){
#ifndef _WIN64
   rows=fileOriginalRows(0);sequence=rd<uint16_t>(originalOwner,0);mode=rd<uint8_t>(originalOwner,136);
#else
   rows=nativeRows();sequence=nativeOwner->nextSequence();mode=nativeOwner->allFilesMode();
#endif
  }emit(out,sequence);emit(out,mode);emit(out,uint32_t(rows.size()));for(const auto& r:rows){emit(out,r.category);text(out,r.key);emit(out,r.sequence);emit(out,r.disk);emit(out,r.crc);}emit(out,phase==6?0u:uint32_t(cases[profile].queries.size()));auto beforeQueries=selectedBytes();if(phase!=6)for(const auto& query:cases[profile].queries){const auto borrowedQuery=query;const void* result=nullptr;bool disk=false,crc=false,restricted=false;
#ifndef _WIN64
   currentQuery=expanded(query,root);auto beforeQuery=currentQuery;conversions.clear();prefixCalls=0;
   {PrivateX86BoundaryObserverFixture observer{{0x101b33e7,0x101b33e9,0x101b1b60,0},policyObservation};observer.configure(true);
   result=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101b3390)(originalOwner,currentQuery.c_str());
   auto* diskInterface=static_cast<uint8_t*>(originalOwner)+120;auto* crcInterface=static_cast<uint8_t*>(originalOwner)+128;
   auto diskTable=*reinterpret_cast<uintptr_t**>(diskInterface),crcTable=*reinterpret_cast<uintptr_t**>(crcInterface);
   require(diskTable[0]==0x101b3500&&crcTable[0]==0x101b3540,"actual effective interfaces from genuine constructor");
   disk=reinterpret_cast<bool(__thiscall*)(void*,const char*)>(diskTable[0])(diskInterface,currentQuery.c_str());
   crc=reinterpret_cast<bool(__thiscall*)(void*,const char*)>(crcTable[0])(crcInterface,currentQuery.c_str());
   restricted=reinterpret_cast<bool(__cdecl*)(const char*)>(0x101b1b60)(currentQuery.c_str());observer.configure(false);require(prefixCalls==1+(mode?1u:0u),"actual all-mode wrapper invokes prefix helper once; standalone predicate once");}
#else
   currentQuery=expanded(query,root);auto beforeQuery=currentQuery;conversions.clear();prefixCalls=0;
   result=policy.lookup(currentQuery);disk=policy.diskAllowed(currentQuery);crc=policy.crcRequired(currentQuery);restricted=sourcePureWhitelistRestrictedPrefixCandidate(currentQuery);
#endif
   require(currentQuery==beforeQuery&&query==borrowedQuery,"policy and conversion preserve all caller path bytes");auto found=std::find_if(rows.begin(),rows.end(),[&](const Row& r){return r.identity==result;});require(!result||found!=rows.end(),"lookup returns actual owned rule identity");
   emit(out,uint32_t(result!=nullptr));emit(out,result?found->sequence:0u);emit(out,result?found->disk:0u);emit(out,result?found->crc:0u);
   emit(out,uint32_t(disk));emit(out,uint32_t(crc));emit(out,uint32_t(restricted));emit(out,uint32_t(conversions.size()));for(const auto& conversion:conversions){emit(out,uint32_t(conversion.first));text(out,conversion.second);}
  }unchanged(beforeQueries);emit(out,uint32_t(warnings.size()));for(const auto& s:warnings)text(out,s);guards();
 }
 checkBorrowed(files,root);
 }
#ifndef _WIN64
 // Actual FirstInorder lazily constructs its shared NIL sentinel. These are
 // independently authenticated constants, not copied unknown observed bytes.
 for(size_t i=0;i<5;++i)require(rd<uint32_t>(image.base,0x667cbc+i*4)==(i<3?UINT32_MAX:1u),"genuine lazy NIL sentinel and initialization guard");
 auto expected=runtime.stop();for(size_t i=0;i<5;++i)wr<uint32_t>(expected.data(),0x667cbc+i*4,i<3?UINT32_MAX:1u);if(std::memcmp(image.base,expected.data(),image.size)!=0){std::ofstream differences(std::string(argv[4])+".image-differences.local.txt");for(size_t at=0;at<image.size;++at)if(image.base[at]!=expected[at])differences<<std::hex<<uintptr_t(image.base+at)<<" expected="<<unsigned(expected[at])<<" actual="<<unsigned(image.base[at])<<'\n';differences.close();}require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine image unchanged outside exact real CRT/NIL lifetime");image.verify();providers.verify();files.verify();
#endif
 guards();require(liveCount()==0,"all selected allocations retired");out.close();require(bool(out),"complete output closes");std::cout<<"{\"passed\":true,\"profiles\":3,\"states\":21}\n";
 }catch(const std::exception& e){std::cerr<<"PURE_WHITELIST_FAILED: "<<e.what()<<'\n';return 1;}}
