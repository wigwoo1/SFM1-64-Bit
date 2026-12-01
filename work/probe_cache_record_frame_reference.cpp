// New reference extension of the frozen normal-provider empty-cache fixture.
// The authored client owns disposable payloads, not model data or model services.
#define main acceptedEmptyLifecycleMain
#include "probe_model_cache_empty_lifecycle_reference.cpp"
#undef main
#include <sstream>
struct Payload {
 std::vector<uint8_t> memory;unsigned size=0;bool alive=true;
 explicit Payload(unsigned n):memory(n+64,0xaf),size(n){std::fill(memory.begin()+32,memory.begin()+32+n,uint8_t(0x40+n));}
 void* data(){return memory.data()+32;}
 void check()const{for(unsigned i=0;i<32;++i)require(memory[i]==0xaf&&memory[32+size+i]==0xaf,"authored payload guards");for(unsigned i=0;i<size;++i)require(memory[32+i]==(alive?uint8_t(0x40+size):0xdd),"authored payload content/lifetime");}
 void retire(){check();require(alive,"single authored payload retirement");std::fill(memory.begin()+32,memory.begin()+32+size,uint8_t(0xdd));alive=false;}
};
std::array<Payload,3> payloads{{Payload(32),Payload(48),Payload(16)}};
struct Notice {uint32_t reason,id,size;};std::vector<Notice> notices;unsigned transfers=0;
struct Client {uintptr_t* table;};std::array<uintptr_t,2> clientTable{};Client client{clientTable.data()};
bool __fastcall notification(void* self,void*,const void* request){
 require(self==&client&&request!=nullptr,"legitimate authored cache client");
 const auto reason=rd<uint32_t>(request,0),id=rd<uint32_t>(request,8),size=rd<uint32_t>(request,16);
 require(reason==2||reason==3,"selected actual eviction/removal reason");require(id>=0xb001&&id<=0xb003,"authored client id");
 auto& p=payloads[id-0xb001];require(size==p.size&&rd<uint32_t>(request,12)==uintptr_t(p.data()),"actual client payload and size");require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(request,4))))=="OwnedFrame","actual notification section name");
 p.retire();notices.push_back({reason,id,size});return !p.alive;
}
void __fastcall unsupportedClientName(void*,void*){throw std::runtime_error("unverified client name callback");}
struct FrameEvent {unsigned kind;uintptr_t receiver;uint32_t argument;};std::vector<FrameEvent> frameEvents;
void frameObservation(unsigned slot,CONTEXT& c){require(frameEvents.size()<128,"bounded cache record observations");const auto arg=slot==1||slot==2?rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4):0;frameEvents.push_back({slot,c.Ecx,arg});c.EFlags|=0x10000;}
struct FreeEvent {unsigned kind;uintptr_t pointer;};std::vector<FreeEvent> freeEvents;
void freeObservation(unsigned slot,CONTEXT& c){require(freeEvents.size()<64,"bounded record retirement observations");freeEvents.push_back({slot,slot==2?c.Ecx:rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)});c.EFlags|=0x10000;}
std::array<uint32_t,3> handles{};std::array<uintptr_t,3> records{};std::array<uintptr_t,6> frameIdentities{};
unsigned recordId(uintptr_t p){if(!p)return 0;if(p==0xffffffffu)return 0xffffffffu;for(unsigned i=0;i<3;++i)if(records[i]==p)return i+1;throw std::runtime_error("unexpected deferred record identity");}
void* actualRecord(Module& cache,void* data,unsigned i){return reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(cache.at(0x10016bf0))(static_cast<uint8_t*>(data)+4,handles[i]);}
void recordSnapshot(std::ostream& out,unsigned phase,Module& cache,void* data,void* section,unsigned thread){
 emit(out,uint32_t(phase));emit(out,uint32_t(section!=nullptr));emit(out,rd<uint32_t>(data,0x7c));
 for(unsigned at:{0x58u,0x5cu,0x60u,0x64u})emit(out,rd<uint32_t>(data,at));
 emit(out,rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003e668)),0x10));emit(out,uint32_t(notices.size()));emit(out,uint32_t(transfers));
 for(const auto& p:payloads)p.check();
 if(section){
  require(rd<uint32_t>(section,0xb4)==uintptr_t(&client)&&rd<uint32_t>(section,8)==uintptr_t(data)+4&&rd<uint32_t>(section,0xbc)==uintptr_t(data),"real authored section ownership");
  emit(out,rd<uint32_t>(section,4));for(unsigned at:{0x8cu,0x90u,0x94u,0x98u})emit(out,rd<uint32_t>(section,at));
  require(rd<uint32_t>(section,0x9c)==0&&rd<uint32_t>(section,0xa0)==0,"no implicit id-query calls");
  emit(out,rd<uint32_t>(section,0xd4));std::vector<unsigned> ids;auto h=uintptr_t(rd<uint32_t>(section,0xd0));
  while(h){require(ids.size()<6,"acyclic frame free list");const auto id=rd<uint32_t>(reinterpret_cast<void*>(h),8);require(id<6&&frameIdentities[id]==h,"exact original free frame identity");ids.push_back(id);h=rd<uint32_t>(reinterpret_cast<void*>(h),0);}
  emit(out,uint32_t(ids.size()));for(auto id:ids)emit(out,uint32_t(id));
  const auto active=uintptr_t(rd<uint32_t>(section,0xc+4*thread));emit(out,uint32_t(active!=0));
  for(unsigned i=0;i<32;++i)if(i!=thread)require(rd<uint32_t>(section,0xc+4*i)==0,"no other-thread active record");
  if(active){const auto id=rd<uint32_t>(reinterpret_cast<void*>(active),8);require(id<6&&frameIdentities[id]==active&&std::find(ids.begin(),ids.end(),id)==ids.end(),"active original frame outside free list");ids.push_back(id);emit(out,rd<uint32_t>(reinterpret_cast<void*>(active),0));emit(out,uint32_t(id));std::vector<unsigned> chain;auto item=uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(active),4));while(item){require(chain.size()<3,"acyclic three-record frame chain");chain.push_back(recordId(item));item=rd<uint32_t>(reinterpret_cast<void*>(item),0x14+4*id);}emit(out,uint32_t(chain.size()));for(auto v:chain)emit(out,uint32_t(v));}
  std::sort(ids.begin(),ids.end());require(ids==std::vector<unsigned>({0,1,2,3,4,5}),"all frame identities accounted");
 }
 for(unsigned i=0;i<3;++i){auto* actual=actualRecord(cache,data,i);emit(out,uint32_t(actual!=nullptr));emit(out,uint32_t(payloads[i].alive));
  if(actual){require(uintptr_t(actual)==records[i],"original record identity stable");require(rd<uint32_t>(actual,0)==uintptr_t(payloads[i].data())&&rd<uint32_t>(actual,12)==uintptr_t(section),"actual record payload/section owner");
   emit(out,rd<uint32_t>(actual,4));emit(out,rd<uint32_t>(actual,8));emit(out,rd<uint32_t>(actual,0x10));
   const auto index=(handles[i]&0xffffu)-1;require(index<rd<uint32_t>(data,0x40),"valid actual node index");auto* node=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(data,0x10))+12*index);
   require(rd<uint32_t>(node,4)==uintptr_t(actual)&&rd<uint16_t>(node,2)==handles[i]>>16,"actual generation-tagged node");emit(out,uint32_t(rd<uint16_t>(node,0)));
   for(unsigned j=0;j<6;++j)emit(out,uint32_t(recordId(rd<uint32_t>(actual,0x14+4*j))));
  }
 }
 for(const auto& notice:notices){emit(out,notice.reason);emit(out,notice.id);emit(out,notice.size);}
 require(rd<uint32_t>(data,0x50)==0&&rd<uint32_t>(data,0x54)==0,"actual backing mutex released after operation");
}
int main(int argc,char** argv){try{
 require(argc==3,"private providers and output wire");const auto directory=std::filesystem::canonical(argv[1]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private canonical root");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,fault);require(SetDllDirectoryW(directory.c_str())!=0,"private provider search");stage="normal private initialization";
 Module tier(directory/"tier0.dll"),standard(directory/"vstdlib.dll"),cache(directory/"datacache.dll");factories={cache.factory(),standard.factory()};queries.reserve(256);notices.reserve(3);frameEvents.reserve(128);freeEvents.reserve(64);
 int status=-1;auto* console=factories[1]("VEngineCvar007",&status);require(console&&status==0&&reinterpret_cast<Connect>(vt(console)[0])(console,services),"real console acquisition/Connect");
 auto* data=factories[0]("VDataCache003",&status);require(data&&status==0,"real data cache");auto* mdl=factories[0]("MDLCache004",&status);require(mdl&&status==0,"real model cache");require(reinterpret_cast<Connect>(vt(data)[0])(data,services)&&reinterpret_cast<Connect>(vt(mdl)[0])(mdl,services),"real connected providers");require(reinterpret_cast<Int>(vt(data)[3])(data)==1&&reinterpret_cast<Int>(vt(mdl)[3])(mdl)==1,"real initialized caches");
 auto get=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(tier.handle,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto* threadObject=GetProcAddress(tier.handle,"?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A");require(get&&threadObject,"real provider TLS");const auto thread=unsigned(uintptr_t(get(threadObject)));require(thread<32,"real selected thread slot");
 for(unsigned i=0;i<3;++i){sections[i].object=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(mdl,0xc+4*i)));auto h=uintptr_t(rd<uint32_t>(sections[i].object,0xd0));for(unsigned n=0;n<6;++n){const auto id=rd<uint32_t>(reinterpret_cast<void*>(h),8);require(id<6,"model section frame id");sections[i].frames[id]=h;h=rd<uint32_t>(reinterpret_cast<void*>(h),0);}}
 std::ostringstream modelBefore(std::ios::binary|std::ios::out);snapshot(modelBefore,0,0,data,mdl,thread);require(bool(modelBefore)&&modelBefore.str().size()==172,"complete baseline model section wire");
 clientTable={uintptr_t(&notification),uintptr_t(&unsupportedClientName)};std::array<int32_t,4> limits{{-1,-1,0,0}};
 stage="genuine authored section creation";auto* section=reinterpret_cast<void*(__thiscall*)(void*,void*,const char*,const void*,bool)>(vt(data)[0x30/4])(data,&client,"OwnedFrame",limits.data(),false);
 require(section&&uintptr_t(vt(section))==cache.at(0x1002a434)&&rd<uint32_t>(data,0x7c)==4,"genuine additional standard section");
 auto h=uintptr_t(rd<uint32_t>(section,0xd0));for(unsigned n=0;n<6;++n){require(h!=0,"six authored section frame records");const auto id=rd<uint32_t>(reinterpret_cast<void*>(h),8);require(id<6,"authored frame id");frameIdentities[id]=h;h=rd<uint32_t>(reinterpret_cast<void*>(h),0);}require(!h,"six exact free frames");
 require(rd<uint32_t>(reinterpret_cast<void*>(cache.at(0x1003e668)),0x10)==0,"actual record pool initially empty");
 using Insert=bool(__thiscall*)(void*,uint32_t,void*,uint32_t,uint32_t*);using Fetch=void*(__thiscall*)(void*,uint32_t);using Remove=int(__thiscall*)(void*,uint32_t,void**,uint32_t*,bool);
 stage="actual record insertion";for(unsigned i=0;i<3;++i){require(reinterpret_cast<Insert>(vt(section)[0x18/4])(section,0xb001+i,payloads[i].data(),payloads[i].size,&handles[i]),"actual inserted authored record");require(handles[i]==0x10001+i,"fresh actual node index/generation");records[i]=uintptr_t(actualRecord(cache,data,i));require(records[i]!=0,"real record storage");}
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"record wire open");recordSnapshot(out,0,cache,data,section,thread);
 {
  PrivateX86BoundaryObserverFixture observer{{uint32_t(cache.at(0x10001f10)),uint32_t(cache.at(0x10001ff0)),uint32_t(cache.at(0x10001cd0)),uint32_t(cache.at(0x10002080))},frameObservation};observer.configure(true);stage="real nested record frames";
  reinterpret_cast<Int>(vt(section)[0x38/4])(section);require(reinterpret_cast<Fetch>(vt(section)[0x40/4])(section,handles[0])==payloads[0].data(),"frame A payload");recordSnapshot(out,1,cache,data,section,thread);
  require(reinterpret_cast<Fetch>(vt(section)[0x40/4])(section,handles[0])==payloads[0].data(),"duplicate A payload");recordSnapshot(out,2,cache,data,section,thread);
  reinterpret_cast<Int>(vt(section)[0x38/4])(section);require(reinterpret_cast<Fetch>(vt(section)[0x40/4])(section,handles[1])==payloads[1].data(),"nested frame B payload");recordSnapshot(out,3,cache,data,section,thread);
  require(reinterpret_cast<Fetch>(vt(section)[0x40/4])(section,handles[0])==payloads[0].data(),"nested duplicate A payload");recordSnapshot(out,4,cache,data,section,thread);
  require(reinterpret_cast<Fetch>(vt(section)[0x28/4])(section,handles[2])==payloads[2].data(),"independent explicit C lock");recordSnapshot(out,5,cache,data,section,thread);
  require(reinterpret_cast<Fetch>(vt(section)[0x40/4])(section,handles[2])==payloads[2].data(),"frame C payload");recordSnapshot(out,6,cache,data,section,thread);
  const auto before=frameEvents.size();reinterpret_cast<Int>(vt(section)[0x44/4])(section);require(frameEvents.size()==before+1,"nested End performs no actual unlock");recordSnapshot(out,7,cache,data,section,thread);
  void* refusedData=reinterpret_cast<void*>(uintptr_t(0xcafebabe));uint32_t refusedSize=0xdeadbeef;require(reinterpret_cast<Remove>(vt(section)[0x20/4])(section,handles[1],&refusedData,&refusedSize,true)==2&&uintptr_t(refusedData)==0xcafebabe&&refusedSize==0xdeadbeef&&notices.empty(),"held removal refusal preserves outputs/payload/client");recordSnapshot(out,8,cache,data,section,thread);
  reinterpret_cast<Int>(vt(section)[0x44/4])(section);recordSnapshot(out,9,cache,data,section,thread);
  require(reinterpret_cast<int(__thiscall*)(void*,uint32_t)>(vt(section)[0x2c/4])(section,handles[2])==0,"explicit C last unlock");recordSnapshot(out,10,cache,data,section,thread);observer.configure(false);
 }
 const std::vector<std::pair<unsigned,uint32_t>> wanted{{0,0},{1,handles[0]},{1,handles[0]},{0,0},{1,handles[1]},{1,handles[0]},{1,handles[2]},{3,0},{3,0},{2,handles[2]},{2,handles[1]},{2,handles[0]},{2,handles[2]}};
 require(frameEvents.size()==wanted.size(),"exact genuine frame/unlock trace length");for(unsigned i=0;i<wanted.size();++i)require(frameEvents[i].kind==wanted[i].first&&frameEvents[i].receiver==uintptr_t(section)&&frameEvents[i].argument==wanted[i].second,"actual outer-only LIFO unlock order");
 {
  PrivateX86BoundaryObserverFixture observer{{uint32_t(cache.at(0x100016c0)),uint32_t(cache.at(0x1000f7e0)),uint32_t(cache.at(0x10001730)),0},freeObservation};observer.configure(true);stage="authored record removal/transfer";
  require(reinterpret_cast<Remove>(vt(section)[0x20/4])(section,handles[0],nullptr,nullptr,true)==0,"actual notified remove A");recordSnapshot(out,11,cache,data,section,thread);
  void* returned=nullptr;uint32_t returnedSize=0;require(reinterpret_cast<Remove>(vt(section)[0x20/4])(section,handles[1],&returned,&returnedSize,false)==0&&returned==payloads[1].data()&&returnedSize==payloads[1].size&&payloads[1].alive&&notices.size()==1,"actual ownership transfer B without notification");payloads[1].retire();++transfers;recordSnapshot(out,12,cache,data,section,thread);
  stage="actual nonempty section retirement";reinterpret_cast<void(__thiscall*)(void*,const char*,bool)>(vt(data)[0x34/4])(data,"OwnedFrame",true);observer.configure(false);
 }
 require(freeEvents.size()==11,"three record pool returns plus six frames/section and destructor");std::vector<uintptr_t> poolReturns,normalFrees;unsigned destructors=0;for(const auto& e:freeEvents){if(e.kind==0)poolReturns.push_back(e.pointer);else if(e.kind==1)normalFrees.push_back(e.pointer);else {require(e.kind==2&&e.pointer==uintptr_t(section),"actual section destructor receiver");++destructors;}}
 auto sortedRecords=std::vector<uintptr_t>(records.begin(),records.end());std::sort(sortedRecords.begin(),sortedRecords.end());std::sort(poolReturns.begin(),poolReturns.end());require(poolReturns==sortedRecords,"all exact real record pool returns once");auto expectedFrees=std::vector<uintptr_t>(frameIdentities.begin(),frameIdentities.end());expectedFrees.push_back(uintptr_t(section));std::sort(expectedFrees.begin(),expectedFrees.end());std::sort(normalFrees.begin(),normalFrees.end());require(normalFrees==expectedFrees&&destructors==1,"actual six frames and section freed exactly once");
 require(rd<uint32_t>(data,0x7c)==3&&reinterpret_cast<void*(__thiscall*)(void*,const char*)>(vt(data)[0x38/4])(data,"OwnedFrame")==nullptr,"real authored section removed");section=nullptr;recordSnapshot(out,13,cache,data,section,thread);
 require(notices.size()==2&&notices[0].reason==3&&notices[0].id==0xb001&&notices[1].reason==2&&notices[1].id==0xb003,"exact actual notification reasons/order");for(const auto& p:payloads)require(!p.alive,"all authored payload owners retired");
 std::ostringstream modelAfter(std::ios::binary|std::ios::out);snapshot(modelAfter,0,0,data,mdl,thread);require(bool(modelAfter)&&modelBefore.str()==modelAfter.str(),"three genuine model-owned sections unchanged by authored record test");
 for(unsigned i=0;i<3;++i)require(rd<uint32_t>(mdl,0xc+4*i)==uintptr_t(sections[i].object),"model section owner identities unchanged");
 stage="normal remaining provider retirement";reinterpret_cast<Void>(vt(mdl)[4])(mdl);reinterpret_cast<Void>(vt(data)[4])(data);reinterpret_cast<Void>(vt(mdl)[1])(mdl);reinterpret_cast<Void>(vt(data)[1])(data);require(rd<uint32_t>(data,0x7c)==0,"all genuine model sections normally retired");
 out.close();require(bool(out),"record wire closed");cache.verify();standard.verify();tier.verify();cache.unload();reinterpret_cast<Void>(vt(console)[1])(console);standard.unload();tier.unload();require(SetDllDirectoryW(nullptr)!=0,"restore DLL search");
 std::cout<<"{\"records\":3,\"states\":14,\"frame_events\":13,\"record_pool_returns\":3,\"section_frees\":7,\"client_notifications\":2,\"ownership_transfers\":1,\"original_code_intact\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"RECORD_REFERENCE_FAILED: "<<e.what()<<'\n';std::cerr.flush();TerminateProcess(GetCurrentProcess(),1);return 1;}}
