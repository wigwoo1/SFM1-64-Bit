// TEST ONLY populated whitelist ownership, modifiers and relative rule lookup.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#include "source_pure_whitelist_rules_candidate.h"
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <sstream>

std::vector<std::string> warnings;
std::string fold(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
template<class T>T input(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"fixture scalar");return v;}
std::string inputText(std::istream& in){auto n=input<uint32_t>(in);require(n<4096,"fixture text bound");std::string s(n,char(0));require(bool(in.read(s.data(),n)),"fixture text");return s;}
struct Row {std::string key;uint32_t category=0,sequence=0,disk=0,crc=0;const void* identity=nullptr;};
using SelectedBytes=std::vector<std::pair<const void*,std::vector<uint8_t>>>;
SelectedBytes selectedBytes(){SelectedBytes result;for(const auto& b:blocks)if(b.live)result.push_back({b.bytes.get()+32,std::vector<uint8_t>(b.bytes.get()+32,b.bytes.get()+32+b.size)});return result;}
void unchanged(const SelectedBytes& before){require(before.size()==liveCount(),"read-only lookup preserves allocation count");for(const auto& item:before)require(live(item.first)&&std::memcmp(item.first,item.second.data(),item.second.size())==0,"read-only lookup preserves every selected live allocation byte");}
struct Profile {std::array<SourceMaterialPatchNodeCandidate,3> batches;std::vector<std::string> queries;};
std::vector<Profile> profiles(std::istream& in){std::vector<Profile> out;auto n=input<uint32_t>(in);require(n==3,"three independent ordering/lifetime profiles");for(unsigned i=0;i<n;++i){Profile p;for(auto& root:p.batches){root.key="whitelist";auto count=input<uint32_t>(in);require(count<=200,"bounded populated batch");for(unsigned j=0;j<count;++j){SourceMaterialPatchNodeCandidate node;node.key=inputText(in);node.text=inputText(in);node.kind=input<uint32_t>(in);require(node.kind<=1,"string or skipped block fixture");root.children.push_back(node);}}auto count=input<uint32_t>(in);require(count>100&&count<1000,"populated queries");while(count--)p.queries.push_back(inputText(in));out.push_back(p);}require(in.peek()==std::char_traits<char>::eof(),"fixture exact extent");return out;}
#ifndef _WIN64
void __cdecl warning(const char* format,...){char b[4096];va_list args;va_start(args,format);auto n=vsnprintf(b,sizeof(b),format,args);va_end(args);require(n>=0&&size_t(n)<sizeof(b),"complete bounded diagnostic");warnings.emplace_back(b);}
void __cdecl fatal(const char*,...){throw std::runtime_error("unexpected original fatal diagnostic");}
void* pointer(uint32_t value){return reinterpret_cast<void*>(uintptr_t(value));}
void* originalOwner=nullptr;std::array<uint8_t,140> originalFresh{};
void checkBorrowed(NativeMaterialFileSystemFixture& fs,const std::filesystem::path& root){auto value=(root/"alive.txt").string();char relative[260]{};auto ok=reinterpret_cast<bool(__thiscall*)(void*,const char*,char*,int)>(fs.table[0x94/4])(fs.object,value.c_str(),relative,260);require(ok&&std::string(relative)=="alive.txt","actual borrowed filesystem still resolves its real search root");fs.verify();}
void createOriginal(void* files){originalOwner=reinterpret_cast<void*(__cdecl*)(void*)>(0x101b3570)(files);require(originalOwner&&live(originalOwner)&&block(originalOwner).size==140,"genuine allocated whitelist owner");originalFresh.fill(0xa5);wr<uint16_t>(originalFresh.data(),0,0);wr<uint32_t>(originalFresh.data(),4,1);for(size_t base:{8u,44u,80u}){for(size_t j=0;j<36;j+=4)wr<uint32_t>(originalFresh.data(),base+j,0);wr<uint32_t>(originalFresh.data(),base,0x1000ce30);for(size_t j:{16u,24u,28u})wr<uint32_t>(originalFresh.data(),base+j,UINT32_MAX);}wr<uint32_t>(originalFresh.data(),116,uint32_t(uintptr_t(files)));wr<uint32_t>(originalFresh.data(),120,0x1035e698);wr<uint32_t>(originalFresh.data(),124,uint32_t(uintptr_t(originalOwner)));wr<uint32_t>(originalFresh.data(),128,0x1035e6a4);wr<uint32_t>(originalFresh.data(),132,uint32_t(uintptr_t(originalOwner)));originalFresh[136]=0;require(std::memcmp(originalOwner,originalFresh.data(),140)==0,"every genuine constructor/factory byte independently predicted including poison padding");}
void parseOriginal(const SourceMaterialPatchNodeCandidate& source){auto root=make("whitelist");for(const auto& row:source.children){auto node=make(row.key.c_str());append(root,node);if(row.kind==1)reinterpret_cast<void(__thiscall*)(void*,const char*,const char*)>(0x102536e0)(node,nullptr,row.text.c_str());else{auto leaf=make("ignored_nested_value");append(node,leaf);reinterpret_cast<void(__thiscall*)(void*,const char*,const char*)>(0x102536e0)(leaf,nullptr,"allow_from_disk");}}
 std::vector<std::pair<void*,std::vector<uint8_t>>> borrowed;std::function<void(Node)> capture=[&](Node p){require(live(p)&&block(p).size==36,"actual caller KeyValues node");borrowed.push_back({p,std::vector<uint8_t>(static_cast<uint8_t*>(p),static_cast<uint8_t*>(p)+36)});if(auto q=pointer(rd<uint32_t>(p,4))){require(live(q),"actual caller narrow payload");borrowed.push_back({q,std::vector<uint8_t>(static_cast<uint8_t*>(q),static_cast<uint8_t*>(q)+block(q).size)});}for(auto c=child(p);c;c=peer(c))capture(c);};capture(root);
 require(reinterpret_cast<bool(__thiscall*)(void*,void*)>(0x101b36b0)(originalOwner,root),"whole actual populated rules parser");for(const auto& item:borrowed)require(live(item.first)&&std::memcmp(item.first,item.second.data(),item.second.size())==0,"parser preserves every caller KeyValues/payload byte");dispose(root);for(const auto& item:borrowed)require(!live(item.first),"caller KeyValues retired while rules remain owned");}
std::vector<Row> originalRows(){auto a=static_cast<uint8_t*>(originalOwner);for(size_t at=0;at<140;++at)if(!(at<2||(at>=8&&at<116)||at==136))require(a[at]==originalFresh[at],"all non-tree/sequence/mode owner bytes preserved");std::vector<Row> result;std::vector<const void*> owners{originalOwner};
 for(unsigned category=0;category<3;++category){auto* tree=a+8+category*36;auto* backing=pointer(rd<uint32_t>(tree,4));auto capacity=rd<uint32_t>(tree,8),count=rd<uint32_t>(tree,20);require(rd<uint32_t>(tree,0)==0x1000ce30&&rd<uint32_t>(tree,12)==0&&rd<uint32_t>(tree,32)==uintptr_t(backing),"genuine tree comparator/growth/backing alias");require(count<=capacity&&capacity<1024,"actual tree extent");if(backing){require(live(backing)&&block(backing).size==capacity*24,"real owned tree allocation");owners.push_back(backing);}else require(capacity==0&&count==0,"empty unallocated tree");std::vector<uint32_t> seen;std::string previous;
  auto index=reinterpret_cast<uint32_t(__thiscall*)(void*)>(0x101b2540)(tree);while(index!=UINT32_MAX){require(index<capacity&&std::find(seen.begin(),seen.end(),index)==seen.end(),"acyclic genuine in-order nodes");seen.push_back(index);auto* node=static_cast<uint8_t*>(backing)+index*24;for(size_t j:{0u,4u,8u})require(rd<uint32_t>(node,j)==UINT32_MAX||rd<uint32_t>(node,j)<capacity,"tree links in actual allocation");require(rd<uint32_t>(node,12)<=1,"actual node color");auto* key=static_cast<char*>(pointer(rd<uint32_t>(node,16)));auto* rule=pointer(rd<uint32_t>(node,20));require(key&&live(key)&&rule&&live(rule)&&block(rule).size==4,"actual copied key/4-byte rule ownership");auto length=block(key).size;require(length>0&&length<=260&&key[length-1]==0&&std::memchr(key,0,length)==key+length-1,"exact terminated owned rule key");Row row{std::string(key),category,rd<uint16_t>(rule,2),rd<uint8_t>(rule,0),rd<uint8_t>(rule,1),rule};require(row.disk<=1&&row.crc<=1&&(seen.size()==1||previous<fold(row.key)),"strict genuine tree ordering/boolean rule");previous=fold(row.key);result.push_back(row);owners.push_back(key);owners.push_back(rule);index=reinterpret_cast<uint32_t(__thiscall*)(void*,uint32_t)>(0x101b25e0)(tree,index);}
  require(seen.size()==count&&(count||rd<uint32_t>(tree,16)==UINT32_MAX),"entire actual tree count/root");
 }
 std::sort(owners.begin(),owners.end(),std::less<const void*>());require(std::adjacent_find(owners.begin(),owners.end())==owners.end()&&owners.size()+1==liveCount(),"exclusive complete selected owner/tree/key/rule plus CRT allocation accounting");return result;
}
#else
struct Memory {void* allocate(size_t n){return ::allocate(n);}void release(void* p){::release(p);}};
struct Files {std::filesystem::path root;};
using Owner=SourcePureWhitelistRulesCandidate<Memory,Files>;Owner* nativeOwner=nullptr;Memory memory;
void checkBorrowed(Files& files,const std::filesystem::path& root){require(files.root==root&&uintptr_t(&files)>UINT32_MAX,"native borrowed filesystem identity");std::ifstream in(files.root/"alive.txt",std::ios::binary);std::string s(std::istreambuf_iterator<char>(in),{});require(s=="borrowed filesystem alive\n","native filesystem still reads actual caller resource");}
std::vector<Row> nativeRows(){std::vector<Row> rows;require(uintptr_t(nativeOwner)>UINT32_MAX,"actual native owner above4GiB");for(auto* r:nativeOwner->records()){require(uintptr_t(r)>UINT32_MAX&&uintptr_t(r->key)>UINT32_MAX&&live(r)&&live(r->key)&&block(r).size==sizeof(Owner::Rule)&&block(r->key).size==std::strlen(r->key)+1,"native full-width owned record/key");rows.push_back({r->key,r->category,r->sequence,uint32_t(r->disk),uint32_t(r->crc),r});}std::sort(rows.begin(),rows.end(),[](const Row& a,const Row& b){return a.category<b.category||(a.category==b.category&&fold(a.key)<fold(b.key));});require(liveCount()==1+rows.size()*2,"native exact owner/record/key allocation accounting");return rows;}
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
   rows=originalRows();sequence=rd<uint16_t>(originalOwner,0);mode=rd<uint8_t>(originalOwner,136);
#else
   rows=nativeRows();sequence=nativeOwner->nextSequence();mode=nativeOwner->allFilesMode();
#endif
  }emit(out,sequence);emit(out,mode);emit(out,uint32_t(rows.size()));for(const auto& r:rows){emit(out,r.category);text(out,r.key);emit(out,r.sequence);emit(out,r.disk);emit(out,r.crc);}emit(out,phase==6?0u:uint32_t(cases[profile].queries.size()));auto beforeQueries=selectedBytes();if(phase!=6)for(const auto& query:cases[profile].queries){const auto borrowedQuery=query;const void* result=nullptr;
#ifndef _WIN64
   result=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101b3390)(originalOwner,query.c_str());
#else
   result=nativeOwner->lookupRelative(query);
#endif
   require(query==borrowedQuery,"lookup preserves caller path bytes");auto found=std::find_if(rows.begin(),rows.end(),[&](const Row& r){return r.identity==result;});require(!result||found!=rows.end(),"lookup returns actual owned rule identity");emit(out,uint32_t(result!=nullptr));emit(out,result?found->sequence:0u);emit(out,result?found->disk:0u);emit(out,result?found->crc:0u);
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
