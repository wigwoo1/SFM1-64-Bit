// TEST ONLY complete original entry-expansion helper with real filesystem.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#include <filesystem>
#include <sstream>
#ifdef _WIN64
#include "source_search_path_entry_candidate.h"
#endif
template<class T>T readEntry(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string entryText(std::istream& in){auto n=readEntry<uint32_t>(in);require(n<1024,"input text extent");std::string s(n,'\0');require(bool(in.read(s.data(),n)),"input text");return s;}
struct EntryRow {std::string base,path,id,language;uint32_t first,low,temporary;};
struct EntryMount {std::string path,id;uint32_t position;};std::vector<EntryMount> entryMounts;
#ifndef _WIN64
void* entryContext=nullptr;void* entryFilesystem=nullptr;const EntryRow* entryRow=nullptr;unsigned helperEntries=0,copy512=0,steamCalls=0;
void observeEntry(unsigned slot,CONTEXT& c){auto* stack=reinterpret_cast<void*>(c.Esp);
 if(slot==0){require(c.Ecx==uintptr_t(entryFilesystem),"real filesystem mount receiver");auto p=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4)));auto id=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8)));auto position=rd<uint32_t>(stack,12);require(p&&id&&position==1,"real AddSearchPath arguments");entryMounts.push_back({p,id,position});}
 else if(slot==1){require(c.Ecx==uintptr_t(entryFilesystem),"real filesystem IsSteam receiver");++steamCalls;}
 else if(slot==2){if(rd<uint32_t>(stack,12)==512){require(rd<uint32_t>(stack,4)==uintptr_t(entryContext)+12,"actual512-byte copy targets full context path output");++copy512;}}
 else{require(c.Esi==uintptr_t(entryContext)&&std::string(reinterpret_cast<const char*>(c.Edi))==entryRow->id&&std::string(reinterpret_cast<const char*>(c.Ecx))==entryRow->path,"complete helper register-input ABI");++helperEntries;}c.EFlags|=0x10000;
}
void invokeEntry(void* context,uint8_t* first,const char* base,const char* path,const char* id,uint32_t violenceArgument){
 __asm {push esi
  push edi
  mov esi,context
  mov edi,id
  mov ecx,path
  push violenceArgument
  push base
  push first
  mov eax,0x10171ae0
  call eax
  add esp,12
  pop edi
  pop esi}
}
#else
struct EntrySink {void* identity(){return this;}bool isSteam(){return false;}void add(const std::string& path,const std::string& id,int position){entryMounts.push_back({path,id,uint32_t(position)});}};
#endif
int main(int argc,char** argv){try{
 require(argc==7,"engine/providers/imports/rows/wire/physical-report or dash/dash/dash/rows/wire/report");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream in(argv[4],std::ios::binary);require(bool(in),"rows input");auto count=readEntry<uint32_t>(in);require(count>0&&count<512,"row count");std::vector<EntryRow> rows;
 for(unsigned i=0;i<count;++i){EntryRow row;row.base=entryText(in);row.path=entryText(in);row.id=entryText(in);row.language=entryText(in);row.first=readEntry<uint32_t>(in);row.low=readEntry<uint32_t>(in);row.temporary=readEntry<uint32_t>(in);require(row.base.rfind("D:",0)==0&&row.first<=1&&row.low<=1&&row.temporary<=1,"disposable bounded row");rows.push_back(std::move(row));}require(in.peek()==std::char_traits<char>::eof(),"input tail");std::ofstream out(argv[5],std::ios::binary),physical(argv[6],std::ios::binary);require(bool(out)&&bool(physical),"outputs");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);std::ifstream imports(argv[3]);auto kernel=GetModuleHandleW(L"kernel32.dll");uint32_t at;std::string symbol;unsigned importsBound=0;
 while(imports>>std::hex>>at>>symbol){auto f=GetProcAddress(kernel,symbol.c_str());require(f,"real kernel import");wr<uint32_t>(image.base,at-0x10000000,uint32_t(uintptr_t(f)));++importsBound;}require(importsBound>50,"authenticated kernel metadata");
 for(const auto& p:std::vector<std::pair<uint32_t,const char*>>{{0x1031a4d0,"CommandLine"},{0x1031a4dc,"Error"},{0x1031a4e4,"Warning"}}){auto f=GetProcAddress(providers.tier,p.second);require(f,"genuine tier0 export");wr<uint32_t>(image.base,p.first-0x10000000,uint32_t(uintptr_t(f)));}
 EngineCRTReferenceFixture runtime(image);NativeMaterialFileSystemFixture filesystem(argv[2]);entryFilesystem=filesystem.object;auto fsBase=reinterpret_cast<uintptr_t>(filesystem.module);require(filesystem.table[8]==fsBase+0x12020,"actual stdio IsSteam method");require(!reinterpret_cast<bool(__thiscall*)(void*)>(filesystem.table[8])(filesystem.object),"actual stdio provider is not Steam");
 auto* command=reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(providers.tier,"CommandLine"))();auto* ct=*static_cast<uintptr_t**>(command);require(ct[0]==reinterpret_cast<uintptr_t>(providers.tier)+0x1c90,"actual argc argv creator");
 const auto baseline=liveCount();
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-"&&std::string(argv[3])=="-","native no original runtime inputs");static_assert(offsetof(SourceSearchPathEntryContextCandidate,modPath)==24&&sizeof(SourceSearchPathEntryContextCandidate)==536,"owned64 fullwidth carrier");EntrySink sink;
#endif
 for(unsigned i=0;i<count;++i){const auto& row=rows[i];entryMounts.clear();emit(out,i);
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(filesystem.table[12])(filesystem.object);
 const char* args[]={"entry-test","-tempcontent"};reinterpret_cast<void(__thiscall*)(void*,int,const char*const*)>(ct[0])(command,row.temporary?2:1,args);require((reinterpret_cast<int(__thiscall*)(void*,const char*)>(ct[10])(command,"-tempcontent")!=0)==bool(row.temporary),"real command-line flag selection");
 alignas(16)std::array<uint8_t,524+32> storage;storage.fill(0xa5);auto before=storage;auto* context=storage.data()+16;require(reinterpret_cast<void*(__thiscall*)(void*)>(0x101718b0)(context)==context,"genuine context constructor receiver/result");auto expected=before;wr<uint32_t>(expected.data(),16,0);wr<uint32_t>(expected.data(),20,0);expected[28]=0;require(storage==expected,"entire524-byte constructor state plus guards,filesystem field untouched");
 wr<uint32_t>(context,0,uint32_t(uintptr_t(row.base.c_str())));wr<uint32_t>(context,4,row.language.empty()?0:uint32_t(uintptr_t(row.language.c_str())));wr<uint32_t>(context,8,uint32_t(uintptr_t(filesystem.object)));expected=storage;
 alignas(16)std::array<uint8_t,33> firstGuard;firstGuard.fill(0xb9);firstGuard[16]=uint8_t(row.first);auto firstBefore=firstGuard;
 entryContext=context;entryRow=&row;helperEntries=copy512=steamCalls=0;
 {PrivateX86BoundaryObserverFixture observer{{uint32_t(filesystem.table[10]),uint32_t(filesystem.table[8]),0x10250760,0x10171ae0},observeEntry};observer.configure(true);invokeEntry(context,firstGuard.data()+16,row.base.c_str(),row.path.c_str(),row.id.c_str(),row.low);observer.configure(false);}
 require(helperEntries==1&&copy512==(row.first&&_stricmp(row.id.c_str(),"game")==0?1u:0u),"whole entry and exact context copy count");require(steamCalls==(!_stricmp(row.id.c_str(),"game")&&!row.language.empty()?1u:0u),"genuine language service branch");
 auto mod=std::string(reinterpret_cast<const char*>(context+12));if(copy512){require(mod.size()<260,"admitted resolved path");std::memset(expected.data()+28,0,512);std::memcpy(expected.data()+28,mod.data(),mod.size());}require(storage==expected,"all original524context bytes and guards preserved except exact path output");firstBefore[16]=firstGuard[16];require(firstGuard==firstBefore,"one-byte first-game flag owner guards");emit(out,uint32_t(firstGuard[16]));text(out,mod);
 require(liveCount()==baseline,"selected engine storage balanced per entry");
#else
 SourceSearchPathEntryContextCandidate context;context.directory=row.base.c_str();context.language=row.language.empty()?nullptr:row.language.c_str();context.filesystem=sink.identity();require(uintptr_t(&context)>UINT32_MAX&&uintptr_t(context.filesystem)>UINT32_MAX,"actual native context and service addresses");bool first=row.first!=0;sourceSearchPathEntryCandidate(context,first,row.base,row.path,row.id,row.low!=0,row.temporary!=0,sink);emit(out,uint32_t(first));text(out,context.modPath.data());
#endif
 emit(out,uint32_t(entryMounts.size()));for(const auto& mount:entryMounts){text(out,mount.path);text(out,mount.id);emit(out,mount.position);}
#ifndef _WIN64
 emit(physical,i);for(const char* id:{"GAME","MOD","GAMEBIN"}){std::vector<char> buffer(32768,char(0x5b));auto n=reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(filesystem.table[16])(filesystem.object,id,false,buffer.data(),int(buffer.size()));require(n>0&&n<int(buffer.size())&&buffer[size_t(n)-1]==0,"real physical search-path query");text(physical,id);text(physical,std::string(buffer.data()));}
#endif
 guards();}
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(filesystem.table[12])(filesystem.object);runtime.stop();require(liveCount()==0,"all selected CRT storage retired");filesystem.verify();image.verify();providers.verify();
#endif
 out.close();physical.close();require(bool(out)&&bool(physical),"outputs close");std::cout<<"{\"passed\":true,\"cases\":"<<count<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"SEARCH_ENTRY_FAILED: "<<e.what()<<'\n';return 1;}}
