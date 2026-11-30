#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#include "source_event_schema_registry_candidate.h"
#ifdef _WIN64
#include "source_material_keyvalues_parser_candidate.h"
#endif
#include <cstdarg>
#include <functional>
#include <sstream>

template<class T>T read(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string readText(std::istream& in){auto n=read<uint32_t>(in);require(n<1u<<20,"input extent");std::string s(n,'\0');require(bool(in.read(s.data(),n)),"input text");return s;}
void writeNode(std::ostream& out,const SourceMaterialPatchNodeCandidate& n){text(out,n.key);emit(out,n.kind);emit(out,n.bits);if(n.kind==1)text(out,n.text);emit(out,uint32_t(n.children.size()));for(const auto& c:n.children)writeNode(out,c);}
std::vector<SourceEventSchemaDiagnosticCandidate> messages;
#ifndef _WIN64
constexpr uintptr_t managerAddress=0x106443c8;
auto* const manager=reinterpret_cast<uint8_t*>(managerAddress);
unsigned exits=0,leftRotations=0,rightRotations=0;uint32_t retainedCount=0;uintptr_t retainedTree=0;
std::array<uint8_t,0xa8> emptyManager{};
void boundary(unsigned slot,CONTEXT& c){
 if(slot==0){require(*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10317540&&++exits==1,"real manager shutdown registration");PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
 require((slot==1||slot==2)&&c.Ecx==managerAddress+0x78,"actual rotation receiver");if(slot==1)++leftRotations;else ++rightRotations;c.EFlags|=0x10000;
}
void __fastcall forbiddenLock(void*,void*,uint32_t,uint32_t){throw std::runtime_error("unexpected contention");}
void __cdecl forbiddenMessage(const char*,...){throw std::runtime_error("unexpected parser/error diagnostic");}
void __cdecl message(const char* fmt,...){va_list args;va_start(args,fmt);SourceEventSchemaDiagnosticCandidate d{};
 if(uintptr_t(fmt)==0x10355518){d.kind=1;const char* value=va_arg(args,const char*);const char* field=va_arg(args,const char*);const char* event=va_arg(args,const char*);require(value&&field&&event,"diagnostic strings");d.value=value;d.field=field;d.event=event;}
 else if(uintptr_t(fmt)==0x10355560){d.kind=2;const char* event=va_arg(args,const char*);require(event&&va_arg(args,int)==512,"limit diagnostic args");d.event=event;}
 else throw std::runtime_error("unexpected developer message");va_end(args);messages.push_back(std::move(d));
}
uint8_t* ptr(uint32_t value){return reinterpret_cast<uint8_t*>(uintptr_t(value));}
uint32_t capacity(uint32_t n,uint32_t start){if(!n)return 0;while(start<n)start*=2;return start;}
void claim(std::vector<const void*>& a,const void* p,size_t size){require(p&&live(p)&&block(const_cast<void*>(p)).size==size,"owned allocation extent");require(std::find(a.begin(),a.end(),p)==a.end(),"exclusive allocation ownership");a.push_back(p);}
void checkManager(uint32_t n,bool retired=false){auto expected=emptyManager;wr<uint32_t>(expected.data(),0,retired?0x1033e76c:0x103555ac);
 const auto dc=capacity(n,1);const auto tc=retired?0:capacity(retainedCount,2);const auto dp=rd<uint32_t>(manager,4),tp=rd<uint32_t>(manager,0x7c);
 wr<uint32_t>(expected.data(),4,dp);wr<uint32_t>(expected.data(),8,dc);wr<uint32_t>(expected.data(),0x10,n);wr<uint32_t>(expected.data(),0x14,dp);
 wr<uint32_t>(expected.data(),0x7c,tp);wr<uint32_t>(expected.data(),0x80,tc);wr<uint32_t>(expected.data(),0x88,rd<uint32_t>(manager,0x88));wr<uint32_t>(expected.data(),0x8c,n);
 wr<uint32_t>(expected.data(),0x90,(!n&&tc)?retainedCount-1:UINT32_MAX);wr<uint32_t>(expected.data(),0x94,tc?retainedCount-1:UINT32_MAX);wr<uint32_t>(expected.data(),0x98,uint32_t(retainedTree));
 require(std::memcmp(manager,expected.data(),expected.size())==0,"all manager fields/padding");require((n?dp!=0:dp==0)&&(tc?tp==retainedTree:tp==0),"storage null/lifetime");
 if(!n)require(rd<uint32_t>(manager,0x88)==UINT32_MAX,"empty dictionary root");
 if(retired&&retainedTree)require(!live(reinterpret_cast<void*>(retainedTree)),"retired dictionary cache opaque identity");
}
std::string registry(std::vector<const void*>& allocations){const auto n=rd<uint32_t>(manager,0x10);require(n<=512,"descriptor count");checkManager(n);auto* ds=ptr(rd<uint32_t>(manager,4));auto* ts=ptr(rd<uint32_t>(manager,0x7c));const auto dc=capacity(n,1),tc=capacity(retainedCount,2);
 if(n)claim(allocations,ds,size_t(dc)*52);if(tc)claim(allocations,ts,size_t(tc)*24);
 std::vector<std::string> names(n);std::vector<uint32_t> ids(n,UINT32_MAX);std::vector<uint8_t> visited(n,0);
 for(uint32_t i=0;i<n;++i){const auto* t=ts+i*24;const auto index=rd<uint32_t>(t,20);require(index<n&&ids[index]==UINT32_MAX,"dictionary descriptor bijection");auto* s=ptr(rd<uint32_t>(t,16));require(live(s)&&block(s).size>0&&std::memchr(s,0,block(s).size)==s+block(s).size-1,"exact copied name termination");claim(allocations,s,block(s).size);names[index]=reinterpret_cast<const char*>(s);ids[index]=i;}
 if(n){std::function<unsigned(uint32_t,uint32_t,const std::string*,const std::string*)> walk;
  walk=[&](uint32_t id,uint32_t parent,const std::string* low,const std::string* high)->unsigned{if(id==UINT32_MAX)return 1;require(id<n&&!visited[id],"tree child indices/no cycle");visited[id]=1;const auto* t=ts+id*24;require(rd<uint32_t>(t,8)==parent,"tree parent link");auto key=sourceMaterialPatchLowerCandidate(names[rd<uint32_t>(t,20)]);require((!low||*low<key)&&(!high||key<*high),"strict CI tree order");auto color=rd<uint32_t>(t,12);require(color<=1,"tree color");auto l=rd<uint32_t>(t,0),r=rd<uint32_t>(t,4);if(!color){require((l==UINT32_MAX||(l<n&&rd<uint32_t>(ts+l*24,12)==1))&&(r==UINT32_MAX||(r<n&&rd<uint32_t>(ts+r*24,12)==1)),"red children black");}auto a=walk(l,id,low,&key),b=walk(r,id,&key,high);require(a==b,"tree black height");return a+color;};
  const auto root=rd<uint32_t>(manager,0x88);require(root<n&&rd<uint32_t>(ts+root*24,12)==1,"black dictionary root");walk(root,UINT32_MAX,nullptr,nullptr);for(auto v:visited)require(v==1,"entire dictionary reachable");
 }
 for(size_t i=size_t(n)*52;i<size_t(dc)*52;++i)require(ds[i]==0xa5,"uninitialized descriptor tail");for(size_t i=size_t(n)*24;i<size_t(tc)*24;++i)require(ts[i]==0xa5,"uninitialized dictionary tail");
 std::ostringstream out(std::ios::binary);emit(out,n);
 for(uint32_t i=0;i<n;++i){auto* d=ds+i*52;std::array<uint8_t,52> expected{};wr<uint32_t>(expected.data(),0,UINT32_MAX);wr<uint32_t>(expected.data(),4,ids[i]);wr<uint32_t>(expected.data(),8,rd<uint32_t>(d,8));expected[32]=d[32];expected[33]=d[33];expected[34]=expected[35]=0xa5;require(d[32]<=1&&d[33]<=1&&std::memcmp(d,expected.data(),52)==0,"full descriptor fields/padding/empty listeners");auto fields=extract(ptr(rd<uint32_t>(d,8)),allocations);text(out,names[i]);emit(out,uint32_t(d[32]));emit(out,uint32_t(d[33]));writeNode(out,fields);}
 return out.str();
}
void parseStates(std::ostream& states,unsigned index,EngineCRTReferenceFixture& runtime){emit(states,uint32_t(index));states.write(reinterpret_cast<const char*>(0x106a77c8),32768);emit(states,*reinterpret_cast<uint32_t*>(0x10412608));for(unsigned slot=0;slot<64;++slot){auto id=*reinterpret_cast<uint32_t*>(0x10412500+slot*4);emit(states,uint32_t(id==UINT32_MAX?0:id==0?1:2));if(id!=UINT32_MAX&&id!=0){const char* n=csName(&kvProxy,nullptr,id);require(n!=nullptr,"diagnostic symbol");text(states,n);}}emit(states,uint32_t(*runtime.errorSlot()));}
#else
struct GuardedRegistry{std::array<uint64_t,4> before;SourceEventSchemaRegistryCandidate value;std::array<uint64_t,4> after;};
void checkOwned(const GuardedRegistry& g){for(auto v:g.before)require(v==0xf1e2d3c4b5a69788ull,"owned prefix");for(auto v:g.after)require(v==0xf1e2d3c4b5a69788ull,"owned suffix");require(uintptr_t(&g.value)>UINT32_MAX,"owned manager above4GiB");for(const auto& d:g.value.descriptors)require(uintptr_t(&d)>UINT32_MAX&&uintptr_t(&d.fields)>UINT32_MAX,"typed descriptor addresses");}
std::string registry(const SourceEventSchemaRegistryCandidate& state){std::ostringstream out(std::ios::binary);emit(out,uint32_t(state.descriptors.size()));for(const auto& d:state.descriptors){text(out,d.name);emit(out,uint32_t(d.local));emit(out,uint32_t(d.reliable));writeNode(out,d.fields);}return out.str();}
#endif
void writeMessages(std::ostream& out){emit(out,uint32_t(messages.size()));for(const auto& m:messages){emit(out,m.kind);text(out,m.value);text(out,m.field);text(out,m.event);}}
int main(int argc,char** argv){try{require(argc==5,"engine/providers/input/output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream in(argv[3],std::ios::binary);require(bool(in),"input");auto count=read<uint32_t>(in);require(count&&count<4096,"case count");std::vector<std::pair<std::string,std::string>> cases;for(unsigned i=0;i<count;++i){auto label=readText(in),source=readText(in);cases.emplace_back(std::move(label),std::move(source));}require(in.peek()==std::char_traits<char>::eof(),"input tail");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");emit(out,count);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);*reinterpret_cast<uint32_t*>(0x1031a6a0)=uint32_t(uintptr_t(&keyValuesSystem));*reinterpret_cast<uint32_t*>(0x1031a4c0)=uint32_t(uintptr_t(&forbiddenLock));*reinterpret_cast<uint32_t*>(0x1031a4d4)=uint32_t(uintptr_t(&message));*reinterpret_cast<uint32_t*>(0x1031a4e4)=uint32_t(uintptr_t(&forbiddenMessage));*reinterpret_cast<uint32_t*>(0x1031a4dc)=uint32_t(uintptr_t(&forbiddenMessage));EngineCRTReferenceFixture runtime(image);PrivateX86BoundaryObserverFixture observer{{0x102de494,0x10014830,0x100149e0,0},boundary};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030d430)();observer.configure(false);require(exits==1,"genuine manager initialized");
 // Independently known empty-manager fields; the symbol cache is a retired ID.
 wr<uint32_t>(emptyManager.data(),0,0x103555ac);wr<uint32_t>(emptyManager.data(),0x3c,0xffff);wr<uint32_t>(emptyManager.data(),0x40,UINT32_MAX);const auto sc=rd<uint32_t>(manager,0x44);require(sc&&!live(ptr(sc))&&block(ptr(sc)).size==192,"retired initial symbol buffer");wr<uint32_t>(emptyManager.data(),0x44,sc);wr<uint32_t>(emptyManager.data(),0x58,8);wr<uint32_t>(emptyManager.data(),0x78,0x1000ce30);for(size_t at:{0x88u,0x90u,0x94u})wr<uint32_t>(emptyManager.data(),at,UINT32_MAX);emptyManager[0xa4]=1;checkManager(0);
 require(!reinterpret_cast<bool(__thiscall*)(void*,void*)>(0x10175180)(manager,nullptr),"null schema rejection");checkManager(0);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(reinterpret_cast<const void*>(0x106b82b0),quote.data(),quote.size())==0,"genuine quote table");std::ofstream states(std::string(argv[4])+".states",std::ios::binary);require(bool(states),"states output");
#else
 auto guarded=std::make_unique<GuardedRegistry>();guarded->before.fill(0xf1e2d3c4b5a69788ull);guarded->after.fill(0xf1e2d3c4b5a69788ull);auto& state=guarded->value;require(!state.registerStringSchema(nullptr),"owned null rejection");checkOwned(*guarded);SourceMaterialPatchNodeCandidate numeric;numeric.key="unsupported_numeric_schema";SourceMaterialPatchNodeCandidate field;field.key="local";field.kind=2;field.bits=1;numeric.children.push_back(field);bool rejected=false;try{state.registerStringSchema(&numeric);}catch(const std::runtime_error&){rejected=true;}require(rejected&&state.descriptors.empty()&&state.diagnostics.empty(),"numeric conversion rejected before mutation");for(const auto* value:{"0x10x","'a'","2147483648x"}){bool unsupported=false;try{(void)SourceEventSchemaRegistryCandidate::flag(value);}catch(const std::runtime_error&){unsupported=true;}require(unsupported,"unverified flag domain rejected");}
#endif
 for(unsigned i=0;i<count;++i){const auto& label=cases[i].first;const auto& source=cases[i].second;messages.clear();std::vector<uint32_t> results;
#ifndef _WIN64
 require(source.find('\0')==std::string::npos,"source NUL");std::vector<uint8_t> bytes(source.size()+34,0xb6);std::memcpy(bytes.data()+16,source.data(),source.size());bytes[source.size()+16]=bytes[source.size()+17]=0;const auto original=bytes;alignas(16)std::array<uint8_t,80> buffer;buffer.fill(0xcd);std::memset(buffer.data()+16,0,48);const auto bguard=buffer;auto* record=buffer.data()+16;reinterpret_cast<void*(__thiscall*)(void*,int,int,uint8_t)>(0x10257260)(record,0,0,0);reinterpret_cast<void(__thiscall*)(void*,void*,int,int,uint8_t)>(0x10257370)(record,bytes.data()+16,int(source.size()+2),int(source.size()),9);auto root=make("placeholder");require(reinterpret_cast<bool(__thiscall*)(void*,const char*,void*,void*,const char*,void*)>(0x10255be0)(root,label.c_str(),record,nullptr,nullptr,nullptr),"real parse");
 std::vector<const void*> parsedAlloc;auto parsed=extract(root,parsedAlloc);require(!peer(root),"one input root");std::ostringstream inputBefore(std::ios::binary);writeNode(inputBefore,parsed);
 observer.configure(true);for(auto schema=child(root);schema;schema=peer(schema)){require(rd<uint8_t>(schema,16)==0,"schema block");results.push_back(reinterpret_cast<bool(__thiscall*)(void*,void*)>(0x10175180)(manager,schema)?1u:0u);}observer.configure(false);
 retainedCount=std::max(retainedCount,rd<uint32_t>(manager,0x10));retainedTree=rd<uint32_t>(manager,0x7c);std::vector<const void*> all;auto inputAfter=extract(root,all);std::ostringstream inputNow(std::ios::binary);writeNode(inputNow,inputAfter);require(inputNow.str()==inputBefore.str(),"string-domain parsed input unchanged");auto before=registry(all);require(all.size()+1==liveCount(),"CRT/input/persistent allocations exclusively reachable");dispose(root);all.clear();auto after=registry(all);require(after==before&&all.size()+1==liveCount(),"persistent schema survives full input retirement");require(bytes==original,"borrowed source guards/immutability");for(size_t k=0;k<16;++k)require(buffer[k]==bguard[k]&&buffer[64+k]==bguard[64+k],"buffer record guards");require(rd<uint32_t>(image.base,0x6af7d8)==0&&rd<uint32_t>(image.base,0x6af7dc)==0&&rd<uint32_t>(image.base,0x412600)==0x1031c308&&rd<uint32_t>(image.base,0x412604)==0&&rd<uint32_t>(image.base,0x412608)==0,"parser lock/diagnostic cleanup");parseStates(states,i,runtime);
#else
 (void)label;auto parsed=sourceMaterialKeyValuesParseCandidate(source);require(parsed.roots.size()==1,"owned input root");std::ostringstream inputBefore(std::ios::binary);writeNode(inputBefore,parsed.roots[0]);state.diagnostics.clear();for(const auto& schema:parsed.roots[0].children){require(schema.kind==0,"owned schema block");results.push_back(state.registerStringSchema(&schema)?1u:0u);}std::ostringstream inputAfter(std::ios::binary);writeNode(inputAfter,parsed.roots[0]);require(inputAfter.str()==inputBefore.str(),"owned input unchanged");messages=state.diagnostics;auto before=registry(state);parsed.roots.clear();parsed.roots.shrink_to_fit();auto after=registry(state);require(before==after,"owned persistent copy");checkOwned(*guarded);
#endif
 emit(out,uint32_t(results.size()));for(auto r:results)emit(out,r);writeMessages(out);out.write(after.data(),after.size());guards();}
#ifndef _WIN64
 require(leftRotations>0&&rightRotations>0,"both original rotations observed and resumed");const auto tc=capacity(retainedCount,2);std::vector<uint8_t> expectedTree(reinterpret_cast<const uint8_t*>(retainedTree),reinterpret_cast<const uint8_t*>(retainedTree)+size_t(tc)*24);for(uint32_t j=0;j<retainedCount;++j){wr<uint32_t>(expectedTree.data(),j*24,j);wr<uint32_t>(expectedTree.data(),j*24+4,j?j-1:UINT32_MAX);}reinterpret_cast<void(__thiscall*)(void*)>(0x10175030)(manager);checkManager(0);require(std::memcmp(reinterpret_cast<const void*>(retainedTree),expectedTree.data(),expectedTree.size())==0,"entire retained free-list storage after reset");require(liveCount()==2,"only CRT and retained dictionary after reset");reinterpret_cast<void(__cdecl*)()>(0x10317540)();checkManager(0,true);require(liveCount()==1,"manager fully retired before CRT");auto expected=runtime.stop();auto finalManager=emptyManager;wr<uint32_t>(finalManager.data(),0,0x1033e76c);wr<uint32_t>(finalManager.data(),0x98,uint32_t(retainedTree));require(std::memcmp(manager,finalManager.data(),finalManager.size())==0,"entire final manager state");std::memcpy(expected.data()+0x6443c8,finalManager.data(),finalManager.size());for(size_t at=0x42c64c;at<=0x42c65c;at+=4){uint32_t v=at<0x42c658?UINT32_MAX:1;require(rd<uint32_t>(image.base,at)==v,"tree sentinel");wr<uint32_t>(expected.data(),at,v);}std::memcpy(expected.data()+0x6b82b0,quote.data(),quote.size());std::memcpy(expected.data()+0x6a77c8,image.base+0x6a77c8,32768);std::memcpy(expected.data()+0x412500,image.base+0x412500,256);wr<uint32_t>(expected.data(),0x412600,0x1031c308);require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated image state changed");image.verify();providers.verify();states.close();require(bool(states),"states closed");
#else
 state.reset();require(state.descriptors.empty(),"owned reset");checkOwned(*guarded);guarded.reset();
#endif
 emit(out,uint32_t(0));out.close();require(bool(out),"output closed");std::cout<<"{\"cases\":"<<count<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
