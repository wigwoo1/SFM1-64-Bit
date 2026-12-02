// TEST ONLY actual engine interface acquisition; native provider identity
// fixtures are not implementations of the original asynchronous/queued APIs.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#ifdef _WIN64
#include "source_interface_bindings_candidate.h"
#endif
#include <filesystem>
template<class T>T readScalar(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string readText(std::istream& in){auto n=readScalar<uint32_t>(in);require(n<256,"bounded interface name");std::string s(n,char(0));require(bool(in.read(s.data(),n)),"interface name");return s;}
struct Operation {bool connect;std::vector<unsigned> factories;};
const std::array<std::string,3> exposed{{"VFileSystem017","VNewAsyncFileSystem001","QueuedLoaderVersion001"}};
std::vector<std::string> names;std::vector<std::pair<unsigned,std::string>> calls;
#ifndef _WIN64
using Factory=void*(__cdecl*)(const char*,int*);
std::array<Factory,2> providerFactories{};std::array<std::array<void*,3>,2> facets{};
void* factory(unsigned id,const char* name,int* status){require(id<2&&status==nullptr,"actual binder passes null status to real factory");calls.push_back({id,name});return providerFactories[id](name,status);}
void* __cdecl firstFactory(const char* name,int* status){return factory(0,name,status);}
void* __cdecl secondFactory(const char* name,int* status){return factory(1,name,status);}
std::vector<void*> cellAddresses;
unsigned role(void* p){if(!p)return 0;for(unsigned owner=0;owner<2;++owner)for(unsigned i=0;i<3;++i)if(p==facets[owner][i])return owner*3+i+1;throw std::runtime_error("unexpected actual provider interface outside discovered catalog");}
void checkProvider(void* object,const std::string& expected){auto* secondary=static_cast<uint8_t*>(object)+4;auto* v=*reinterpret_cast<uintptr_t**>(secondary);
 auto handle=reinterpret_cast<void*(__thiscall*)(void*,const char*,const char*,const char*)>(v[2])(secondary,"service.txt","rb","GAME");require(handle,"real provider opens disposable file through acquired interface");std::array<char,128> bytes{};auto n=reinterpret_cast<int(__thiscall*)(void*,void*,int,void*)>(v[0])(secondary,bytes.data(),int(bytes.size()),handle);reinterpret_cast<void(__thiscall*)(void*,void*)>(v[3])(secondary,handle);require(n==int(expected.size())&&std::string(bytes.data(),size_t(n))==expected,"real provider reads complete actual bytes");}
#else
struct FileContext {std::filesystem::path root;struct Facet{FileContext* owner;unsigned index;};std::array<Facet,3> facets;
 explicit FileContext(std::filesystem::path p):root(std::move(p)),facets{{{this,0},{this,1},{this,2}}}{}
 void* query(const std::string& name){for(unsigned i=0;i<3;++i)if(name==exposed[i])return &facets[i];return nullptr;}
 void check(const std::string& expected){std::ifstream in(root/"service.txt",std::ios::binary);require(bool(in),"native fixture file opens");std::string bytes(std::istreambuf_iterator<char>(in),{});require(!in.bad()&&bytes==expected,"native fixture actual filesystem read");for(unsigned i=0;i<3;++i)require(facets[i].owner==this&&facets[i].index==i&&uintptr_t(&facets[i])>UINT32_MAX,"borrowed native facet/context identity and liveness");}
};
std::array<FileContext*,2> contexts{};
unsigned role(void* p){if(!p)return 0;for(unsigned owner=0;owner<2;++owner)for(unsigned i=0;i<3;++i)if(p==&contexts[owner]->facets[i])return owner*3+i+1;throw std::runtime_error("unknown native borrowed resource");}
#endif
int main(int argc,char** argv){try{require(argc==7,"engine/providers/input/output/mount/profile");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);auto mount=std::filesystem::absolute(argv[5]);require(mount.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"disposable mount");auto profile=std::stoul(argv[6]);require(profile<2,"two profiles");std::ifstream input(argv[3],std::ios::binary);require(bool(input)&&readScalar<uint32_t>(input)==56,"56 named borrowed interface cells");for(unsigned i=0;i<56;++i)names.push_back(readText(input));std::vector<Operation> operations;
 for(unsigned p=0;p<2;++p){auto count=readScalar<uint32_t>(input);require(count<32,"bounded operations");for(unsigned i=0;i<count;++i){Operation op;op.connect=readScalar<uint32_t>(input)!=0;auto n=readScalar<uint32_t>(input);require(n<3,"bounded real factories");while(n--){auto id=readScalar<uint32_t>(input);require(id<2,"known provider");op.factories.push_back(id);}if(p==profile)operations.push_back(op);}}require(input.peek()==std::char_traits<char>::eof(),"input extent");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);
 NativeMaterialFileSystemFixture first((mount/"a").string()),second((mount/"b").string());std::array<NativeMaterialFileSystemFixture*,2> files{{&first,&second}};
 require(first.module!=second.module&&first.object!=second.object,"two independently loaded real filesystem providers");
 for(unsigned j=0;j<2;++j){auto& f=*files[j];std::array<char,32768> path{};require(GetModuleFileNameA(f.module,path.data(),DWORD(path.size()))&&std::filesystem::equivalent(std::filesystem::path(path.data()),mount/(j?"b":"a")/"filesystem_stdio.dll"),"real private provider full path");providerFactories[j]=reinterpret_cast<Factory>(GetProcAddress(f.module,"CreateInterface"));for(unsigned i=0;i<3;++i){facets[j][i]=providerFactories[j](exposed[i].c_str(),nullptr);require(facets[j][i],"real provider facet");}reinterpret_cast<void(__thiscall*)(void*)>(f.table[12])(f.object);f.add((mount/(j?"b":"a")).string(),"GAME",0);}
 for(unsigned i=0;i<56;++i){auto at=0x1040e8e8+i*8;require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(image.base,at-0x10000000))))==names[i],"actual installed catalog names");cellAddresses.push_back(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,at+4-0x10000000))));require(rd<uint32_t>(cellAddresses.back(),0)==0,"genuine initially empty engine alias cell");}
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native64 without original runtime inputs");FileContext first(mount/"a"),second(mount/"b");contexts={&first,&second};std::vector<SourceInterfaceBindingCellCandidate> cells;cells.reserve(56);for(const auto& name:names)cells.push_back({name,nullptr});SourceInterfaceBindingsCandidate binder(cells);require(uintptr_t(&binder)>UINT32_MAX&&uintptr_t(cells.data())>UINT32_MAX,"native fullwidth real binding owner/cells");
#endif
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output opens");unsigned step=0;
 auto snapshot=[&](){emit(out,uint32_t(step++));
#ifndef _WIN64
  auto depth=rd<int32_t>(image.base,0x69422c);auto count=rd<uint32_t>(image.base,0x694230);require(count<=56&&rd<uint32_t>(image.base,0x643f20)==0,"bounded history;not a fabricated whole engine runtime binding");emit(out,depth);emit(out,count);
  for(auto cell:cellAddresses)emit(out,uint32_t(role(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(cell,0))))));
  for(unsigned i=0;i<56;++i){auto cell=rd<uint32_t>(image.base,0x693f80+i*8);auto tag=rd<int32_t>(image.base,0x693f84+i*8);if(i>=count){require(cell==0&&tag==0,"unused genuine history remains zero");continue;}auto found=std::find(cellAddresses.begin(),cellAddresses.end(),reinterpret_cast<void*>(uintptr_t(cell)));require(found!=cellAddresses.end(),"real history points at actual alias cell");emit(out,uint32_t(found-cellAddresses.begin()));emit(out,tag);}
  for(unsigned j=0;j<2;++j){checkProvider(facets[j][0],j?"owned filesystem B\n":"owned filesystem A\n");files[j]->verify();}
  auto* acquired=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(cellAddresses[7],0)));if(acquired){auto id=role(acquired);require(id==1||id==4,"acquired primary filesystem facet");checkProvider(acquired,id==4?"owned filesystem B\n":"owned filesystem A\n");}
#else
  emit(out,binder.depth());emit(out,uint32_t(binder.history().size()));for(const auto& cell:cells)emit(out,uint32_t(role(cell.value)));for(const auto& r:binder.history()){require(uintptr_t(r.cell)>UINT32_MAX,"native history real fullwidth cell pointer");emit(out,uint32_t(r.cell-cells.data()));emit(out,r.phase);}first.check("owned filesystem A\n");second.check("owned filesystem B\n");
  if(cells[7].value){auto* acquired=static_cast<FileContext::Facet*>(cells[7].value);require(acquired->index==0,"native acquired primary facet");acquired->owner->check(acquired->owner==&second?"owned filesystem B\n":"owned filesystem A\n");}
#endif
  emit(out,uint32_t(calls.size()));for(const auto& call:calls){emit(out,uint32_t(call.first));text(out,call.second);}calls.clear();guards();};snapshot();
 for(const auto& op:operations){
#ifndef _WIN64
  if(op.connect){std::vector<Factory> functions;for(auto id:op.factories)functions.push_back(id?&secondFactory:&firstFactory);reinterpret_cast<void(__cdecl*)(Factory*,int)>(0x10261cf0)(functions.data(),int(functions.size()));}else reinterpret_cast<void(__cdecl*)()>(0x10261d00)();
#else
  if(op.connect){std::vector<SourceInterfaceBindingsCandidate::Factory> functions;for(auto id:op.factories)functions.push_back([id](const std::string& name){calls.push_back({id,name});return contexts[id]->query(name);});binder.connect(functions);}else binder.disconnect();
#endif
  snapshot();}
#ifndef _WIN64
 require(rd<int32_t>(image.base,0x69422c)==0,"balanced real connection count");for(auto cell:cellAddresses)require(rd<uint32_t>(cell,0)==0,"all borrowed aliases cleared before provider retirement");auto expected=runtime.stop();wr<uint32_t>(expected.data(),0x694230,3);unsigned h=0;for(unsigned i=0;i<56;++i)if(std::find(exposed.begin(),exposed.end(),names[i])!=exposed.end()){wr<uint32_t>(expected.data(),0x693f80+h*8,uint32_t(uintptr_t(cellAddresses[i])));wr<int32_t>(expected.data(),0x693f84+h*8,profile?1:0);++h;}require(h==3&&std::memcmp(image.base,expected.data(),image.size)==0,"whole engine outside independently specified persistent history unchanged");image.verify();providers.verify();
#else
 require(binder.depth()==0&&binder.history().size()==3,"balanced native owner and retained history");for(auto& cell:cells)require(!cell.value,"native borrowed aliases released");
#endif
 require(liveCount()==0,"all selected guarded allocations retire");out.close();require(bool(out),"output closes");std::cout<<"{\"passed\":true,\"profile\":"<<profile<<",\"states\":"<<step<<"}\n";
 }catch(const std::exception& e){std::cerr<<"INTERFACE_BINDINGS_FAILED: "<<e.what()<<'\n';return 1;}}
