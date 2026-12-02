// TEST ONLY: registered genuine model-loader lifetime and opaque pool storage.
// Exit registration is captured at a declared boundary; the captured genuine
// cleanup executes. Constructors, allocations, frees and destructors execute.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#ifdef _WIN64
#include "source_model_loader_pool_candidate.h"
#endif
#include <deque>
#include <filesystem>

constexpr size_t modelCellBytes=324;
uint8_t modelPayload(unsigned id,unsigned byte){return uint8_t((id*37u+byte*13u)^(id>>5));}
#ifndef _WIN64
uintptr_t modelCleanup=0;unsigned exitRegistrations=0;
void captureModelCleanup(unsigned slot,CONTEXT& c){auto target=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(slot==0&&!modelCleanup&&target==0x10315db0,"exact actual model-loader cleanup registration");modelCleanup=target;++exitRegistrations;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
struct Pool {
 void* object=reinterpret_cast<void*>(0x105ce620);
 uint32_t active()const{return rd<uint32_t>(object,0x10);}
 uint32_t peak()const{return rd<uint32_t>(object,0x14);}
 size_t slabCount()const{return rd<uint16_t>(object,0x1a);}
 size_t cells(size_t slab)const{return (slab+1)*size_t(1024);}
 std::vector<uint8_t*> blobs()const{
  auto* sentinel=static_cast<uint8_t*>(object)+0x20;auto* p=reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(sentinel,4)));std::vector<uint8_t*> result;
  while(p!=sentinel){require(result.size()<3&&live(p),"actual chronological live model blob");require(block(p).size==cells(result.size())*modelCellBytes+15,"exact original model blob extent");result.push_back(p);p=reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(p,4)));}
  require(result.size()==slabCount(),"complete actual model blob chain");return result;
 }
 const void* backing(size_t slab)const{return blobs().at(slab);}
 uint8_t* cell(size_t slab,size_t index)const{require(index<cells(slab),"original cell extent");return static_cast<uint8_t*>(const_cast<void*>(backing(slab)))+12+modelCellBytes*index;}
 const void* head()const{return reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(object,0xc)));}
 void* allocate(){return reinterpret_cast<void*(__thiscall*)(void*)>(0x10256310)(object);}
 void release(void* p){reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10256160)(object,p);}
 void clear(){reinterpret_cast<void(__thiscall*)(void*)>(0x10256120)(object);}
 void close(){require(modelCleanup&&active()==0,"registered original cleanup after client releases");reinterpret_cast<void(__cdecl*)()>(modelCleanup)();}
};
#else
struct ModelMemory{void* allocate(size_t n){auto* p=::allocate(n);require(uintptr_t(p)>UINT32_MAX,"actual native model backing retains fullwidth pointer");return p;}void release(void* p){::release(p);}}modelMemory;
using Pool=SourceModelLoaderPoolCandidate<ModelMemory>;
#endif

// Independent logical oracle: never reads the implementation's free links,
// counts, payload or headers to form expected state.
struct ModelOracle {
 std::vector<size_t> counts;std::deque<unsigned> free;
 std::vector<unsigned> links;std::vector<uint8_t> borrowed,written;
 unsigned active=0,peak=0;
 void grow(){const auto count=(counts.size()+1)*1024;const auto first=unsigned(links.size()+1);counts.push_back(count);for(size_t i=0;i<count;++i){free.push_back(first+unsigned(i));links.push_back(i+1<count?first+unsigned(i)+1:0);borrowed.push_back(0);written.push_back(0);}}
 unsigned allocate(){if(free.empty())grow();auto id=free.front();free.pop_front();require(!borrowed[id-1],"oracle allocation");borrowed[id-1]=1;written[id-1]=1;++active;peak=std::max(peak,active);return id;}
 void release(unsigned id){require(id&&borrowed.at(id-1),"oracle release");links[id-1]=free.empty()?0:free.front();free.push_front(id);borrowed[id-1]=0;--active;}
 void clear(){counts.clear();free.clear();links.clear();borrowed.clear();written.clear();active=0;}
};
unsigned identity(const Pool& pool,const void* p){if(!p)return 0;size_t first=1;for(size_t slab=0;slab<pool.slabCount();++slab){const auto begin=uintptr_t(pool.cell(slab,0)),at=uintptr_t(p);if(at>=begin&&at-begin<pool.cells(slab)*modelCellBytes&&(at-begin)%modelCellBytes==0)return unsigned(first+(at-begin)/modelCellBytes);first+=pool.cells(slab);}throw std::runtime_error("actual cell belongs to current model pool");}
uint8_t* cellWithId(Pool& pool,unsigned id){size_t offset=id-1;for(size_t slab=0;slab<pool.slabCount();++slab){if(offset<pool.cells(slab))return pool.cell(slab,offset);offset-=pool.cells(slab);}throw std::runtime_error("predicted cell identity extent");}
uintptr_t addressForId(Pool& pool,unsigned id){return id?uintptr_t(cellWithId(pool,id)):0;}

#ifndef _WIN64
std::array<uint8_t,0x19c> expectedModel(Pool& pool,const ModelOracle& expected){
 std::array<uint8_t,0x19c> bytes{};wr<uint32_t>(bytes.data(),0,0x10342b8c);wr<uint32_t>(bytes.data(),4,0x10004380);wr<uint32_t>(bytes.data(),0x14,0xffff);wr<uint32_t>(bytes.data(),0x18,UINT32_MAX);
 auto* p=bytes.data()+0x20;wr<uint32_t>(p,0,324);wr<uint32_t>(p,4,1024);wr<uint32_t>(p,8,1);wr<uint32_t>(p,0xc,uint32_t(addressForId(pool,expected.free.empty()?0:expected.free.front())));wr<uint32_t>(p,0x10,expected.active);wr<uint32_t>(p,0x14,expected.peak);wr<uint16_t>(p,0x18,1);wr<uint16_t>(p,0x1a,uint16_t(expected.counts.size()));wr<uint32_t>(p,0x1c,0x10342b68);
 const auto oldest=expected.counts.empty()?uintptr_t(0x105ce640):uintptr_t(pool.backing(0));const auto newest=expected.counts.empty()?uintptr_t(0x105ce640):uintptr_t(pool.backing(expected.counts.size()-1));wr<uint32_t>(p,0x20,uint32_t(newest));wr<uint32_t>(p,0x24,uint32_t(oldest));return bytes;
}
#endif

unsigned modelSnapshots=0;
void snapshot(std::ostream& out,Pool& pool,const ModelOracle& expected,unsigned phase){
 require(pool.slabCount()==expected.counts.size()&&pool.active()==expected.active&&pool.peak()==expected.peak,"independent model pool metadata");require(identity(pool,pool.head())==(expected.free.empty()?0:expected.free.front()),"independent current free head");
 emit(out,uint32_t(phase));emit(out,uint32_t(pool.slabCount()));emit(out,pool.active());emit(out,pool.peak());emit(out,uint32_t(expected.links.size()));emit(out,uint32_t(expected.free.size()));
 auto* link=pool.head();for(auto id:expected.free){require(identity(pool,link)==id,"entire actual free chain order");emit(out,uint32_t(id));
#ifndef _WIN64
  link=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(link,0)));
#else
  link=reinterpret_cast<void*>(rd<uintptr_t>(link,0));
#endif
 }require(!link,"actual free chain terminates");
 unsigned first=1;
 for(size_t slab=0;slab<expected.counts.size();++slab){
  require(pool.cells(slab)==expected.counts[slab],"linear1024cell model growth");auto* raw=const_cast<void*>(pool.backing(slab));require(live(raw),"current backing live");
#ifndef _WIN64
  std::vector<uint8_t> physical(expected.counts[slab]*324+15,0xa5);const auto before=slab?uintptr_t(pool.backing(slab-1)):uintptr_t(0x105ce640);const auto after=slab+1<expected.counts.size()?uintptr_t(pool.backing(slab+1)):uintptr_t(0x105ce640);wr<uint32_t>(physical.data(),0,uint32_t(before));wr<uint32_t>(physical.data(),4,uint32_t(after));wr<uint32_t>(physical.data(),8,uint32_t(expected.counts[slab]*324));constexpr size_t header=12;
#else
  std::vector<uint8_t> physical(expected.counts[slab]*324,0xa5);constexpr size_t header=0;require(uintptr_t(pool.cell(slab,0))>UINT32_MAX,"actual native fullwidth cell address");
#endif
  for(size_t i=0;i<expected.counts[slab];++i){const auto id=first+unsigned(i);auto* bytes=physical.data()+header+i*324;const auto target=addressForId(pool,expected.links[id-1]);
#ifndef _WIN64
   wr<uint32_t>(bytes,0,uint32_t(target));
#else
   wr<uintptr_t>(bytes,0,target);
#endif
   if(expected.written[id-1])for(unsigned j=8;j<324;++j)bytes[j]=modelPayload(id,j);
   auto* actual=pool.cell(slab,i);emit(out,uint32_t(expected.links[id-1]));out.write(reinterpret_cast<const char*>(actual+8),316);
  }
  require(block(raw).size==physical.size()&&std::memcmp(raw,physical.data(),physical.size())==0,"whole original/native slab bytes incl links,headers,tail poison and client payload");first+=unsigned(expected.counts[slab]);
 }
#ifndef _WIN64
 const auto model=expectedModel(pool,expected);require(std::memcmp(reinterpret_cast<void*>(0x105ce600),model.data(),model.size())==0,"whole bounded model receiver window independently predicted");require(liveCount()==expected.counts.size()+1,"only original CRT plus model pool backing live");
#else
 require(liveCount()==expected.counts.size(),"only native model pool backing live");
#endif
 guards();require(bool(out),"model snapshot wire");++modelSnapshots;
}

void* borrow(Pool& pool,ModelOracle& oracle){const auto id=oracle.allocate();auto* p=static_cast<uint8_t*>(pool.allocate());require(p&&identity(pool,p)==id,"independent actual returned cell identity");for(unsigned j=8;j<324;++j)p[j]=modelPayload(id,j);return p;}
void giveBack(Pool& pool,ModelOracle& oracle,void* p){const auto id=identity(pool,p);oracle.release(id);pool.release(p);}

int main(int argc,char** argv){try{
 require(argc==3,"private copied original engine or dash,and disposable wire required");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);const auto output=std::filesystem::absolute(argv[2]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable D output");
#ifndef _WIN64
 const auto input=std::filesystem::canonical(argv[1]);require(input.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private copied original only");AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(input.string().c_str());image.seal();EngineCRTReferenceFixture runtime(image);require(rd<uint32_t>(image.base,0x401484)==0x105ce600,"actual file-backed model loader pointer");for(size_t i=0;i<0x19c;++i)require(image.base[0x5ce600+i]==0,"actual model receiver window initially BSS");
 {PrivateX86BoundaryObserverFixture capture{{0x102de494,0,0,0},captureModelCleanup};capture.configure(true);reinterpret_cast<void(__cdecl*)()>(0x10309b80)();capture.configure(false);}
 require(exitRegistrations==1&&modelCleanup==0x10315db0,"one genuine model initializer and registered cleanup");Pool pool;
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-","native pool independent of original runtime input");Pool pool(modelMemory);require(uintptr_t(&pool)>UINT32_MAX,"native model pool fullwidth owner");
#endif
 std::ofstream out(output,std::ios::binary);require(bool(out),"model wire open");ModelOracle oracle;oracle.grow();snapshot(out,pool,oracle,0);
 const std::array<unsigned,6> counts{{0,1,1024,1025,3072,3073}};unsigned phase=1,allocations=0;
 for(auto count:counts){for(unsigned i=0;i<count;++i){borrow(pool,oracle);++allocations;}snapshot(out,pool,oracle,phase++);
  // No borrow is accessed after this explicit bulk-retirement boundary.
  pool.clear();oracle.clear();snapshot(out,pool,oracle,phase++);
 }
 auto* first=borrow(pool,oracle);auto* second=borrow(pool,oracle);allocations+=2;snapshot(out,pool,oracle,phase++);giveBack(pool,oracle,first);snapshot(out,pool,oracle,phase++);auto* reused=borrow(pool,oracle);++allocations;require(reused==first,"freed actual cell reused before unused tail");snapshot(out,pool,oracle,phase++);giveBack(pool,oracle,second);giveBack(pool,oracle,reused);pool.release(nullptr);snapshot(out,pool,oracle,phase++);
 require(oracle.active==0&&oracle.peak==3073,"all final client borrows ended,peak survives clear");pool.close();oracle.clear();snapshot(out,pool,oracle,phase++);require(phase==18&&modelSnapshots==18&&allocations==8198,"exact bounded model storage coverage");
#ifndef _WIN64
 auto expectedImage=runtime.stop();const auto model=expectedModel(pool,oracle);std::memcpy(expectedImage.data()+0x5ce600,model.data(),model.size());if(std::memcmp(image.base,expectedImage.data(),image.size)!=0){for(size_t i=0;i<image.size;++i)if(image.base[i]!=expectedImage[i]){std::cerr<<"IMAGE_DIFF at="<<std::hex<<i<<" actual="<<unsigned(image.base[i])<<" expected="<<unsigned(expectedImage[i])<<'\n';break;}throw std::runtime_error("whole private engine image independently constrained after cleanup");}image.verify();
#else
 // Separate native RAII check: scope exit actually retires a fresh eager slab.
 {Pool temporary(modelMemory);auto* p=temporary.allocate();require(uintptr_t(p)>UINT32_MAX,"native RAII borrowed cell");}require(liveCount()==0,"native destructor retires actual backing after all local borrows end");
#endif
 guards();require(liveCount()==0,"all selected storage retired");out.close();require(bool(out),"model wire closes");std::cout<<"{\"passed\":true,\"snapshots\":18,\"allocations\":8198,\"peak\":3073}\n";return 0;
 }catch(const std::exception& error){std::cerr<<"MODEL_LOADER_POOL_FAILED: "<<error.what()<<'\n';return 1;}}
