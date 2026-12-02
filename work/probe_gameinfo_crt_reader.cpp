// TEST ONLY genuine original lowIO/stdio/file/parser lifecycle versus owned64.
#include "pure_whitelist_files_test_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#ifdef _WIN64
#include "source_gameinfo_document_reader_candidate.h"
#endif
void treeWire(std::ostream& out,const SourceMaterialPatchNodeCandidate& n){text(out,n.key);emit(out,n.kind);if(n.kind==1)text(out,n.text);else if(n.kind==2||n.kind==3)emit(out,n.bits);else require(n.kind==0,"admitted parsed scalar kind");emit(out,uint32_t(n.children.size()));for(const auto& c:n.children)treeWire(out,c);}
#ifndef _WIN64
std::string currentPath;HANDLE readHandle=nullptr;unsigned opens=0,reads=0,closes=0;
void observeIO(unsigned slot,CONTEXT& c){auto* s=reinterpret_cast<void*>(c.Esp);
 if(slot<2){std::filesystem::path p=slot==0?std::filesystem::path(reinterpret_cast<const wchar_t*>(uintptr_t(rd<uint32_t>(s,4)))):std::filesystem::path(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,4))));require(p.lexically_normal()==std::filesystem::path(currentPath).lexically_normal(),"actual OS opens exact disposable input");require(rd<uint32_t>(s,8)==GENERIC_READ&&rd<uint32_t>(s,20)==OPEN_EXISTING,"actual OS open is read-only existing file");++opens;}
 else if(slot==2){auto h=reinterpret_cast<HANDLE>(uintptr_t(rd<uint32_t>(s,4)));require(!readHandle||h==readHandle,"one actual read handle");readHandle=h;++reads;}
 else{auto h=reinterpret_cast<HANDLE>(uintptr_t(rd<uint32_t>(s,4)));require(h&&h!=INVALID_HANDLE_VALUE&&(!readHandle||h==readHandle)&&closes==0,"actual close consumes the file handle");readHandle=h;++closes;}c.EFlags|=0x10000;
}
#else
struct NativeReader {bool read(const std::string& path,std::string& bytes){std::ifstream file(path,std::ios::binary);if(!file)return false;bytes.assign(std::istreambuf_iterator<char>(file),{});return !file.bad();}};
#endif
int main(int argc,char** argv){try{
 require(argc==6,"engine/providers/imports/fixture-root/wire or dash/dash/dash/root/wire");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 auto directory=std::filesystem::canonical(argv[4]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private fixture directory");std::ofstream out(argv[5],std::ios::binary);require(bool(out),"wire opens");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);std::ifstream imports(argv[3]);uint32_t at;std::string symbol;unsigned count=0;
 auto kernel=GetModuleHandleW(L"kernel32.dll");while(imports>>std::hex>>at>>symbol){auto f=GetProcAddress(kernel,symbol.c_str());require(f,"genuine kernel import");wr<uint32_t>(image.base,at-0x10000000,uint32_t(uintptr_t(f)));++count;}require(count>50,"complete authenticated kernel imports");
 kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));
 for(const auto& p:std::vector<std::pair<uint32_t,const char*>>{{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4d4,"?DevMsg@@YAXPBDZZ"},{0x1031a4dc,"Error"},{0x1031a4e4,"Warning"}}){auto f=GetProcAddress(providers.tier,p.second);require(f,"genuine tier0 import");wr<uint32_t>(image.base,p.first-0x10000000,uint32_t(uintptr_t(f)));}
 EngineCRTReferenceFixture runtime(image);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(image.base+0x6b82b0,quote.data(),quote.size())==0,"actual quote converter");
 require(reinterpret_cast<int(__cdecl*)()>(0x102f11a2)()==0,"whole genuine lowIO startup");auto* low=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1120)));require(low&&live(low)&&block(low).size==2048&&rd<uint32_t>(image.base,0x6c110c)==32,"actual lowIO descriptor owner");
 require(reinterpret_cast<int(__cdecl*)()>(0x102e2e45)()==0,"whole genuine stdio startup");auto* streams=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1244)));require(streams&&live(streams)&&block(streams).size==2048&&rd<uint32_t>(image.base,0x6c2260)==512,"actual512stream owner");for(unsigned i=0;i<512;++i)require(rd<uint32_t>(streams,i*4)==(i<20?0x10415d90+i*32:0),"complete initialized stream pointer table");
 std::array<uint32_t,4> points{{uint32_t(uintptr_t(GetProcAddress(kernel,"CreateFileW"))),uint32_t(uintptr_t(GetProcAddress(kernel,"CreateFileA"))),uint32_t(uintptr_t(GetProcAddress(kernel,"ReadFile"))),uint32_t(uintptr_t(GetProcAddress(kernel,"CloseHandle")))}};
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-"&&std::string(argv[3])=="-","owned64 without original runtime inputs");NativeReader reader;require(uintptr_t(&reader)>UINT32_MAX,"native reader fullwidth");
#endif
 unsigned index=0;for(const char* file:{"basic.txt","nested.txt","large.txt","empty.txt","invalid.txt","whitespace.txt","comment.txt","name.txt","quoted-name.txt","quoted-empty.txt","open.txt","name-comment.txt","missing.txt"}){auto path=(directory/file).string();emit(out,index++);
#ifndef _WIN64
 currentPath=path;readHandle=nullptr;opens=reads=closes=0;Node root=nullptr;
 {PrivateX86BoundaryObserverFixture observer{points,observeIO};observer.configure(true);root=reinterpret_cast<Node(__cdecl*)(const char*)>(0x10171fc0)(path.c_str());observer.configure(false);}
 require(opens>=1&&opens<=2,"actual OS open attempted");require((std::string(file)=="missing.txt")?(!root&&reads==0&&closes==0):((reads>0||std::string(file)=="empty.txt")&&closes==1),"actual read/close lifecycle for existing versus missing file");
 emit(out,uint32_t(root!=nullptr));if(root){std::vector<const void*> allocations;auto parsed=extract(root,allocations);treeWire(out,parsed);dispose(root);for(auto p:allocations)require(!live(p),"every parsed node/string retired");}
 require(live(low)&&live(streams),"I/O owners survive per-document cleanup");
#else
 auto root=sourceGameInfoReadDocumentCandidate(reader,path);emit(out,uint32_t(root.has_value()));if(root){require(uintptr_t(&*root)>UINT32_MAX,"actual native owned root");treeWire(out,*root);}
#endif
 guards();}
#ifndef _WIN64
 reinterpret_cast<void(__cdecl*)()>(0x102e2ef6)();require(!live(streams),"genuine stdio retirement frees exact pointer-table owner");reinterpret_cast<void(__cdecl*)()>(0x102f13e7)();require(!live(low),"genuine lowIO retirement frees exact descriptor owner");for(unsigned i=0;i<64;++i)require(rd<uint32_t>(image.base,0x6c1120+i*4)==0,"all actual lowIO block references cleared");
 runtime.stop();require(liveCount()==0,"selected document/I/O/CRT owners balanced");image.verify();providers.verify();
#endif
 out.close();require(bool(out),"wire closes");std::cout<<"{\"passed\":true,\"files\":"<<index<<"}\n";
 }catch(const std::exception& e){std::cerr<<"CRT_READER_FAILED: "<<e.what()<<'\n';return 1;}}
