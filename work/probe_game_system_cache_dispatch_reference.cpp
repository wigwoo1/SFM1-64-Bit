// Original mixed-system startup/dispatcher with genuine initialized MDL cache.
// Cache provider code and callback bodies execute, never successful substitutes.
#define main acceptedEmptyCacheMain
#include "probe_model_cache_empty_lifecycle_reference.cpp"
#undef main
// Mechanical local identifier adaptation avoids shadowing the frozen cache
// fixture's global sections array. No helper behavior or original code changes.
#define sections privatePESectionHeaders
#include "native_private_world_image_fixture.h"
#undef sections
struct ServerMemory {
 struct Block {std::unique_ptr<uint64_t[]> raw;size_t bytes,words;bool live;};std::vector<Block> blocks;
 void* allocate(size_t n){require(n>0&&n<0x100000,"bounded actual server storage request");size_t words=(n+7)/8+8;auto p=std::make_unique<uint64_t[]>(words);std::memset(p.get(),0xaf,words*8);auto* result=reinterpret_cast<uint8_t*>(p.get())+32;std::memset(result,0xa5,n);blocks.push_back({std::move(p),n,words,true});return result;}
 Block& block(void* p){for(auto& b:blocks)if(reinterpret_cast<uint8_t*>(b.raw.get())+32==p)return b;throw std::runtime_error("unknown server storage");}
 void release(void* p){if(!p)return;auto& b=block(p);require(b.live,"single server storage retirement");b.live=false;std::memset(p,0xdd,b.bytes);}
 void* resize(void* p,size_t n){if(!p)return allocate(n);const auto old=block(p).bytes;auto* q=allocate(n);std::memcpy(q,p,std::min(n,old));release(p);return q;}
 size_t active()const{size_t n=0;for(const auto& b:blocks)n+=size_t(b.live);return n;}
 void check()const{for(const auto& b:blocks){auto* p=reinterpret_cast<const uint8_t*>(b.raw.get());for(size_t i=0;i<b.words*8;++i)if(i<32||i>=32+b.bytes)require(p[i]==0xaf,"server storage guards");else if(!b.live)require(p[i]==0xdd,"server storage retired poison");}}
} serverMemory;
std::array<uintptr_t,6> allocatorTable{};struct Allocator {uintptr_t* table;};Allocator allocator{allocatorTable.data()};Allocator* allocatorPointer=&allocator;
void* __fastcall alloc(void* self,void*,uint32_t n){require(self==&allocator,"actual server allocator receiver");return serverMemory.allocate(n);}
void* __fastcall resize(void* self,void*,void* p,uint32_t n){require(self==&allocator,"actual server realloc receiver");return serverMemory.resize(p,n);}
void __fastcall release(void* self,void*,void* p){require(self==&allocator,"actual server free receiver");serverMemory.release(p);}
std::vector<uint32_t> exits;
void captureExit(unsigned slot,CONTEXT& c){require(slot==0&&exits.size()<3,"bounded actual initializer registration");exits.push_back(rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4));PrivateX86BoundaryObserverFixture::returnCdecl(c);}
std::array<std::array<uint8_t,76>,3> dynamicRoots{};
std::array<const char*,3> rootNames{{"FrameA","FrameB","OrdinaryB"}};
void* rootObject(unsigned id){return id==1?reinterpret_cast<void*>(0x10638418):dynamicRoots.at(id-2).data()+32;}
unsigned rootId(uintptr_t p){if(!p)return 0;if(p==0xa5a5a5a5u)return 0xa5a5a5a5u;for(unsigned i=1;i<=4;++i)if(p==uintptr_t(rootObject(i)))return i;throw std::runtime_error("unknown actual system receiver");}
void* mdlOwner=nullptr;unsigned threadIndex=0;
unsigned sectionId(uintptr_t p){for(unsigned i=0;i<3;++i)if(p==uintptr_t(sections[i].object))return i+1;throw std::runtime_error("unknown actual cache section receiver");}
std::vector<std::array<uint32_t,5>> trace;
void traceCall(unsigned slot,CONTEXT& c){require(trace.size()<256,"bounded actual dispatch trace");std::array<uint32_t,5> row{{slot,slot<2?sectionId(c.Ecx):rootId(c.Ecx),0,0,0}};for(unsigned i=0;i<3;++i){auto frame=rd<uint32_t>(sections[i].object,0xc+threadIndex*4);row[i+2]=frame?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),0):0;}trace.push_back(row);c.EFlags|=0x10000;}
std::array<bool,4> constructed{},retired{};
void snapshot(std::ostream& out,unsigned phase){
 emit(out,uint32_t(phase));emit(out,uint32_t(rd<uint8_t>(reinterpret_cast<void*>(0x10638a34),0)));emit(out,uint32_t(rootId(rd<uint32_t>(reinterpret_cast<void*>(0x10638a44),0))));emit(out,uint32_t(rootId(rd<uint32_t>(reinterpret_cast<void*>(0x10638a48),0))));
 for(auto address:{0x105b33c8u,0x105b33dcu}){auto* owner=reinterpret_cast<void*>(address);require(rd<uint32_t>(owner,4)==4&&rd<uint32_t>(owner,8)==0&&rd<uint32_t>(owner,16)==rd<uint32_t>(owner,0),"actual retained four-slot collection");emit(out,rd<uint32_t>(owner,12));auto* data=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(owner,0)));require(serverMemory.block(data).live&&serverMemory.block(data).bytes==16,"actual vector storage ownership");for(unsigned i=0;i<4;++i)emit(out,uint32_t(rootId(rd<uint32_t>(data,4*i))));}
 for(unsigned i=0;i<4;++i){emit(out,uint32_t(constructed[i]?retired[i]?2:1:0));if(constructed[i]){auto* object=rootObject(i+1);require(rd<uint32_t>(object,0)==(retired[i]?0x1044644cu:i==0?0x1049c31cu:i==3?0x1049cbecu:0x1049cc34u),"actual live/retired root vtable");emit(out,uint32_t(rootId(rd<uint32_t>(object,4))));const char* actualName=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(object,8)));require(std::string(actualName)==(i==0?"CGlobalState":rootNames[i-1]),"actual borrowed system name");emit(out,uint32_t(i+1));}else{emit(out,uint32_t(0));emit(out,uint32_t(0));}}
 for(unsigned i=0;i<3;++i){auto* s=sections[i].object;const auto active=rd<uint32_t>(s,0xc+threadIndex*4);emit(out,uint32_t(active?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(active)),0):0));emit(out,rd<uint32_t>(s,0xd4));for(unsigned j=0;j<32;++j)if(j!=threadIndex)require(rd<uint32_t>(s,0xc+4*j)==0,"no unsupported worker frame");if(active)require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(active)),4)==0,"system callbacks do not invent model records");}
 emit(out,uint32_t(trace.size()));for(const auto& row:trace)for(auto v:row)emit(out,v);
 for(const auto& b:dynamicRoots)for(size_t i=0;i<b.size();++i)if(i<32||i>=44)require(b[i]==0xa5,"system object neighbor guards");serverMemory.check();require(bool(out),"dispatch wire write");
}
int main(int argc,char** argv){try{
 require(argc==4,"private server/private providers/output wire");const auto directory=std::filesystem::canonical(argv[2]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private provider root");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,fault);
 stage="private original server mapping";NativePrivateWorldImageFixture server(argv[1],0x6de270);server.seal();allocatorTable[1]=uintptr_t(&alloc);allocatorTable[3]=uintptr_t(&resize);allocatorTable[5]=uintptr_t(&release);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorPointer));
 require(SetDllDirectoryW(directory.c_str())!=0,"private DLL search");Module tier(directory/"tier0.dll"),standard(directory/"vstdlib.dll"),cache(directory/"datacache.dll");factories={cache.factory(),standard.factory()};queries.reserve(256);trace.reserve(256);exits.reserve(3);
 int status=-1;auto* console=factories[1]("VEngineCvar007",&status);require(console&&status==0&&reinterpret_cast<Connect>(vt(console)[0])(console,services),"real console Connect");auto* data=factories[0]("VDataCache003",&status);require(data&&status==0,"real backing cache");mdlOwner=factories[0]("MDLCache004",&status);require(mdlOwner&&status==0,"real model cache");require(reinterpret_cast<Connect>(vt(data)[0])(data,services)&&reinterpret_cast<Connect>(vt(mdlOwner)[0])(mdlOwner,services)&&reinterpret_cast<Int>(vt(data)[3])(data)==1&&reinterpret_cast<Int>(vt(mdlOwner)[3])(mdlOwner)==1,"genuine cache Connect/Init");
 *reinterpret_cast<uint32_t*>(0x106de26c)=uint32_t(uintptr_t(mdlOwner));auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(tier.handle,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto* tls=GetProcAddress(tier.handle,"?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A");require(get&&tls,"real thread slot service");threadIndex=unsigned(uintptr_t(get(tls)));require(threadIndex<32,"supported real thread index");
 for(unsigned i=0;i<3;++i)sections[i].object=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(mdlOwner,0xc+i*4)));
 require(rd<uint8_t>(reinterpret_cast<void*>(0x10638a34),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x10638a44),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x10638a48),0)==0,"genuine fresh startup state, never forced");
 stage="actual collections/global-state initialization";{PrivateX86BoundaryObserverFixture capture{{0x103ebfce,0,0,0},captureExit};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041dc50)();reinterpret_cast<void(__cdecl*)()>(0x1041dc80)();reinterpret_cast<void(__cdecl*)()>(0x1041da60)();capture.configure(false);}
 require(exits==std::vector<uint32_t>({0x10434260,0x10434270,0x104341d0}),"actual collection/global-state cleanup registration");constructed[0]=true;for(auto& bytes:dynamicRoots)bytes.fill(0xa5);reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101639f0)(rootObject(2),rootNames[0]);constructed[1]=true;
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"wire open");snapshot(out,0);
 {
  PrivateX86BoundaryObserverFixture observer{{uint32_t(cache.at(0x10001f10)),uint32_t(cache.at(0x10002080)),0x102468e0,0x1002ac90},traceCall};observer.configure(true);stage="actual nonempty mixed system startup";require(reinterpret_cast<bool(__cdecl*)()>(0x101637d0)(),"actual mixed system startup succeeds");snapshot(out,1);
  auto dispatch=[](){reinterpret_cast<void(__cdecl*)(void*)>(0x10163360)(reinterpret_cast<void*>(0x1039f6c0));};dispatch();snapshot(out,2);observer.configure(false);
  reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x101639f0)(rootObject(3),rootNames[1]);constructed[2]=true;reinterpret_cast<void*(__thiscall*)(void*,const char*)>(0x10163930)(rootObject(4),rootNames[2]);constructed[3]=true;snapshot(out,3);
  observer.configure(true);dispatch();snapshot(out,4);reinterpret_cast<Void>(vt(mdlOwner)[0x74/4])(mdlOwner);snapshot(out,5);dispatch();snapshot(out,6);reinterpret_cast<Void>(vt(mdlOwner)[0x78/4])(mdlOwner);snapshot(out,7);observer.configure(false);
  reinterpret_cast<void(__thiscall*)(void*)>(0x10163640)(rootObject(2));retired[1]=true;snapshot(out,8);observer.configure(true);dispatch();snapshot(out,9);observer.configure(false);
  stage="actual mixed system retirement";reinterpret_cast<void(__cdecl*)()>(0x104341d0)();retired[0]=true;snapshot(out,10);reinterpret_cast<void(__thiscall*)(void*)>(0x101635f0)(rootObject(4));retired[3]=true;snapshot(out,11);reinterpret_cast<void(__thiscall*)(void*)>(0x10163640)(rootObject(3));retired[2]=true;snapshot(out,12);observer.configure(true);dispatch();snapshot(out,13);observer.configure(false);
 }
 require(trace.size()==111,"actual mixed startup/dispatch/cache trace length");reinterpret_cast<void(__cdecl*)()>(0x10434270)();reinterpret_cast<void(__cdecl*)()>(0x10434260)();require(serverMemory.active()==0,"actual collection/global-state storage balanced");serverMemory.check();server.verify();
 stage="normal cache/provider shutdown";reinterpret_cast<Void>(vt(mdlOwner)[4])(mdlOwner);reinterpret_cast<Void>(vt(data)[4])(data);reinterpret_cast<Void>(vt(mdlOwner)[1])(mdlOwner);reinterpret_cast<Void>(vt(data)[1])(data);cache.unload();reinterpret_cast<Void>(vt(console)[1])(console);standard.unload();tier.unload();SetDllDirectoryW(nullptr);require(VirtualFree(server.base,0,MEM_RELEASE)!=0,"private server image retired");out.close();require(bool(out),"wire close");
 std::cout<<"{\"states\":14,\"systems\":4,\"callbacks\":15,\"trace_events\":111,\"actual_cache\":true,\"balanced_server_storage\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"DISPATCH_REFERENCE_FAILURE: "<<e.what()<<'\n';std::cerr.flush();TerminateProcess(GetCurrentProcess(),1);return 1;}}
