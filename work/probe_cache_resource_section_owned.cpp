#include "cache_resource_owned_test_fixture.h"
#include <filesystem>
struct CacheOwner {
 Memory& memory;Cache* value=nullptr;
 explicit CacheOwner(Memory& m):memory(m){auto* p=memory.allocate(sizeof(Cache));try{value=new(p)Cache(memory);}catch(...){memory.release(p);throw;}}
 ~CacheOwner(){value->~Cache();memory.release(value);}
};
unsigned refusals=0;
template<class F>void refused(Scenario& s,Trace& trace,F action,bool allocation=false){
 const auto before=s.fingerprint();const auto active=s.memory.active(),notices=s.client.notices.size(),history=trace.events.size();bool rejected=false;
 try{action();}catch(const std::bad_alloc&){require(allocation,"expected admission rejection type");rejected=true;}catch(const std::invalid_argument&){require(!allocation,"expected allocation rejection type");rejected=true;}
 require(rejected&&before==s.fingerprint()&&active==s.memory.active()&&notices==s.client.notices.size()&&history==trace.events.size(),"native refusal preserves logical owners/payloads/frames/history");s.memory.check();++refusals;
}
void guardTests(Scenario& s,Trace& trace,Cache::Section* control){
 auto& cache=s.cache;auto& client=s.client;
 refused(s,trace,[&]{cache.create("",client.service());});refused(s,trace,[&]{cache.create("1234567890123456",client.service());});
 refused(s,trace,[&]{cache.create(std::string_view("a\0b",3),client.service());});refused(s,trace,[&]{cache.create("wrong",{nullptr,&Client::notify});});
 refused(s,trace,[&]{cache.create("wrong",{&client,nullptr});});refused(s,trace,[&]{cache.create("OwnedFrame",client.service());});
 refused(s,trace,[&]{cache.setObserver({nullptr,&Trace::observe});});refused(s,trace,[&]{cache.setObserver({&trace,nullptr});});
 refused(s,trace,[&]{cache.end(*s.section);});refused(s,trace,[&]{cache.unlock(*s.section,s.handles[0]);});
 refused(s,trace,[&]{cache.remove(*control,s.handles[0]);});refused(s,trace,[&]{cache.lock(*control,s.handles[0]);});
 refused(s,trace,[&]{uint32_t out=0;cache.insert(*s.section,0xb001,nullptr,1,out);});
 refused(s,trace,[&]{uint32_t out=0;cache.insert(*s.section,0xb001,client.payloads[0].data(),0,out);});
 for(size_t point=0;point<7;++point){s.memory.failAt=s.memory.attempts+point;refused(s,trace,[&]{cache.create("oom",client.service());},true);s.memory.failAt=SIZE_MAX;}
 for(bool nullResult:{false,true}){uint32_t out=0xcafebabe;s.memory.failAt=s.memory.attempts;s.memory.returnNull=nullResult;refused(s,trace,[&]{cache.insert(*s.section,0xb009,client.payloads[0].data(),32,out);},true);s.memory.failAt=SIZE_MAX;s.memory.returnNull=false;require(out==0xcafebabe,"failed native insertion preserves output handle");}
 std::string before=s.fingerprint();bool otherThreadRejected=false;
 std::thread worker([&]{try{cache.begin(*s.section);}catch(const std::invalid_argument&){otherThreadRejected=true;}});worker.join();require(otherThreadRejected&&before==s.fingerprint(),"unsupported worker cannot mutate serialized ownership");++refusals;
 Memory otherMemory;{CacheOwner other(otherMemory);auto* foreign=other.value->create("Extra",client.service());refused(s,trace,[&]{cache.retire(foreign);});}require(otherMemory.active()==0,"foreign cache normally retired");otherMemory.check();
 require(cache.fetch(*s.section,s.handles[0])==nullptr,"no active frame yields no frame payload");
}
void fullWidthAndReuseTests(){
 Memory memory;auto client=std::make_unique<Client>();client->baseId=uintptr_t(client.get());require(client->baseId>UINT32_MAX,"real high native client id");
 {CacheOwner owner(memory);auto& cache=*owner.value;auto* section=cache.create("Extra",client->service());std::array<uint32_t,3> handles{};
  cache.insert(*section,client->baseId,client->payloads[0].data(),32,handles[0]);require(cache.record(handles[0])->clientId==client->baseId,"native full client id retained in actual record");
  require(cache.remove(*section,handles[0])==Cache::RemoveResult::Removed&&client->notices[0].id==client->baseId,"high client id retained through real notification");
  cache.insert(*section,client->baseId+1,client->payloads[1].data(),48,handles[1]);require(handles[1]==0x20001&&cache.record(handles[0])==nullptr,"generation reuse cannot resurrect retired handle");
  cache.begin(*section);cache.fetch(*section,handles[1]);cache.end(*section);require(cache.remove(*section,handles[1])==Cache::RemoveResult::Removed,"second native owner retired");
  cache.insert(*section,client->baseId+2,client->payloads[2].data(),16,handles[2]);require(handles[2]==0x30001&&cache.record(handles[1])==nullptr,"next native generation identity");
  // Scope teardown owns real remaining retirement, without a script clearing
  // record pointers or pretending original model shutdown has been implemented.
 }
 require(memory.active()==0&&client->notices.size()==3&&!client->payloads[2].alive,"native RAII cleanup consumes last real owner");memory.check();
}
int main(int argc,char** argv){try{
 require(argc==2,"native output only, no reference runtime arguments");const auto directory=std::filesystem::canonical(std::filesystem::path(argv[1]).parent_path());require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private native output root");
 Memory memory;auto client=std::make_unique<Client>();auto trace=std::make_unique<Trace>();
 std::ofstream out(argv[1],std::ios::binary),actual(std::string(argv[1])+".actual.bin",std::ios::binary);require(bool(out)&&bool(actual),"native output streams");
 {CacheOwner owner(memory);auto& cache=*owner.value;std::array<Cache::Section*,3> controls{};
  // Three actual native generic sections provide an isolation baseline. These
  // are test-owned empty controls, not implemented original model clients.
  for(unsigned i=0;i<3;++i)controls[i]=cache.create("Control"+std::to_string(i),client->service());
  auto* section=cache.create("OwnedFrame",client->service());Scenario s{cache,memory,*client,section};for(unsigned i=0;i<6;++i)s.frames[i]=section->frameIdentity(i);
  for(unsigned i=0;i<3;++i){cache.insert(*section,0xb001+i,client->payloads[i].data(),client->payloads[i].bytes,s.handles[i]);s.records[i]=cache.record(s.handles[i]);require(s.handles[i]==0x10001+i,"fresh typed generation handles");}
  std::array<std::array<const Cache::Frame*,6>,3> controlFrames{};for(unsigned i=0;i<3;++i)for(unsigned j=0;j<6;++j)controlFrames[i][j]=controls[i]->frameIdentity(j);
  guardTests(s,*trace,controls[0]);s.snapshot(out,0,&actual);cache.setObserver(trace->service());
  cache.begin(*section);require(cache.fetch(*section,s.handles[0])==client->payloads[0].data(),"native A frame fetch");s.snapshot(out,1,&actual);
  refused(s,*trace,[&]{cache.retire(section);});refused(s,*trace,[&]{cache.close();});uint32_t unchanged=0xfaceb00c;refused(s,*trace,[&]{cache.insert(*section,0xb009,client->payloads[0].data(),32,unchanged);});require(unchanged==0xfaceb00c,"active-frame insertion refusal output");
  require(cache.fetch(*section,s.handles[0])==client->payloads[0].data(),"native duplicate A");s.snapshot(out,2,&actual);
  cache.begin(*section);require(cache.fetch(*section,s.handles[1])==client->payloads[1].data(),"native nested B");s.snapshot(out,3,&actual);
  require(cache.fetch(*section,s.handles[0])==client->payloads[0].data(),"native nested duplicate A");s.snapshot(out,4,&actual);
  require(cache.lock(*section,s.handles[2])==client->payloads[2].data(),"native explicit C hold");s.snapshot(out,5,&actual);
  require(cache.fetch(*section,s.handles[2])==client->payloads[2].data(),"native frame plus explicit C");s.snapshot(out,6,&actual);
  const auto before=trace->events.size();cache.end(*section);require(trace->events.size()==before+1,"native inner End has no unlock");s.snapshot(out,7,&actual);
  void* refusedData=reinterpret_cast<void*>(uintptr_t(0xcafebabe));uint32_t refusedBytes=0xdeadbeef;require(cache.remove(*section,s.handles[1],&refusedData,&refusedBytes)==Cache::RemoveResult::Held&&uintptr_t(refusedData)==0xcafebabe&&refusedBytes==0xdeadbeef&&client->notices.empty(),"native held remove preservation");s.snapshot(out,8,&actual);
  cache.end(*section);s.snapshot(out,9,&actual);require(cache.unlock(*section,s.handles[2])==0,"native explicit C last unlock");s.snapshot(out,10,&actual);cache.setObserver({});
  const std::vector<std::pair<unsigned,uint32_t>> wanted{{0,0},{1,s.handles[0]},{1,s.handles[0]},{0,0},{1,s.handles[1]},{1,s.handles[0]},{1,s.handles[2]},{3,0},{3,0},{2,s.handles[2]},{2,s.handles[1]},{2,s.handles[0]},{2,s.handles[2]}};
  require(trace->events.size()==wanted.size(),"actual native method trace length");for(unsigned i=0;i<wanted.size();++i)require(trace->events[i].kind==wanted[i].first&&trace->events[i].handle==wanted[i].second&&trace->events[i].section==section,"actual native outer-only LIFO unlock trace");
  require(cache.remove(*section,s.handles[0])==Cache::RemoveResult::Removed,"native notified A removal");s.snapshot(out,11,&actual);
  void* payload=nullptr;uint32_t bytes=0;require(cache.remove(*section,s.handles[1],&payload,&bytes,false)==Cache::RemoveResult::Removed&&payload==client->payloads[1].data()&&bytes==48&&client->payloads[1].alive&&client->notices.size()==1,"native ownership transfer returns actual payload");client->payloads[1].retire();++client->transfers;s.snapshot(out,12,&actual);
  cache.retire(section);s.section=nullptr;s.snapshot(out,13,&actual);
  for(auto* p:s.records)require(!memory.find(p).active,"native exact record storage retired");for(auto* p:s.frames)require(!memory.find(p).active,"native exact frame storage retired");require(!memory.find(section).active,"native section storage retired");
  for(unsigned i=0;i<3;++i){require(controls[i]->freeCount()==6&&controls[i]->taggedFreeState()==0x60006&&cache.actualUsage(controls[i]).items==0,"native empty controls unchanged");for(unsigned j=0;j<6;++j)require(controls[i]->frameIdentity(j)==controlFrames[i][j],"native control frame identities unchanged");}
  cache.close();require(cache.count()==0,"native close retires all real sections");
 }
 require(memory.active()==0&&client->notices.size()==2&&client->transfers==1,"native all resource/frame/section/cache allocations balanced");memory.check();fullWidthAndReuseTests();
 out.close();actual.close();require(bool(out)&&bool(actual),"native streams closed");require(refusals==28,"all native supported-domain and failure guards executed");
 std::cout<<"{\"records\":3,\"states\":14,\"frame_events\":13,\"client_notifications\":2,\"ownership_transfers\":1,\"native_refusals\":"<<refusals<<",\"fullwidth_ids\":true,\"balanced_storage\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"OWNED_CACHE_FAILURE: "<<e.what()<<'\n';return 1;}}
