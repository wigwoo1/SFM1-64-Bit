// TEST ONLY whole section loader; real I/O and nonfatal public logging policy.
#include "pure_whitelist_files_test_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#ifdef _WIN64
#include "source_gameinfo_sections_candidate.h"
#endif
void sectionTreeWire(std::ostream& out,const SourceMaterialPatchNodeCandidate& n){text(out,n.key);emit(out,n.kind);if(n.kind==1)text(out,n.text);else if(n.kind==2||n.kind==3)emit(out,n.bits);else require(n.kind==0,"admitted tree kind");emit(out,uint32_t(n.children.size()));for(const auto& c:n.children)sectionTreeWire(out,c);}
struct SectionDiagnostic {uint32_t severity;std::string message;};
std::vector<SectionDiagnostic> sectionDiagnostics;
#ifndef _WIN64
std::string sectionPath;HANDLE sectionHandle=nullptr;unsigned sectionOpens=0,sectionReads=0,sectionCloses=0,parserLogCalls=0;size_t sectionBaseline=0;void* sectionOutputs=nullptr;
void sectionIO(unsigned slot,CONTEXT& c){auto* s=reinterpret_cast<void*>(c.Esp);
 if(slot<2){auto path=slot==0?std::filesystem::path(reinterpret_cast<const wchar_t*>(uintptr_t(rd<uint32_t>(s,4)))):std::filesystem::path(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,4))));require(path.lexically_normal()==std::filesystem::path(sectionPath).lexically_normal(),"whole loader opens exact derived disposable path");require(rd<uint32_t>(s,8)==GENERIC_READ&&rd<uint32_t>(s,20)==OPEN_EXISTING,"read-only existing mode");++sectionOpens;}
 else if(slot==2){auto h=reinterpret_cast<HANDLE>(uintptr_t(rd<uint32_t>(s,4)));require(!sectionHandle||h==sectionHandle,"one read handle");sectionHandle=h;++sectionReads;}
 else{auto h=reinterpret_cast<HANDLE>(uintptr_t(rd<uint32_t>(s,4)));require(h&&h!=INVALID_HANDLE_VALUE&&(!sectionHandle||h==sectionHandle)&&sectionCloses==0,"same file closed once");sectionHandle=h;++sectionCloses;}c.EFlags|=0x10000;
}
// The actual tier0 dispatcher calls slot0(context,message) for a registered
// listener and slot0(context) for its response policy. No executable patch or
// hardware return substitution: original Warning,Error,dispatcher all execute.
struct LogFacet {uintptr_t* table;};std::array<uintptr_t,1> listenerTable{},policyTable{};LogFacet listener{listenerTable.data()},policy{policyTable.data()};
std::vector<uint32_t> policySeverities;
void __fastcall sectionLog(void* self,void*,const void* context,const char* message){require(self==&listener&&context&&message&&sectionOutputs,"real logging listener ABI");auto severity=rd<uint32_t>(context,8);require(severity==1||severity==3,"actual Warning/Error severity");if(rd<uint32_t>(sectionOutputs,0)==0xf1f2f3f4){require(severity==1&&liveCount()>sectionBaseline,"parser diagnostics precede root publication and retirement");++parserLogCalls;}else require(liveCount()==sectionBaseline,"section diagnostics follow parsed owner retirement");sectionDiagnostics.push_back({severity,message});}
int __fastcall sectionPolicy(void* self,void*,const void* context){require(self==&policy&&context,"real response policy ABI");auto severity=rd<uint32_t>(context,8);require(severity==1||severity==3,"actual response severity");policySeverities.push_back(severity);return 0;}
#else
struct SectionReader {bool read(const std::string& path,std::string& bytes){std::ifstream file(path,std::ios::binary);if(!file)return false;bytes.assign(std::istreambuf_iterator<char>(file),{});return !file.bad();}};
#endif
int main(int argc,char** argv){try{
 require(argc==7,"engine/providers/imports/rows/wire/report or dash/dash/dash/rows/wire/report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 std::ifstream rows(argv[4],std::ios::binary);require(bool(rows),"rows");auto rowCount=input<uint32_t>(rows);require(rowCount>0&&rowCount<256,"row count");std::vector<std::pair<std::string,uint32_t>> cases;
 for(uint32_t i=0;i<rowCount;++i){auto dir=inputText(rows);auto expected=input<uint32_t>(rows);require(dir.rfind("D:",0)==0&&expected<=2,"disposable row");cases.emplace_back(dir,expected);}require(rows.peek()==std::char_traits<char>::eof(),"rows tail");
 std::ofstream out(argv[5],std::ios::binary);require(bool(out),"wire output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);std::ifstream imports(argv[3]);uint32_t at;std::string symbol;unsigned count=0;
 auto kernel=GetModuleHandleW(L"kernel32.dll");while(imports>>std::hex>>at>>symbol){auto f=GetProcAddress(kernel,symbol.c_str());require(f,"genuine kernel import");wr<uint32_t>(image.base,at-0x10000000,uint32_t(uintptr_t(f)));++count;}require(count>50,"authenticated complete kernel imports");
 kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));
 for(const auto& p:std::vector<std::pair<uint32_t,const char*>>{{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4d0,"CommandLine"},{0x1031a4d4,"?DevMsg@@YAXPBDZZ"},{0x1031a4dc,"Error"},{0x1031a4e4,"Warning"}}){auto f=GetProcAddress(providers.tier,p.second);require(f,"genuine tier0 import");wr<uint32_t>(image.base,p.first-0x10000000,uint32_t(uintptr_t(f)));}
 auto* command=reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(providers.tier,"CommandLine"))();auto* commandTable=*static_cast<uintptr_t**>(command);auto tierBase=reinterpret_cast<uintptr_t>(providers.tier);require(commandTable[0]==tierBase+0x1c90&&commandTable[10]==tierBase+0x1f10,"actual public command-line facets");const char* args[]={"section-test","-NoVConfig"};reinterpret_cast<void(__thiscall*)(void*,int,const char*const*)>(commandTable[0])(command,2,args);require(reinterpret_cast<int(__thiscall*)(void*,const char*)>(commandTable[10])(command,"-NoVConfig")==1,"actual FindParm skips configuration launch");
 auto push=reinterpret_cast<void(__cdecl*)(bool,bool)>(GetProcAddress(providers.tier,"LoggingSystem_PushLoggingState"));auto pop=reinterpret_cast<void(__cdecl*)(bool)>(GetProcAddress(providers.tier,"LoggingSystem_PopLoggingState"));auto reg=reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(providers.tier,"LoggingSystem_RegisterLoggingListener"));auto setPolicy=reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(providers.tier,"LoggingSystem_SetLoggingResponsePolicy"));require(push&&pop&&reg&&setPolicy,"real logging configuration APIs");listenerTable[0]=uintptr_t(&sectionLog);policyTable[0]=uintptr_t(&sectionPolicy);push(false,true);reg(&listener);setPolicy(&policy);
 EngineCRTReferenceFixture runtime(image);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(image.base+0x6b82b0,quote.data(),quote.size())==0,"quote conversion");require(reinterpret_cast<int(__cdecl*)()>(0x102f11a2)()==0,"lowIO startup");auto* low=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1120)));require(live(low)&&block(low).size==2048,"descriptor owner");require(reinterpret_cast<int(__cdecl*)()>(0x102e2e45)()==0,"stdio startup");auto* streams=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1244)));require(live(streams)&&block(streams).size==2048,"stream owner");
 // A genuine disposable read primes the same lazy CRT file locks as the frozen
 // reader gate, before comparing per-call ownership. No chosen lock state.
 auto warm=(std::filesystem::path(cases.front().first)/"gameinfo.txt").string();auto warmRoot=reinterpret_cast<Node(__cdecl*)(const char*)>(0x10171fc0)(warm.c_str());require(warmRoot,"real warmup file");dispose(warmRoot);sectionBaseline=liveCount();
 std::array<uint32_t,4> points{{uint32_t(uintptr_t(GetProcAddress(kernel,"CreateFileW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"CreateFileA"))),uint32_t(uintptr_t(GetProcAddress(kernel,"ReadFile"))),uint32_t(uintptr_t(GetProcAddress(kernel,"CloseHandle")))}};
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-"&&std::string(argv[3])=="-","owned64 has no original runtime inputs");SectionReader reader;require(uintptr_t(&reader)>UINT32_MAX,"native reader width");
#endif
 std::vector<std::array<uint32_t,4>> ioEvidence;
 for(unsigned i=0;i<rowCount;++i){auto directory=cases[i].first;auto expected=cases[i].second;sectionDiagnostics.clear();emit(out,i);
#ifndef _WIN64
 sectionPath=directory;if(sectionPath.back()!='/'&&sectionPath.back()!='\\')sectionPath+='\\';sectionPath+="gameinfo.txt";std::replace(sectionPath.begin(),sectionPath.end(),'/','\\');sectionHandle=nullptr;sectionOpens=sectionReads=sectionCloses=parserLogCalls=0;policySeverities.clear();
 alignas(16)std::array<uint8_t,44> slots;slots.fill(0xcd);auto originalSlots=slots;auto* record=slots.data()+16;wr<uint32_t>(record,0,0xf1f2f3f4);wr<uint32_t>(record,4,0xf1f2f3f4);wr<uint32_t>(record,8,0xf1f2f3f4);uint32_t status;
 sectionOutputs=record;{PrivateX86BoundaryObserverFixture observer{points,sectionIO};observer.configure(true);status=reinterpret_cast<uint32_t(__cdecl*)(const char*,void*,void*,void*)>(0x101720d0)(directory.c_str(),record,record+4,record+8);observer.configure(false);}sectionOutputs=nullptr;
 require(status==expected&&sectionOpens>=1&&sectionOpens<=2,"whole helper status and selected open");for(size_t k=0;k<16;++k)require(slots[k]==originalSlots[k]&&slots[28+k]==originalSlots[28+k],"three borrowed output cells bounded");
 auto root=reinterpret_cast<Node>(uintptr_t(rd<uint32_t>(record,0)));auto fs=reinterpret_cast<Node>(uintptr_t(rd<uint32_t>(record,4)));auto paths=reinterpret_cast<Node>(uintptr_t(rd<uint32_t>(record,8)));emit(out,status);emit(out,uint32_t(status==0));
 if(status==0){require(root&&fs&&paths&&live(root)&&live(fs)&&live(paths)&&fs==find(root,"FileSystem",false)&&paths==find(fs,"SearchPaths",false),"actual live section borrowing");std::vector<const void*> allocations;auto parsed=extract(root,allocations);require(allocations.size()+sectionBaseline==liveCount(),"only reachable document owners added");sectionTreeWire(out,parsed);std::vector<const void*> borrowed;sectionTreeWire(out,extract(fs,borrowed));borrowed.clear();sectionTreeWire(out,extract(paths,borrowed));dispose(root);for(auto p:allocations)require(!live(p),"owner deletes every borrowed node/payload");require(sectionDiagnostics.empty()&&policySeverities.empty(),"success has no error dispatch");}
 else if(status==1)require(!root&&uintptr_t(fs)==0xf1f2f3f4&&uintptr_t(paths)==0xf1f2f3f4,"missing file writes only root-null");
 else{require(root&&!live(root),"invalid document output is retired,never borrowed");if(!fs)require(uintptr_t(paths)==0xf1f2f3f4,"missing FileSystem leaves third cell untouched");else require(!live(fs)&&!paths,"missing SearchPaths retires FileSystem borrow");}
 require(liveCount()==sectionBaseline,"no per-call selected leaks");if(status){require(parserLogCalls==0||parserLogCalls==2,"bounded header parser warning pair");std::vector<uint32_t> severities(parserLogCalls,1);severities.push_back(1);severities.push_back(3);require(policySeverities==severities&&sectionDiagnostics.size()==severities.size(),"all genuine parser/section warning and error deliveries");}require(status==1?(sectionReads==0&&sectionCloses==0):(sectionCloses==1&&(sectionReads||std::filesystem::file_size(sectionPath)==0)),"per-file real read/close lifecycle");ioEvidence.push_back({sectionOpens,sectionReads,sectionCloses,uint32_t(policySeverities.size())});
#else
 auto diagnosticSink=[&](uint32_t kind,const std::string& message){if(!kind)sectionDiagnostics.push_back({1,message});else{sectionDiagnostics.push_back({1,message+"\n"});sectionDiagnostics.push_back({3,message+"\n"});}};auto loaded=sourceGameInfoLoadSectionsCandidate(reader,directory,diagnosticSink);require(loaded.status==expected,"owned status");auto moved=std::move(loaded);auto root=moved.document?&*moved.document:nullptr;auto fs=moved.fileSystem();auto paths=moved.searchPaths();emit(out,moved.status);emit(out,uint32_t(root!=nullptr));
 if(root){require(uintptr_t(root)>UINT32_MAX&&fs&&paths,"owned fullwidth live sections after move");sectionTreeWire(out,*root);sectionTreeWire(out,*fs);sectionTreeWire(out,*paths);}else require(!fs&&!paths,"failure exposes no retired borrow");
#endif
 emit(out,uint32_t(sectionDiagnostics.size()));for(const auto& d:sectionDiagnostics){emit(out,d.severity);text(out,d.message);}guards();}
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(0x102e2ef6)();require(!live(streams),"stream retirement");reinterpret_cast<void(__cdecl*)()>(0x102f13e7)();require(!live(low),"descriptor retirement");for(unsigned i=0;i<64;++i)require(rd<uint32_t>(image.base,0x6c1120+i*4)==0,"descriptor references clear");runtime.stop();require(liveCount()==0,"selected CRT/document ownership balanced");require(rd<uint32_t>(image.base,0x4080d8)==1,"original error mode unchanged");pop(false);image.verify();providers.verify();
#endif
 out.close();require(bool(out),"wire closes");std::ofstream report(argv[6]);report<<"{\"passed\":true,\"cases\":"<<rowCount<<",\"io\":[";for(size_t i=0;i<ioEvidence.size();++i){if(i)report<<',';auto a=ioEvidence[i];report<<'['<<a[0]<<','<<a[1]<<','<<a[2]<<','<<a[3]<<']';}report<<"]}\n";report.close();require(bool(report),"report closes");std::cout<<"{\"passed\":true,\"cases\":"<<rowCount<<"}\n";
 return 0;}catch(const std::exception& e){std::cerr<<"GAMEINFO_SECTIONS_FAILED: "<<e.what()<<'\n';return 1;}}
