// TEST ONLY actual plain-file loader -> genuine caller KeyValues -> rule owner.
#include "pure_whitelist_files_test_fixture.h"
#ifdef _WIN64
#include "source_pure_whitelist_files_candidate.h"
#endif
#include "event_schema_reference_inspection_fixture.h"
struct Operation {std::string filename,contents;bool exists=true;std::string pathId;};
#include "event_file_io_observation_fixture.h"
struct FileProfile {std::vector<Operation> operations;std::vector<std::string> queries;};
std::string fileText(std::istream& in){auto n=input<uint32_t>(in);require(n<65536,"plain file bound");std::string value(n,char(0));require(bool(in.read(value.data(),n)),"plain file bytes");return value;}
std::vector<FileProfile> fileProfiles(std::istream& in){auto n=input<uint32_t>(in);require(n==3,"three file ordering profiles");std::vector<FileProfile> result;for(unsigned i=0;i<n;++i){FileProfile profile;auto count=input<uint32_t>(in);require(count==8,"eight populated/missing/empty file operations");while(count--){Operation op;op.filename=inputText(in);op.contents=fileText(in);op.exists=input<uint32_t>(in)!=0;op.pathId=inputText(in);require(op.pathId.empty()||op.pathId=="game","actual game path ID or null");profile.operations.push_back(std::move(op));}count=input<uint32_t>(in);require(count>100&&count<1000,"populated lookup list");while(count--)profile.queries.push_back(inputText(in));result.push_back(std::move(profile));}require(in.peek()==std::char_traits<char>::eof(),"complete fixture extent");return result;}
void writeTree(std::ostream& out,const SourceMaterialPatchNodeCandidate& node){text(out,node.key);emit(out,node.kind);if(node.kind==1)text(out,node.text);else if(node.kind==2||node.kind==3)emit(out,node.bits);else if(node.kind==7)emit(out,node.pointer);emit(out,uint32_t(node.children.size()));for(const auto& child:node.children)writeTree(out,child);}
std::string treeBytes(const SourceMaterialPatchNodeCandidate& node){std::ostringstream out(std::ios::binary);writeTree(out,node);return out.str();}
#ifndef _WIN64
void __fastcall forbiddenLock(void*,void*,uint32_t,uint32_t){throw std::runtime_error("unexpected original parser contention");}
std::array<uint8_t,32768> parserTokens{};std::array<uint8_t,256> parserContext{};unsigned parsed=0;
void parserState(std::ostream& out,NativePrivateWorldImageFixture& image,EngineCRTReferenceFixture& runtime){
 require(rd<uint32_t>(image.base,0x6af7d8)==0&&rd<uint32_t>(image.base,0x6af7dc)==0&&rd<uint32_t>(image.base,0x412600)==0x1031c308&&rd<uint32_t>(image.base,0x412604)==0&&rd<uint32_t>(image.base,0x412608)==0,"actual file parser unlocked/diagnostic context retired");
 emit(out,parsed++);out.write(reinterpret_cast<char*>(0x106a77c8),32768);emit(out,uint32_t(0));for(unsigned slot=0;slot<64;++slot){auto id=rd<uint32_t>(image.base,0x412500+slot*4);emit(out,id==UINT32_MAX?0u:id==0?1u:2u);if(id!=UINT32_MAX&&id!=0)text(out,csName(&kvProxy,nullptr,id));}emit(out,uint32_t(*runtime.errorSlot()));std::memcpy(parserTokens.data(),image.base+0x6a77c8,parserTokens.size());std::memcpy(parserContext.data(),image.base+0x412500,parserContext.size());
}
void unchangedParser(NativePrivateWorldImageFixture& image){require(std::memcmp(parserTokens.data(),image.base+0x6a77c8,parserTokens.size())==0&&std::memcmp(parserContext.data(),image.base+0x412500,parserContext.size())==0,"non-parsing operations/retirement preserve last independently exported parser state");}
#else
struct Reader {
 Files& files;
 bool read(const std::string& filename,const char* pathId,std::string& bytes){
  require(!pathId||fold(pathId)=="game","bounded actual path-ID read");auto relative=std::filesystem::path(filename);require(!relative.is_absolute()&&!relative.has_root_name()&&filename.find(".. ")==std::string::npos&&filename.find("..") ==std::string::npos,"disposable relative file only");std::ifstream in(files.root/relative,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();
 }
};
#endif
int main(int argc,char** argv){try{require(argc==6,"engine/providers/input/output/disposable files");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream inputFile(argv[3],std::ios::binary);require(bool(inputFile),"authored file fixture");auto cases=fileProfiles(inputFile);auto disk=std::filesystem::absolute(argv[5]).lexically_normal();require(disk.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated private file root");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);NativeMaterialFileSystemFixture files(argv[2]);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(image.base,0x31a4c0,uint32_t(uintptr_t(&forbiddenLock)));wr<uint32_t>(image.base,0x31a4d4,uint32_t(uintptr_t(&fatal)));wr<uint32_t>(image.base,0x31a4e4,uint32_t(uintptr_t(&warning)));wr<uint32_t>(image.base,0x31a4dc,uint32_t(uintptr_t(&fatal)));EngineCRTReferenceFixture runtime(image);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(image.base+0x6b82b0,quote.data(),quote.size())==0,"genuine complete quote-converter construction");std::ofstream states(std::string(argv[4])+".parser-states",std::ios::binary),observations(std::string(argv[4])+".io",std::ios::binary);require(bool(states)&&bool(observations),"private observation streams");
#else
 Files files{disk};
#endif
 for(unsigned profile=0;profile<cases.size();++profile){auto root=disk/("profile"+std::to_string(profile));
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(files.table[12])(files.object);files.add(root.string(),"GAME",0);fsObject=files.object;createOriginal(files.object);auto caller=make("");
#else
 files.root=root;nativeOwner=new(allocate(sizeof(Owner)))Owner(memory,files);SourceMaterialPatchNodeCandidate caller;Reader reader{nativeOwner->borrowedFilesystem()};require(uintptr_t(&caller)>UINT32_MAX&&uintptr_t(&reader)>UINT32_MAX,"native caller input/read context full-width");
#endif
 checkBorrowed(files,root);
 for(unsigned step=0;step<cases[profile].operations.size();++step){const auto& op=cases[profile].operations[step];warnings.clear();bool loaded=false;
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x10253a20)(caller);require(!child(caller)&&!peer(caller)&&rd<uint8_t>(caller,16)==0,"actual reused caller root cleared without replacing rule owner");
 auto beforeLoad=selectedBytes();io={};operation=&op;{PrivateX86BoundaryObserverFixture observer{{0x10255345,0x10255389,0x102553d8,0x102553eb},ioObservation};observer.configure(true);loaded=reinterpret_cast<bool(__thiscall*)(void*,void*,const char*,const char*,bool)>(0x10255320)(caller,static_cast<uint8_t*>(files.object)+4,op.filename.c_str(),op.pathId.empty()?nullptr:op.pathId.c_str(),false);observer.configure(false);}
 require(io.phase==(op.exists?7u:8u),"actual complete file handle/buffer lifecycle");if(op.exists)lastFilename=uint32_t(uintptr_t(op.filename.c_str()));require(rd<uint32_t>(image.base,0x4124e8)==lastFilename,"actual retained borrowed filename");for(auto value:{profile,step,io.size,io.aligned,io.alignment,io.capacity,io.readCount,io.phase})emit(observations,value);
 std::vector<const void*> inputAllocations;auto parsedRoot=extract(caller,inputAllocations);auto before=treeBytes(parsedRoot);SelectedBytes callerBefore;for(auto p:inputAllocations)callerBefore.push_back({p,std::vector<uint8_t>(static_cast<const uint8_t*>(p),static_cast<const uint8_t*>(p)+block(const_cast<void*>(p)).size)});
 if(loaded){reinterpret_cast<bool(__thiscall*)(void*,void*)>(0x101b36b0)(originalOwner,caller);parserState(states,image,runtime);}else{unchanged(beforeLoad);unchangedParser(image);}
 for(const auto& item:callerBefore)require(live(item.first)&&std::memcmp(item.first,item.second.data(),item.second.size())==0,"rule parser preserves actual file-loaded caller bytes");std::vector<const void*> afterAllocations;auto tree=extract(caller,afterAllocations);require(before==treeBytes(tree)&&inputAllocations==afterAllocations,"file-loaded KeyValues tree remains caller-owned");auto rows=fileOriginalRows(inputAllocations.size());auto sequence=uint32_t(rd<uint16_t>(originalOwner,0));auto mode=uint32_t(rd<uint8_t>(originalOwner,136));
#else
 sourcePureWhitelistClearFileInputCandidate(caller);auto beforeLoad=selectedBytes();loaded=sourcePureWhitelistReadFileCandidate(reader,op.filename,op.pathId.empty()?nullptr:op.pathId.c_str(),caller);auto before=treeBytes(caller);if(loaded){auto diagnostics=[](const std::string& s){warnings.push_back(s);};nativeOwner->parse(caller,diagnostics);}else unchanged(beforeLoad);require(before==treeBytes(caller),"native rule parse preserves caller file tree");const auto& tree=caller;auto rows=nativeRows();auto sequence=uint32_t(nativeOwner->nextSequence());auto mode=uint32_t(nativeOwner->allFilesMode());
#endif
 emit(out,profile);emit(out,step);emit(out,uint32_t(loaded));writeTree(out,tree);emit(out,sequence);emit(out,mode);emit(out,uint32_t(rows.size()));for(const auto& row:rows){emit(out,row.category);text(out,row.key);emit(out,row.sequence);emit(out,row.disk);emit(out,row.crc);}emit(out,uint32_t(cases[profile].queries.size()));auto beforeQueries=selectedBytes();for(const auto& query:cases[profile].queries){const auto originalQuery=query;const void* result=nullptr;
#ifndef _WIN64
 result=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101b3390)(originalOwner,query.c_str());
#else
 result=nativeOwner->lookupRelative(query);
#endif
 require(query==originalQuery,"query caller path unchanged");auto found=std::find_if(rows.begin(),rows.end(),[&](const Row& row){return row.identity==result;});require(!result||found!=rows.end(),"lookup returns live actual rule");emit(out,uint32_t(result!=nullptr));emit(out,result?found->sequence:0u);emit(out,result?found->disk:0u);emit(out,result?found->crc:0u);
 }unchanged(beforeQueries);emit(out,uint32_t(warnings.size()));for(const auto& message:warnings)text(out,message);guards();auto filename=root/op.filename;if(op.exists){std::ifstream file(filename,std::ios::binary);std::string bytes(std::istreambuf_iterator<char>(file),{});require(bytes==op.contents,"disposable input bytes unchanged after complete file/rule operations");}else require(!std::filesystem::exists(filename),"missing input remains absent");
 }
#ifndef _WIN64
 dispose(caller);fileOriginalRows(0);reinterpret_cast<void(__thiscall*)(void*)>(0x101b35c0)(originalOwner);originalOwner=nullptr;require(liveCount()==1,"actual caller/rules cleanup leaves only real CRT");unchangedParser(image);
#else
 sourcePureWhitelistClearFileInputCandidate(caller);nativeRows();nativeOwner->~Owner();release(nativeOwner);nativeOwner=nullptr;require(liveCount()==0,"native populated file/rule owners retired");
#endif
 checkBorrowed(files,root);
 }
#ifndef _WIN64
 unchangedParser(image);auto expected=runtime.stop();std::memcpy(expected.data()+0x6b82b0,quote.data(),quote.size());std::memcpy(expected.data()+0x6a77c8,parserTokens.data(),parserTokens.size());std::memcpy(expected.data()+0x412500,parserContext.data(),parserContext.size());wr<uint32_t>(expected.data(),0x412600,0x1031c308);wr<uint32_t>(expected.data(),0x4124e8,lastFilename);for(size_t i=0;i<5;++i)wr<uint32_t>(expected.data(),0x667cbc+i*4,i<3?UINT32_MAX:1u);unchangedParser(image);if(std::memcmp(image.base,expected.data(),image.size)!=0){std::ofstream diff(std::string(argv[4])+".image-differences.local.txt");for(size_t at=0;at<image.size;++at)if(image.base[at]!=expected[at])diff<<std::hex<<uintptr_t(image.base+at)<<" expected="<<unsigned(expected[at])<<" actual="<<unsigned(image.base[at])<<'\n';}require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine image outside composed CRT/quote/independently verified parser/NIL/borrowed filename unchanged");image.verify();providers.verify();files.verify();states.close();observations.close();require(bool(states)&&bool(observations),"observation streams close");
#endif
 guards();require(liveCount()==0,"all selected storage balanced");out.close();require(bool(out),"semantic wire closes");std::cout<<"{\"passed\":true,\"profiles\":3,\"files\":24,\"states\":24}\n";
 }catch(const std::exception& e){std::cerr<<"PURE_FILES_FAILED: "<<e.what()<<'\n';return 1;}}
