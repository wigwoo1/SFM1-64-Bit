#include "owner_symbol_hash_candidate.h"
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_event_debug_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#ifdef _WIN64
#include "source_event_definition_files_candidate.h"
#else
#include "source_event_schema_registry_candidate.h"
#endif
#include <cstdarg>
#include <functional>
#include <sstream>
#include <filesystem>
template<class T>T read(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string readText(std::istream& in){auto n=read<uint32_t>(in);require(n<1u<<20,"input extent");std::string s(n,char(0));require(bool(in.read(s.data(),n)),"input text");return s;}
void writeNode(std::ostream& out,const SourceMaterialPatchNodeCandidate& n){text(out,n.key);emit(out,n.kind);emit(out,n.bits);if(n.kind==1)text(out,n.text);emit(out,uint32_t(n.children.size()));for(const auto& c:n.children)writeNode(out,c);}
struct Operation {std::string filename,contents;bool exists;};
std::vector<std::string> filenameNames;std::vector<SourceEventSchemaDiagnosticCandidate> messages;
#ifndef _WIN64
constexpr uintptr_t managerAddress=0x106443c8;auto* const manager=reinterpret_cast<uint8_t*>(managerAddress);
unsigned exits=0;uint32_t retainedCount=0;uintptr_t retainedTree=0;std::array<uint8_t,0xa8> emptyManager{};std::array<uint8_t,0x4c> filenameManager{};
void managerRegistration(unsigned slot,CONTEXT& c){require(slot==0&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==0x10317540&&++exits==1,"actual manager cleanup registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void __fastcall forbiddenLock(void*,void*,uint32_t,uint32_t){throw std::runtime_error("unexpected contention");}
void __cdecl forbiddenMessage(const char*,...){throw std::runtime_error("unexpected diagnostic");}
void __cdecl message(const char* fmt,...){va_list args;va_start(args,fmt);SourceEventSchemaDiagnosticCandidate d{};
 if(uintptr_t(fmt)==0x10355518){d.kind=1;d.value=va_arg(args,const char*);d.field=va_arg(args,const char*);d.event=va_arg(args,const char*);}
 else if(uintptr_t(fmt)==0x10355560){d.kind=2;d.event=va_arg(args,const char*);require(va_arg(args,int)==512,"schema cap argument");}
 else throw std::runtime_error("unexpected message");va_end(args);messages.push_back(std::move(d));}
#include "event_file_schema_inspection_fixture.h"
std::array<uint32_t,256> hashTable;
uint32_t filenameHash(const std::string& s){return hashOwnerSymbolCandidate(s.c_str(),hashTable);}
void inspectFilenames(const Operation& current,std::vector<const void*>& allocations){
 const auto n=uint32_t(filenameNames.size()),tc=capacity(n,3),fc=capacity(n,16);auto* t=manager+0x2c;
 require(n>0&&rd<uint32_t>(t,0)==0&&rd<uint32_t>(t,8)==tc&&rd<uint32_t>(t,12)==0,"symbol allocator controls");
 auto* tree=ptr(rd<uint32_t>(t,4));claim(allocations,tree,size_t(tc)*12);
 require(rd<uint16_t>(t,18)==n&&rd<uint16_t>(t,20)==0xffff&&rd<uint16_t>(t,22)==n-1&&rd<uint32_t>(t,24)==uintptr_t(tree),"symbol count/free/last/cache");
 require(rd<uint8_t>(t,28)==0&&rd<uint8_t>(t,29)==0&&rd<uint16_t>(t,30)==filenameHash(current.filename)&&rd<uint32_t>(t,32)==uintptr_t(current.filename.c_str()),"case-sensitive hash and borrowed query");
 // Independent first-fit arena packing, including every unused poison byte.
 std::vector<std::vector<uint8_t>> expected;std::vector<uint32_t> used,tokens;
 for(const auto& s:filenameNames){auto bytes=(uint32_t(s.size())+4)&~1u;size_t arena=0;for(;arena<expected.size();++arena)if(expected[arena].size()-12-used[arena]>=bytes)break;
  if(arena==expected.size()){expected.emplace_back(std::max(size_t(2048),size_t(bytes)+12),uint8_t(0xa5));used.push_back(0);}
  tokens.push_back(uint32_t(arena)|(used[arena]<<16));auto& data=expected[arena];wr<uint16_t>(data.data(),8+used[arena],uint16_t(filenameHash(s)));std::memcpy(data.data()+10+used[arena],s.c_str(),s.size()+1);used[arena]+=bytes;
 }
 const auto ac=uint32_t(expected.size()),vc=((ac+7)/8)*8;auto* arenas=ptr(rd<uint32_t>(t,36));claim(allocations,arenas,size_t(vc)*4);
 require(rd<uint32_t>(t,40)==vc&&rd<uint32_t>(t,44)==8&&rd<uint32_t>(t,48)==ac&&rd<uint32_t>(t,52)==uintptr_t(arenas),"arena vector five controls");
 for(uint32_t a=0;a<vc;++a){auto raw=rd<uint32_t>(arenas,a*4);if(a>=ac){require(raw==0xa5a5a5a5,"arena pointer poison tail");continue;}auto& e=expected[a];wr<uint32_t>(e.data(),0,uint32_t(e.size()-12));wr<uint32_t>(e.data(),4,used[a]);auto* p=ptr(raw);claim(allocations,p,e.size());require(std::memcmp(p,e.data(),e.size())==0,"whole symbol arena contents including padding/tails");}
 std::vector<uint8_t> seen(n);using Key=std::pair<uint32_t,std::string>;std::function<unsigned(uint32_t,uint32_t,const Key*,const Key*)> walk;
 walk=[&](uint32_t id,uint32_t parent,const Key* low,const Key* high)->unsigned{if(id==0xffff)return 1;require(id<n&&!seen[id],"symbol tree unique reachable ID");seen[id]=1;auto* p=tree+id*12;require(rd<uint16_t>(p,4)==parent&&rd<uint32_t>(p,8)==tokens[id],"symbol tree parent/token identity");Key key{filenameHash(filenameNames[id]),filenameNames[id]};require((!low||*low<key)&&(!high||key<*high),"symbol hash/name tree order");auto l=rd<uint16_t>(p,0),r=rd<uint16_t>(p,2),color=rd<uint16_t>(p,6);require(color<=1,"symbol color");if(!color){require((l==0xffff||(l<n&&rd<uint16_t>(tree+l*12,6)==1))&&(r==0xffff||(r<n&&rd<uint16_t>(tree+r*12,6)==1)),"red symbol children black");}auto a=walk(l,id,low,&key),b=walk(r,id,&key,high);require(a==b,"symbol black height");return a+color;};
 auto root=rd<uint16_t>(t,16);require(root<n&&rd<uint16_t>(tree+root*12,6)==1,"black symbol root");walk(root,0xffff,nullptr,nullptr);for(auto v:seen)require(v==1,"all symbols reachable");for(size_t i=size_t(n)*12;i<size_t(tc)*12;++i)require(tree[i]==0xa5,"symbol tree poison tail");
 auto* files=ptr(rd<uint32_t>(manager,0x64));claim(allocations,files,size_t(fc)*2);require(rd<uint32_t>(manager,0x68)==fc&&rd<uint32_t>(manager,0x6c)==0&&rd<uint32_t>(manager,0x70)==n&&rd<uint32_t>(manager,0x74)==uintptr_t(files),"filename list five controls");for(uint32_t i=0;i<fc;++i)require(rd<uint16_t>(files,i*2)==(i<n?i:0xa5a5),"all filename list active IDs and tail");
 std::memcpy(filenameManager.data(),t,filenameManager.size());
}
struct IO {uint32_t handle=0,buffer=0,size=0,capacity=0,alignment=0,aligned=0,readCount=0,phase=0;};IO io;const Operation* operation=nullptr;void* fsObject=nullptr;uint32_t lastFilename=0x10336ba0;
void ioObservation(unsigned slot,CONTEXT& c){
 auto* frame=reinterpret_cast<void*>(uintptr_t(c.Ebp)-64);require(operation&&c.Edi==uintptr_t(fsObject)+4,"actual secondary filesystem receiver");
 if(slot==0){require(io.phase==0,"one real open per load");io.handle=c.Eax;require(bool(io.handle)==operation->exists,"real open success/missing");io.phase=io.handle?1:8;}
 else if(slot==1){if(c.Eip==0x10255389){require(io.phase==1&&rd<uint32_t>(frame,56)==io.handle,"alignment after open");io.size=rd<uint32_t>(frame,52);require(io.size==operation->contents.size(),"actual file size");io.aligned=(c.Eax&255)!=0;io.alignment=io.aligned?rd<uint32_t>(frame,60):0;c.Dr1=0x102553bb;PrivateX86BoundaryObserverFixture::active->entries[1]=0x102553bb;io.phase=2;}
  else{require(io.phase==2&&c.Eax,"real optimal buffer allocation");io.buffer=c.Eax;io.capacity=rd<uint32_t>(frame,60);auto wanted=io.size+2;if(io.aligned){require(io.alignment&&(io.alignment&(io.alignment-1))==0,"alignment power of two");wanted=(wanted+io.alignment-1)&~(io.alignment-1);}require(io.capacity==wanted,"exact optimal buffer capacity");c.Dr1=0x10255389;PrivateX86BoundaryObserverFixture::active->entries[1]=0x10255389;io.phase=3;}}
 else if(slot==2){require(io.phase==3&&c.Esi==io.buffer,"actual buffer passed to ReadEx");io.readCount=c.Eax;require(io.readCount==io.size&&std::memcmp(reinterpret_cast<void*>(io.buffer),operation->contents.data(),io.size)==0,"actual complete file read bytes");io.phase=4;}
 else{auto* f=PrivateX86BoundaryObserverFixture::active;if(c.Eip==0x102553eb){require(io.phase==4&&rd<uint32_t>(frame,56)==io.handle&&rd<uint8_t>(frame,75)==uint8_t(io.readCount!=0),"actual handle closed before parser");io.phase=5;c.Dr3=0x10255459;f->entries[3]=0x10255459;}
  else if(c.Eip==0x10255459){require(io.phase==5&&c.Esi==io.buffer,"same buffer reaches actual filesystem free");if(io.size)require(rd<uint16_t>(reinterpret_cast<void*>(io.buffer),io.size)==0,"two appended terminators");io.phase=6;c.Dr3=0x10255468;f->entries[3]=0x10255468;}
  else{require(io.phase==6,"actual optimal buffer release returned");io.phase=7;c.Dr3=0x102553eb;f->entries[3]=0x102553eb;}}
 c.EFlags|=0x10000;
}
#else
struct Guarded {std::array<uint64_t,4> before;SourceEventDefinitionFilesCandidate value;std::array<uint64_t,4> after;};
std::string registry(const SourceEventSchemaRegistryCandidate& s){std::ostringstream out(std::ios::binary);emit(out,uint32_t(s.descriptors.size()));for(const auto& d:s.descriptors){text(out,d.name);emit(out,uint32_t(d.local));emit(out,uint32_t(d.reliable));writeNode(out,d.fields);}return out.str();}
#endif
void writeMessages(std::ostream& out){emit(out,uint32_t(messages.size()));for(const auto& d:messages){emit(out,d.kind);text(out,d.value);text(out,d.field);text(out,d.event);}}
struct Files {std::filesystem::path root;bool read(const std::string& name,std::string& bytes){std::ifstream in(root/name,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();}};
int main(int argc,char** argv){try{require(argc==6,"engine/providers/input/output/disposable-files-root");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);Files files{std::filesystem::absolute(argv[5]).lexically_normal()};require(files.root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated D test directory");std::filesystem::create_directories(files.root);std::ifstream in(argv[3],std::ios::binary);require(bool(in),"input");auto count=read<uint32_t>(in);require(count&&count<128,"operation extent");std::vector<Operation> ops;for(unsigned i=0;i<count;++i){Operation op;op.filename=readText(in);op.exists=read<uint32_t>(in)!=0;op.contents=readText(in);require(!op.filename.empty()&&op.filename.find(".. ")==std::string::npos&&op.filename.find(':')==std::string::npos&&op.filename.find("..") ==std::string::npos&&op.filename[0]!='/'&&op.filename[0]!='\\',"safe relative filename");ops.push_back(std::move(op));}require(in.peek()==std::char_traits<char>::eof(),"input tail");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");emit(out,count);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);NativeMaterialFileSystemFixture filesystem(argv[2]);filesystem.add(files.root.string(),"GAME",0);fsObject=filesystem.object;wr<uint32_t>(image.base,0x643f20,uint32_t(uintptr_t(fsObject)));kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(image.base,0x31a4c0,uint32_t(uintptr_t(&forbiddenLock)));wr<uint32_t>(image.base,0x31a4d4,uint32_t(uintptr_t(&message)));wr<uint32_t>(image.base,0x31a4e4,uint32_t(uintptr_t(&forbiddenMessage)));wr<uint32_t>(image.base,0x31a4dc,uint32_t(uintptr_t(&forbiddenMessage)));EngineCRTReferenceFixture runtime(image);{PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},managerRegistration};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030d430)();observer.configure(false);}require(exits==1,"actual manager initialized");wr<uint32_t>(emptyManager.data(),0,0x103555ac);wr<uint32_t>(emptyManager.data(),0x3c,0xffff);wr<uint32_t>(emptyManager.data(),0x40,UINT32_MAX);auto initialSymbol=rd<uint32_t>(manager,0x44);require(initialSymbol&&!live(ptr(initialSymbol))&&block(ptr(initialSymbol)).size==192,"retired initial symbol cache");wr<uint32_t>(emptyManager.data(),0x44,initialSymbol);wr<uint32_t>(emptyManager.data(),0x58,8);wr<uint32_t>(emptyManager.data(),0x78,0x1000ce30);for(size_t a:{0x88u,0x90u,0x94u})wr<uint32_t>(emptyManager.data(),a,UINT32_MAX);emptyManager[0xa4]=1;std::memcpy(filenameManager.data(),emptyManager.data()+0x2c,filenameManager.size());checkManager(0);EngineEventDebugReferenceFixture debug(image,runtime);debug.construct(0);debug.construct(1);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(reinterpret_cast<void*>(0x106b82b0),quote.data(),quote.size())==0,"genuine quote converter");std::memcpy(hashTable.data(),reinterpret_cast<void*>(0x104129b0),sizeof(hashTable));for(auto v:hashTable)require(v<=255,"hash table byte values");std::ofstream states(std::string(argv[4])+".states",std::ios::binary),observations(std::string(argv[4])+".observations",std::ios::binary);unsigned parsed=0;uint32_t lastSymbolTree=0;
#else
 auto guarded=std::make_unique<Guarded>();guarded->before.fill(0xf1e2d3c4b5a69788ull);guarded->after.fill(0xf1e2d3c4b5a69788ull);auto& state=guarded->value;require(uintptr_t(&state)>UINT32_MAX,"owned native64 manager above4GiB");
#endif
 for(unsigned i=0;i<count;++i){auto& op=ops[i];auto path=(files.root/op.filename).lexically_normal();require(path.generic_string().rfind(files.root.generic_string()+"/",0)==0,"resolved disposable path containment");if(op.exists){std::filesystem::create_directories(path.parent_path());std::ofstream temp(path,std::ios::binary);temp.write(op.contents.data(),op.contents.size());temp.close();require(bool(temp),"disposable fixture write");}else require(!std::filesystem::exists(path),"missing fixture really absent");messages.clear();uint32_t result;
#ifndef _WIN64
 io={};operation=&op;{PrivateX86BoundaryObserverFixture observer{{0x10255345,0x10255389,0x102553d8,0x102553eb},ioObservation};observer.configure(true);auto entry=rd<uint32_t>(ptr(rd<uint32_t>(manager,0)),4);require(entry==0x101754c0,"actual public loader vtable entry");result=reinterpret_cast<uint32_t(__thiscall*)(void*,const char*)>(entry)(manager,op.filename.c_str());observer.configure(false);}require(io.phase==(op.exists?7u:8u),"file lifecycle completed");if(op.exists)lastFilename=uint32_t(uintptr_t(op.filename.c_str()));require(rd<uint32_t>(image.base,0x4124e8)==lastFilename,"exact retained borrowed filename global");for(auto value:{uint32_t(i),io.size,io.aligned,io.alignment,io.capacity,io.readCount,io.phase})emit(observations,value);
 if(std::find(filenameNames.begin(),filenameNames.end(),op.filename)==filenameNames.end())filenameNames.push_back(op.filename);std::vector<const void*> all;inspectFilenames(op,all);lastSymbolTree=rd<uint32_t>(manager,0x44);retainedCount=std::max(retainedCount,rd<uint32_t>(manager,0x10));retainedTree=rd<uint32_t>(manager,0x7c);auto snapshot=registry(all);require(all.size()+3==liveCount(),"exclusive schemas/symbols/file-list/CRT/debug ownership after temporary tree deletion");debug.check(0);debug.check(1);require(rd<uint32_t>(image.base,0x6af7d8)==0&&rd<uint32_t>(image.base,0x6af7dc)==0&&rd<uint32_t>(image.base,0x412600)==((parsed||(op.exists&&!op.contents.empty()))?0x1031c308u:0x1031e118u)&&rd<uint32_t>(image.base,0x412604)==0&&rd<uint32_t>(image.base,0x412608)==0,"parser state cleanup");
 if(op.exists&&!op.contents.empty()){emit(states,parsed++);states.write(reinterpret_cast<char*>(0x106a77c8),32768);emit(states,uint32_t(0));for(unsigned j=0;j<64;++j){auto id=rd<uint32_t>(image.base,0x412500+j*4);emit(states,uint32_t(id==UINT32_MAX?0:id==0?1:2));if(id!=UINT32_MAX&&id!=0)text(states,csName(&kvProxy,nullptr,id));}emit(states,uint32_t(*runtime.errorSlot()));}
#else
 result=state.load(op.filename,files);filenameNames=state.filenames;messages=std::move(state.schemas.diagnostics);state.schemas.diagnostics.clear();auto snapshot=registry(state.schemas);for(auto v:guarded->before)require(v==0xf1e2d3c4b5a69788ull,"owned prefix guard");for(auto v:guarded->after)require(v==0xf1e2d3c4b5a69788ull,"owned suffix guard");
#endif
 std::string disk;if(op.exists)require(files.read(op.filename,disk)&&disk==op.contents,"input file byte unchanged after load");else require(!files.read(op.filename,disk),"missing input remains missing");emit(out,i);emit(out,result);emit(out,uint32_t(filenameNames.size()));for(const auto& n:filenameNames)text(out,n);writeMessages(out);out.write(snapshot.data(),snapshot.size());guards();}
#ifndef _WIN64
 // Save exact validated cache identities before genuine reset/destruction.
 auto finalManager=emptyManager;wr<uint32_t>(finalManager.data(),0,0x1033e76c);wr<uint32_t>(finalManager.data(),0x44,lastSymbolTree);wr<uint16_t>(finalManager.data(),0x4a,uint16_t(filenameHash(ops.back().filename)));wr<uint32_t>(finalManager.data(),0x4c,uint32_t(uintptr_t(ops.back().filename.c_str())));wr<uint32_t>(finalManager.data(),0x98,uint32_t(retainedTree));reinterpret_cast<void(__cdecl*)()>(0x10317540)();require(liveCount()==3,"only debug strings/CRT after manager destruction");require(std::memcmp(manager,finalManager.data(),finalManager.size())==0,"entire retired manager bytes and opaque caches");debug.retire(1);debug.retire(0);auto expected=runtime.stop();std::memcpy(expected.data()+0x6443c8,finalManager.data(),finalManager.size());for(size_t at=0x42c64c;at<=0x42c65c;at+=4)wr<uint32_t>(expected.data(),at,at<0x42c658?UINT32_MAX:1u);for(size_t at:{0x6b8becu,0x6b8bf0u,0x6b8bf4u})wr<uint32_t>(expected.data(),at,at==0x6b8bec?UINT32_MAX:at==0x6b8bf0?0x1ffffu:1u);debug.applyFinal(expected);std::memcpy(expected.data()+0x6b82b0,quote.data(),quote.size());std::memcpy(expected.data()+0x6a77c8,image.base+0x6a77c8,32768);std::memcpy(expected.data()+0x412500,image.base+0x412500,256);wr<uint32_t>(expected.data(),0x412600,0x1031c308);wr<uint32_t>(expected.data(),0x4124e8,lastFilename);require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated whole engine state unchanged");image.verify();providers.verify();filesystem.verify();states.close();observations.close();require(bool(states)&&bool(observations),"parser/IO streams closed");
#else
 state.reset();require(state.filenames.empty()&&state.schemas.descriptors.empty(),"owned coordinated file/schema reset");guarded.reset();require(liveCount()==0,"owned retained allocator balanced");
#endif
 guards();out.close();require(bool(out),"output closed");std::cout<<"{\"cases\":"<<count<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
