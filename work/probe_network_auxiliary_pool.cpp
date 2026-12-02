// TEST ONLY original actual global pool/cleanup versus independent native owner.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "source_network_auxiliary_pool_candidate.h"
#include <filesystem>
#include <set>

constexpr unsigned cellBytes=128,cellsPerSlab=8192;
struct PoolMemory{void* allocate(size_t n){auto* p=::allocate(n);require(uintptr_t(p)>UINT32_MAX,"fullwidth actual slab allocation");return p;}void release(void* p){::release(p);}} poolMemory;
std::vector<uint8_t*> returned;std::set<unsigned> written;
uint8_t payloadByte(unsigned id,unsigned byte){return uint8_t((id*37u+byte*13u)^(id>>5));}
#ifndef _WIN64
uintptr_t actualCleanup=0;
void capturePoolCleanup(unsigned slot,CONTEXT& c){require(slot==0&&!actualCleanup&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==0x10316c40,"actual pool cleanup registration");actualCleanup=0x10316c40;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
struct Pool {
 void* object=reinterpret_cast<void*>(0x10623bc4);
 uint32_t active()const{return rd<uint32_t>(object,0x10);}
 uint32_t peak()const{return rd<uint32_t>(object,0x14);}
 std::vector<void*> blobs()const{
  auto* sentinel=static_cast<uint8_t*>(object)+0x20;auto* p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(sentinel,4)));std::vector<void*> values;
  while(p!=sentinel){require(values.size()<3&&live(p)&&block(p).size==cellBytes*cellsPerSlab+128+14,"real owned pool blob extent");values.push_back(p);p=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(p,4)));}
  require(values.size()==rd<uint16_t>(object,0x1a),"real pool slab count");return values;
 }
 size_t slabCount()const{return blobs().size();}
 uint8_t* cell(size_t slab,unsigned index)const{auto* p=static_cast<uint8_t*>(blobs().at(slab));return reinterpret_cast<uint8_t*>((uintptr_t(p)+12+127)&~uintptr_t(127))+cellBytes*index;}
 const void* head()const{return reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(object,0xc)));}
 void* allocate(){return reinterpret_cast<void*(__thiscall*)(void*)>(0x10256310)(object);}
 void release(void* p){reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10256160)(object,p);}
 void close(){require(actualCleanup&&active()==0,"real cleanup after client releases");reinterpret_cast<void(__cdecl*)()>(actualCleanup)();require(!slabCount(),"actual original slab retirement");}
 void config()const{require(rd<uint32_t>(object,0)==128&&rd<uint32_t>(object,4)==8192&&rd<uint32_t>(object,8)==2&&rd<uint16_t>(object,0x18)==128&&std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(object,0x1c))))=="pvsinfopool","actual installed pool configuration");}
};
using List=std::array<uint8_t,80>;
List list(uint16_t first,int16_t count,void* pointer){List result;result.fill(0xaf);wr<uint16_t>(result.data(),32,first);wr<int16_t>(result.data(),34,count);wr<uint32_t>(result.data(),36,uint32_t(uintptr_t(pointer)));wr<uint32_t>(result.data(),40,0x11223344);wr<uint32_t>(result.data(),44,0x55667788);return result;}
void cleanup(List& value,Pool&){auto* interfaceObject=reinterpret_cast<void*>(0x10402a1c);auto target=rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(interfaceObject,0))),0x18c);require(target==0x1012a300,"actual engine virtual18C cleanup");reinterpret_cast<void(__thiscall*)(void*,void*)>(target)(interfaceObject,value.data()+32);}
uint16_t first(const List& v){return rd<uint16_t>(v.data(),32);}int16_t count(const List& v){return rd<int16_t>(v.data(),34);}void* data(const List& v){return reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(v.data(),36)));}
void checkList(const List& v){for(unsigned i=0;i<v.size();++i)if(i<32||i>=48)require(v[i]==0xaf,"original caller record redzones");require(rd<uint32_t>(v.data(),40)==0x11223344&&rd<uint32_t>(v.data(),44)==0x55667788,"original caller trailing words preserved");}
uintptr_t next(const void* p){return rd<uint32_t>(p,0);}
#else
using Pool=SourceNetworkAuxiliaryPoolCandidate<PoolMemory>;
struct List{std::array<uint8_t,32> before;SourceNetworkAuxiliaryListCandidate value;uint32_t tail0=0x11223344,tail1=0x55667788;std::array<uint8_t,32> after;};
List list(uint16_t first,int16_t count,void* pointer){List result{};result.before.fill(0xaf);result.after.fill(0xaf);result.value={first,count,pointer};return result;}
void cleanup(List& value,Pool& pool){require(uintptr_t(&value)>UINT32_MAX&&(!value.value.data||uintptr_t(value.value.data)>UINT32_MAX),"fullwidth actual caller record/data");sourceNetworkAuxiliaryListCleanupCandidate(value.value,pool);}
uint16_t first(const List& v){return v.value.word0;}int16_t count(const List& v){return v.value.allocationCount;}void* data(const List& v){return v.value.data;}
void checkList(const List& v){for(auto c:v.before)require(c==0xaf,"native caller prefix");for(auto c:v.after)require(c==0xaf,"native caller suffix");require(v.tail0==0x11223344&&v.tail1==0x55667788,"native caller trailing words");}
uintptr_t next(const void* p){return rd<uintptr_t>(p,0);}
#endif

unsigned identity(const Pool& pool,const void* p){if(!p)return 0;for(size_t slab=0;slab<pool.slabCount();++slab){const auto start=uintptr_t(pool.cell(slab,0)),address=uintptr_t(p);if(address>=start&&address-start<cellBytes*cellsPerSlab&&(address-start)%cellBytes==0)return unsigned(slab*cellsPerSlab+(address-start)/cellBytes+1);}throw std::runtime_error("unknown actual pool cell");}
void writePayload(Pool& pool,void* p){const auto id=identity(pool,p);for(unsigned i=0;i<cellBytes;++i)static_cast<uint8_t*>(p)[i]=payloadByte(id,i);written.insert(id);}
void snapshot(std::ostream& out,Pool& pool,unsigned phase){
 emit(out,uint32_t(phase));for(auto v:{128u,8192u,2u,128u,uint32_t(pool.slabCount()),pool.active(),pool.peak()})emit(out,v);
 std::vector<unsigned> freeIds;std::set<unsigned> unique;const void* p=pool.head();while(p){const auto id=identity(pool,p);require(unique.insert(id).second&&freeIds.size()<pool.slabCount()*cellsPerSlab,"actual free chain acyclic");freeIds.push_back(id);p=reinterpret_cast<void*>(next(p));}
 require(freeIds.size()+pool.active()==pool.slabCount()*cellsPerSlab,"actual free/live accounting");emit(out,uint32_t(freeIds.size()));for(auto id:freeIds)emit(out,uint32_t(id));
 // The intrusive link uses4original/8native bytes; every other payload byte is
 // checked directly against authored client data, including every unused cell.
 for(size_t slab=0;slab<pool.slabCount();++slab)for(unsigned i=0;i<cellsPerSlab;++i){const auto id=unsigned(slab*cellsPerSlab+i+1);auto* cell=pool.cell(slab,i);require(uintptr_t(cell)%128==0,"actual128byte cell alignment");for(unsigned j=8;j<128;++j)require(cell[j]==(written.count(id)?payloadByte(id,j):0xa5),"all auxiliary payload tails preserved");}
 for(unsigned id:{1u,2u,3u,8192u,8193u,8194u,16384u}){const bool present=id<=pool.slabCount()*cellsPerSlab;emit(out,uint32_t(present));if(present)out.write(reinterpret_cast<const char*>(pool.cell((id-1)/cellsPerSlab,(id-1)%cellsPerSlab)+8),120);}
 guards();require(bool(out),"pool snapshot wire write");
}
void listSnapshot(std::ostream& out,const Pool& pool,const List& value,unsigned phase,void* inlinePointer=nullptr){checkList(value);emit(out,uint32_t(phase));emit(out,uint32_t(first(value)));emit(out,uint32_t(uint16_t(count(value))));emit(out,data(value)==inlinePointer&&inlinePointer?0xf0000001u:uint32_t(identity(pool,data(value))));emit(out,uint32_t(0x11223344));emit(out,uint32_t(0x55667788));emit(out,pool.active());}

int main(int argc,char** argv){try{
 require(argc==3,"private original engine or dash,and disposable output required");const auto output=std::filesystem::absolute(argv[2]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated D output");
#ifndef _WIN64
 const auto input=std::filesystem::canonical(argv[1]);require(input.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private copied engine only");NativePrivateWorldImageFixture image(input.string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},capturePoolCleanup};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c030)();capture.configure(false);}
 Pool pool;pool.config();require(actualCleanup==0x10316c40&&liveCount()==2,"actual global pool and separate CRT owners");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-","native pool without original runtime");Pool pool(poolMemory);
#endif
 std::ofstream out(output,std::ios::binary),lists(output.string()+".lists.bin",std::ios::binary);require(bool(out)&&bool(lists),"pool streams open");returned.reserve(8194);snapshot(out,pool,0);
 for(unsigned i=0;i<8194;++i){auto* p=static_cast<uint8_t*>(pool.allocate());require(p&&identity(pool,p)==i+1,"actual sequential initial slab consumption");writePayload(pool,p);returned.push_back(p);if(i==0)snapshot(out,pool,1);if(i==8191)snapshot(out,pool,2);}snapshot(out,pool,3);
 const std::array<unsigned,6> releaseIds{{1,2,3,8192,8193,8194}};const std::array<int16_t,6> counts{{5,6,8,16,32,64}};
 for(unsigned i=0;i<6;++i){auto value=list(uint16_t(0x120+i),counts[i],returned[releaseIds[i]-1]);listSnapshot(lists,pool,value,4*i);cleanup(value,pool);listSnapshot(lists,pool,value,4*i+1);cleanup(value,pool);listSnapshot(lists,pool,value,4*i+2);}snapshot(out,pool,4);
 alignas(16)std::array<uint16_t,4> inlineData{{11,22,33,44}};const auto inlineBefore=inlineData;
 for(unsigned i=0;i<5;++i){const std::array<int16_t,5> small{{0,1,4,-1,INT16_MIN}};auto value=list(uint16_t(0x220+i),small[i],inlineData.data());listSnapshot(lists,pool,value,30+2*i,inlineData.data());cleanup(value,pool);listSnapshot(lists,pool,value,31+2*i,inlineData.data());require(inlineData==inlineBefore,"inline caller storage unchanged");}
 pool.release(nullptr);snapshot(out,pool,5);
 for(unsigned id=8194;id>0;--id)if(std::find(releaseIds.begin(),releaseIds.end(),id)==releaseIds.end())pool.release(returned[id-1]);snapshot(out,pool,6);
 std::array<void*,3> reused{};for(auto& p:reused){p=pool.allocate();require(identity(pool,p)>0,"actual reusable pool storage");writePayload(pool,p);}snapshot(out,pool,7);for(auto i=reused.size();i>0;--i)pool.release(reused[i-1]);snapshot(out,pool,8);
#ifdef _WIN64
 unsigned refusals=0;auto refuse=[&](auto action){const auto active=pool.active(),peak=pool.peak();auto* head=pool.head();bool caught=false;try{action();}catch(const std::invalid_argument&){caught=true;}require(caught&&active==pool.active()&&peak==pool.peak()&&head==pool.head(),"native invalid ownership refuses before effects");++refusals;};
 refuse([&]{pool.release(returned[0]);});refuse([&]{pool.release(inlineData.data());});auto* held=pool.allocate();refuse([&]{pool.close();});pool.release(held);require(refusals==3,"native pool admission checks");
#endif
 pool.close();snapshot(out,pool,9);out.close();lists.close();require(bool(out)&&bool(lists),"pool streams close");
#ifndef _WIN64
 require(liveCount()==1,"real cleanup retires both original slabs leaving only CRT");image.verify();runtime.stop();image.verify();
#else
 require(liveCount()==0,"owned native slabs all retired");
#endif
 guards();require(liveCount()==0,"selected allocator backing balanced");std::cout<<"{\"passed\":true,\"cells_allocated\":8194,\"dynamic_cleanups\":6,\"small_metadata_cases\":5,\"snapshots\":10}\n";
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
