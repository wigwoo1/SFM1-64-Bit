#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#include "source_keyvalues_int32_string_candidate.h"
#ifdef _WIN64
#include "source_material_keyvalues_parser_candidate.h"
#endif
#include <sstream>

template<class T>T read(std::istream& in){T v;require(bool(in.read(reinterpret_cast<char*>(&v),sizeof(v))),"input scalar");return v;}
std::string readText(std::istream& in){auto n=read<uint32_t>(in);require(n<1u<<20,"input extent");std::string s(n,char(0));require(bool(in.read(s.data(),n)),"input text");return s;}
void writeNode(std::ostream& out,const SourceMaterialPatchNodeCandidate& n){text(out,n.key);emit(out,n.kind);emit(out,n.bits);if(n.kind==1)text(out,n.text);emit(out,uint32_t(n.children.size()));for(const auto& c:n.children)writeNode(out,c);}
struct Query{uint32_t flags,bits;std::string key,fallback;};
struct Case{std::string label,source;std::vector<Query> queries;};
#ifndef _WIN64
uint32_t formatCalls=0,workerCalls=0,divisionCalls=0,localeCalls=0;uintptr_t formatBuffer=0;
void observe(unsigned slot,CONTEXT& c){
 if(slot==0){require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),8)==64&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),12)==0x10321ee0,"original exact percent-d format/64buffer");formatBuffer=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(formatBuffer!=0,"borrowed original formatter buffer");++formatCalls;}
 else if(slot==1){const auto* stream=reinterpret_cast<const void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)));std::array<uint8_t,32> expected{};wr<uint32_t>(expected.data(),0,uint32_t(formatBuffer));wr<uint32_t>(expected.data(),4,64);wr<uint32_t>(expected.data(),8,uint32_t(formatBuffer));wr<uint32_t>(expected.data(),12,0x42);require(std::memcmp(stream,expected.data(),32)==0&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),8)==0x10321ee0&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),12)==0,"complete original borrowed output stream/default locale");++workerCalls;}
 else if(slot==2){require(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),8)==0&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),12)==10&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),16)==0,"unsigned decimal digit division");++divisionCalls;}
 else{require(slot==3&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==0,"default locale scope argument");++localeCalls;}c.EFlags|=0x10000;
}
void __fastcall forbiddenLock(void*,void*,uint32_t,uint32_t){throw std::runtime_error("unexpected contention");}
void __cdecl forbiddenMessage(const char*,...){throw std::runtime_error("unexpected parser diagnostic");}
void parserState(std::ostream& states,unsigned index,EngineCRTReferenceFixture& runtime){emit(states,uint32_t(index));states.write(reinterpret_cast<const char*>(0x106a77c8),32768);emit(states,*reinterpret_cast<uint32_t*>(0x10412608));for(unsigned slot=0;slot<64;++slot){auto id=*reinterpret_cast<uint32_t*>(0x10412500+slot*4);emit(states,uint32_t(id==UINT32_MAX?0:id==0?1:2));if(id!=UINT32_MAX&&id!=0){const char* n=csName(&kvProxy,nullptr,id);require(n!=nullptr,"diagnostic symbol");text(states,n);}}emit(states,uint32_t(*runtime.errorSlot()));}
#else
void nodeAddresses(const SourceMaterialPatchNodeCandidate& n){require(uintptr_t(&n)>UINT32_MAX,"typed node above4GiB");for(const auto& c:n.children)nodeAddresses(c);}
#endif
int main(int argc,char** argv){try{require(argc==5,"engine/providers/input/output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);std::ifstream in(argv[3],std::ios::binary);require(bool(in),"input");auto count=read<uint32_t>(in);require(count&&count<4096,"case count");std::vector<Case> cases;for(unsigned i=0;i<count;++i){Case row;row.label=readText(in);row.source=readText(in);auto n=read<uint32_t>(in);require(n&&n<4096,"query count");for(unsigned j=0;j<n;++j){Query q;q.flags=read<uint32_t>(in);q.bits=read<uint32_t>(in);q.key=readText(in);q.fallback=readText(in);require(q.flags<8,"query flags");row.queries.push_back(std::move(q));}cases.push_back(std::move(row));}require(in.peek()==std::char_traits<char>::eof(),"input tail");std::ofstream out(argv[4],std::ios::binary);require(bool(out),"output");emit(out,count);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);*reinterpret_cast<uint32_t*>(0x1031a6a0)=uint32_t(uintptr_t(&keyValuesSystem));*reinterpret_cast<uint32_t*>(0x1031a4c0)=uint32_t(uintptr_t(&forbiddenLock));*reinterpret_cast<uint32_t*>(0x1031a4d4)=uint32_t(uintptr_t(&forbiddenMessage));*reinterpret_cast<uint32_t*>(0x1031a4e4)=uint32_t(uintptr_t(&forbiddenMessage));EngineCRTReferenceFixture runtime(image);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();auto quote=expectedQuote();require(std::memcmp(reinterpret_cast<const void*>(0x106b82b0),quote.data(),quote.size())==0,"real quote table");PrivateX86BoundaryObserverFixture observer{{0x10250800,0x102eacc2,0x102f8880,0x102df0e2},observe};std::ofstream states(std::string(argv[4])+".states",std::ios::binary);require(bool(states),"state output");
#else
 // Explicit type rejection leaves data unchanged; no float/pointer/wide fallback.
 SourceMaterialPatchNodeCandidate unsupportedValue;unsupportedValue.kind=3;unsupportedValue.bits=0x3f000000;bool rejected=false;try{(void)sourceKeyValuesInt32GetStringCandidate(unsupportedValue,nullptr,"default");}catch(const std::runtime_error&){rejected=true;}require(rejected&&unsupportedValue.kind==3&&unsupportedValue.bits==0x3f000000&&unsupportedValue.text.empty(),"unverified numeric type rejected without mutation");
#endif
 uint32_t queries=0,conversions=0;
 for(unsigned i=0;i<count;++i){const auto& row=cases[i];emit(out,uint32_t(row.queries.size()));
#ifndef _WIN64
 const auto& source=row.source;require(source.find(char(0))==std::string::npos,"source NUL");std::vector<uint8_t> bytes(source.size()+34,0xb6);std::memcpy(bytes.data()+16,source.data(),source.size());bytes[source.size()+16]=bytes[source.size()+17]=0;const auto original=bytes;alignas(16)std::array<uint8_t,80> buffer;buffer.fill(0xcd);std::memset(buffer.data()+16,0,48);const auto bguard=buffer;auto* record=buffer.data()+16;reinterpret_cast<void*(__thiscall*)(void*,int,int,uint8_t)>(0x10257260)(record,0,0,0);reinterpret_cast<void(__thiscall*)(void*,void*,int,int,uint8_t)>(0x10257370)(record,bytes.data()+16,int(source.size()+2),int(source.size()),9);auto root=make("placeholder");require(reinterpret_cast<bool(__thiscall*)(void*,const char*,void*,void*,const char*,void*)>(0x10255be0)(root,row.label.c_str(),record,nullptr,nullptr,nullptr),"real parse");require(!peer(root),"one parsed root");auto* thread=reinterpret_cast<uint8_t*>(runtime.errorSlot())-8;require(rd<uint32_t>(thread,0x68)==0x10416230&&rd<uint32_t>(thread,0x6c)==0x104168c0&&*reinterpret_cast<uint32_t*>(0x10416658)==0x10416230&&*reinterpret_cast<uint32_t*>(0x10416998)==0x104168c0,"real default locale identities/no refresh dependency");
#else
 auto parsed=sourceMaterialKeyValuesParseCandidate(row.source);require(parsed.roots.size()==1,"one owned root");owned=std::make_unique<OwnedGuarded>();owned->before.fill(0xf1e2d3c4b5a69788ull);owned->after.fill(0xf1e2d3c4b5a69788ull);owned->node=std::move(parsed.roots[0]);parsed.roots.clear();parsed.roots.shrink_to_fit();auto root=&owned->node;
#endif
 for(const auto& q:row.queries){++queries;const auto originalKey=q.key,originalDefault=q.fallback;const char* key=(q.flags&1)?nullptr:q.key.c_str();const char* fallback=(q.flags&2)?nullptr:q.fallback.c_str();auto target=find(root,key,false);const auto oldCount=blocks.size();
#ifndef _WIN64
 uint32_t oldPayload=target?rd<uint32_t>(target,4):0;
 if(q.flags&4){require(target!=nullptr,"existing integer assignment target");std::array<uint8_t,36> expected{};std::memcpy(expected.data(),target,36);wr<uint32_t>(expected.data(),12,q.bits);expected[16]=2;set(root,key,q.bits);require(std::memcmp(target,expected.data(),36)==0,"whole integer assignment preserves payload/children/flags");if(oldPayload)require(live(reinterpret_cast<void*>(uintptr_t(oldPayload))),"old narrow payload retained until GetString");}
 const auto oldKind=target?rd<uint8_t>(target,16):0;require(oldKind<=2,"checked parsed query type");std::array<uint8_t,0x214> threadBefore{};std::memcpy(threadBefore.data(),thread,threadBefore.size());auto formatBefore=formatCalls;
 observer.configure(true);const char* result=reinterpret_cast<const char*(__thiscall*)(void*,const char*,const char*)>(0x102544f0)(root,key,fallback);observer.configure(false);require(std::memcmp(thread,threadBefore.data(),threadBefore.size())==0,"complete genuine CRT record/errno/locale refs unchanged");
 if(target&&oldKind==2){++conversions;require(formatCalls==formatBefore+1&&blocks.size()==oldCount+1,"one actual format/new string allocation");auto payload=rd<uint32_t>(target,4);require(payload&&payload!=oldPayload&&live(reinterpret_cast<void*>(uintptr_t(payload))),"new independently owned payload");if(oldPayload)require(!live(reinterpret_cast<void*>(uintptr_t(oldPayload))),"prior narrow payload genuinely retired");}
 else require(formatCalls==formatBefore&&blocks.size()==oldCount,"string/default no allocation/format");
 const bool ownedResult=target&&oldKind!=0;require(result==(ownedResult?reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(target,4))):fallback),"result payload vs borrowed fallback identity");std::vector<const void*> allocations;auto state=extract(root,allocations);require(allocations.size()+1==liveCount(),"only CRT and exclusively reachable tree/payloads live");
 // The second lookup must return the same allocation and allocate nothing.
 const auto afterCount=blocks.size();const char* second=reinterpret_cast<const char*(__thiscall*)(void*,const char*,const char*)>(0x102544f0)(root,key,fallback);require(second==result&&blocks.size()==afterCount,"repeated GetString idempotent identity");
#else
 if(q.flags&4){require(target!=nullptr,"owned existing int target");set(root,key,q.bits);}const auto oldKind=target?target->kind:0;if(target&&oldKind==2)++conversions;const char* result=sourceKeyValuesInt32GetStringCandidate(*root,key,fallback);const bool ownedResult=target&&oldKind!=0;require(result==(ownedResult?target->text.c_str():fallback),"owned result/fallback identity");const auto state=*root;const char* second=sourceKeyValuesInt32GetStringCandidate(*root,key,fallback);require(second==result,"owned repeated GetString stable");verifyOwned();nodeAddresses(*root);(void)oldCount;
#endif
 require(q.key==originalKey&&q.fallback==originalDefault,"query strings unchanged");emit(out,uint32_t(oldKind));emit(out,uint32_t(ownedResult));emit(out,uint32_t(result!=nullptr));text(out,result?result:"");writeNode(out,state);guards();}
#ifndef _WIN64
 dispose(root);require(liveCount()==1,"all converted trees/payloads retired before CRT");require(bytes==original,"borrowed source bytes/guards immutable");for(size_t k=0;k<16;++k)require(buffer[k]==bguard[k]&&buffer[64+k]==bguard[64+k],"buffer record guards");require(rd<uint32_t>(image.base,0x6af7d8)==0&&rd<uint32_t>(image.base,0x6af7dc)==0&&rd<uint32_t>(image.base,0x412600)==0x1031c308&&rd<uint32_t>(image.base,0x412604)==0&&rd<uint32_t>(image.base,0x412608)==0,"parser lock/context cleanup");parserState(states,i,runtime);
#else
 verifyOwned();owned.reset();
#endif
 guards();}
#ifndef _WIN64
 require(formatCalls==conversions&&workerCalls==conversions&&localeCalls==conversions&&divisionCalls>=conversions,"all actual formatting layers observed");std::ofstream observations(std::string(argv[4])+".observations",std::ios::binary);emit(observations,formatCalls);emit(observations,workerCalls);emit(observations,localeCalls);emit(observations,divisionCalls);observations.close();require(bool(observations),"observations closed");auto expected=runtime.stop();std::memcpy(expected.data()+0x6b82b0,quote.data(),quote.size());std::memcpy(expected.data()+0x6a77c8,image.base+0x6a77c8,32768);std::memcpy(expected.data()+0x412500,image.base+0x412500,256);wr<uint32_t>(expected.data(),0x412600,0x1031c308);require(std::memcmp(image.base,expected.data(),image.size)==0,"unrelated CRT/parser/formatter image state changed");image.verify();providers.verify();states.close();require(bool(states),"states closed");
#endif
 emit(out,conversions);out.close();require(bool(out),"output close");std::cout<<R"({"cases":)"<<count<<R"(,"queries":)"<<queries<<R"(,"conversions":)"<<conversions<<R"(,"passed":true})"<<std::endl;
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
