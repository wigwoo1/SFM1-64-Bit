// TEST ONLY actual native ownership and consuming callback boundaries.
#include "cache_budget_owned_test_fixture.h"
#include <filesystem>
struct BudgetMemory:Memory {
 void* context=nullptr;void(*beforeRelease)(void*,void*)=nullptr;
 void release(void* p){if(beforeRelease)beforeRelease(context,p);Memory::release(p);}
};
using BudgetCache=SourceCacheBudgetResourcesCandidate<BudgetMemory>;
struct BudgetScenario {
 BudgetMemory memory;std::array<Payload,3> payloads{{Payload(32),Payload(48),Payload(16)}};
 BudgetCache* cache=nullptr;BudgetCache::Section* section=nullptr;
 std::array<uint32_t,3> handles{};std::array<const BudgetCache::Record*,3> records{};
 std::vector<Notice> notices;std::vector<unsigned> returned;
 std::ostream& out;std::ostream& callbacks;uintptr_t baseId=0xb001;unsigned phase=0,reentryRefusals=0;
 explicit BudgetScenario(std::ostream& wire,std::ostream& cb,bool high):out(wire),callbacks(cb){
  if(high)baseId=uintptr_t(this);require(uintptr_t(this)>UINT32_MAX&&uintptr_t(&notify)>UINT32_MAX,"native fullwidth client and callable context");
  notices.reserve(3);returned.reserve(3);memory.context=this;memory.beforeRelease=&release;
  cache=new(memory.allocate(sizeof(BudgetCache)))BudgetCache(memory);
 }
 ~BudgetScenario(){if(cache){cache->~BudgetCache();memory.release(cache);}}
 SourceCacheClientCandidate service(){return {this,&notify};}
 uint32_t poolActive(){uint32_t n=0;for(auto* p:records)if(p&&memory.find(p).active)++n;return n;}
 static void release(void* context,void* pointer){
  auto& self=*static_cast<BudgetScenario*>(context);
  for(unsigned id=0;id<3;++id)if(pointer==self.records[id]){
   require(self.memory.find(pointer).active&&!self.payloads[id].alive&&!self.cache->record(self.handles[id]),"real storage release follows payload retirement and invalidation");
   require(self.notices.size()==self.returned.size()+1&&self.notices.back().id==self.baseId+id,"one exact record return after corresponding callback");self.returned.push_back(id+1);
  }
 }
 static void notify(void* context,const SourceCacheNotificationCandidate& n)noexcept{try{
  auto& self=*static_cast<BudgetScenario*>(context);require(context==&self&&self.cache&&self.section&&n.section=="OwnedBudget"&&n.reason==1,"actual owned budget client and reason");
  require(n.clientId>=self.baseId&&n.clientId<self.baseId+3,"fullwidth original native client id");const auto id=unsigned(n.clientId-self.baseId);auto* record=self.records[id];
  require(!self.cache->record(self.handles[id])&&self.cache->generation(id)==2,"authoritative generation invalidation before callback");
  require(self.memory.find(record).active&&self.payloads[id].alive&&record->holds==0&&record->handle==self.handles[id]&&record->section==self.section&&record->clientId==n.clientId&&record->payload==n.payload&&n.payload==self.payloads[id].data()&&n.bytes==self.payloads[id].bytes,"real allocation,record fields,payload remain alive throughout notification");
  require(uintptr_t(record)>UINT32_MAX&&uintptr_t(n.payload)>UINT32_MAX&&uintptr_t(self.section)>UINT32_MAX,"fullwidth actual native resource identities");
  for(unsigned i=0;i<6;++i)require(!record->linked[i]&&!record->next[i],"budget profile has no invented frame links");
  const auto& stats=self.cache->legacyStatistics();const auto& local=self.section->legacyStatistics();
  require(local.bytes==stats.bytes&&local.items==stats.items&&self.cache->actualUsage().bytes==self.cache->managerUsage(),"actual slot ownership agrees with manager usage,legacy accounts separately");
  const auto free=self.cache->slotOrder(2);require(!free.empty()&&free.back()==id+1,"real slot appended to FIFO free queue before notification");
  for(auto word:{uint32_t(self.phase),n.reason,0xb001u+id,n.bytes,self.cache->capacity(),uint32_t(self.cache->managerUsage()),stats.bytes,stats.items,stats.lockedBytes,stats.lockedItems,self.poolActive(),uint32_t(self.cache->generation(id)),uint32_t(self.notices.size())})emit(self.callbacks,word);
  bool refused=false;try{self.cache->setCapacity(0);}catch(const std::invalid_argument&){refused=true;}require(refused,"mutating callback reentry explicitly refused");++self.reentryRefusals;
  self.payloads[id].retire();self.notices.push_back({n.reason,n.clientId,n.bytes});self.memory.check();
 }catch(const std::exception& error){std::cerr<<"NATIVE_BUDGET_CLIENT_FAILURE: "<<error.what()<<'\n';ExitProcess(96);}}
 void snapshot(unsigned step){
  phase=step;const auto& stats=cache->legacyStatistics();const auto& local=section->legacyStatistics();
  for(auto word:{uint32_t(phase),cache->capacity(),uint32_t(cache->managerUsage()),stats.bytes,stats.items,stats.lockedBytes,stats.lockedItems,section->changes(),local.bytes,local.items,local.lockedBytes,local.lockedItems,poolActive(),uint32_t(notices.size())})emit(out,word);
  std::vector<uint32_t> partition;
  for(unsigned kind=0;kind<3;++kind){const auto order=cache->slotOrder(kind);emit(out,uint32_t(order.size()));for(auto id:order){emit(out,id);partition.push_back(id);}}
  std::sort(partition.begin(),partition.end());require(partition==std::vector<uint32_t>({1,2,3}),"all actual native slots partitioned exactly once");
  for(unsigned i=0;i<3;++i){auto* record=cache->record(handles[i]);payloads[i].check();emit(out,uint32_t(record!=nullptr));emit(out,uint32_t(payloads[i].alive));emit(out,uint32_t(cache->generation(i)));emit(out,uint32_t(record?record->holds:0));
   if(record){require(record==records[i]&&record->section==section&&record->payload==payloads[i].data()&&record->clientId==baseId+i&&record->bytes==payloads[i].bytes&&memory.find(record).active,"actual retained record ownership");for(unsigned j=0;j<6;++j)require(!record->linked[j]&&!record->next[j],"no active record frame links");}
  }
  for(const auto& n:notices){emit(out,n.reason);emit(out,uint32_t(0xb001+n.id-baseId));emit(out,n.bytes);}
  require(section->taggedFreeState()==0x60006&&cache->managerUsage()==cache->actualUsage().bytes,"unchanged frame pool and actual manager ownership");for(unsigned i=0;i<32;++i)require(!section->frame(i),"unused native frames remain inactive");
  memory.check();require(bool(out),"native budget state stream");
 }
 void set(unsigned step,uint32_t value){phase=step;cache->setCapacity(value);snapshot(step);}
 void run(){
  std::array<BudgetCache::Section*,3> controls{};std::array<std::array<const BudgetCache::Frame*,6>,3> frames{};
  for(unsigned i=0;i<3;++i){controls[i]=cache->create("Control"+std::to_string(i),service());for(unsigned j=0;j<6;++j)frames[i][j]=controls[i]->frameIdentity(j);}
  section=cache->create("OwnedBudget",service());for(unsigned i=0;i<3;++i){cache->insert(*section,baseId+i,payloads[i].data(),payloads[i].bytes,handles[i]);records[i]=cache->record(handles[i]);require(handles[i]==0x10001+i,"fresh native slot generations");}snapshot(0);
  phase=1;require(cache->lock(*section,handles[0])==payloads[0].data(),"actual first lock");snapshot(1);phase=2;require(cache->unlock(*section,handles[0])==0,"actual first last unlock");snapshot(2);
  phase=3;require(cache->lock(*section,handles[2])==payloads[2].data(),"actual protected record lock");snapshot(3);phase=4;require(cache->lock(*section,handles[2])==payloads[2].data(),"actual nested hold");snapshot(4);
  set(5,64);set(6,16);set(7,0);phase=8;require(cache->unlock(*section,handles[2])==1,"nonlast unlock preserves protected owner");snapshot(8);set(9,0);
  phase=10;require(cache->unlock(*section,handles[2])==0,"last unlock safely returns after actual record destruction");snapshot(10);set(11,16);set(12,0);set(13,0);
  require(returned==std::vector<unsigned>({2,1,3})&&notices.size()==3&&reentryRefusals==3&&!poolActive(),"all real records retired once in observed order");
  // Explicitly unsupported pressure admission preserves owner/output state.
  const auto before=memory.active();uint32_t unchanged=0xcafebabe;bool rejected=false;Payload extra(8);
  try{cache->insert(*section,baseId+10,extra.data(),extra.bytes,unchanged);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected&&unchanged==0xcafebabe&&memory.active()==before&&cache->managerUsage()==0&&notices.size()==3&&cache->slotOrder(2)==returned&&extra.alive,"constrained insertion refuses before effects");extra.check();
  cache->retire(section);section=nullptr;require(cache->count()==3,"authored budget section retired independently");
  for(unsigned i=0;i<3;++i){const auto& s=controls[i]->legacyStatistics();require(s.bytes==0&&s.items==0&&s.lockedBytes==0&&s.lockedItems==0&&controls[i]->changes()==0&&controls[i]->taggedFreeState()==0x60006&&cache->actualUsage(controls[i]).items==0,"generic empty control sections unchanged");for(unsigned j=0;j<6;++j)require(controls[i]->frameIdentity(j)==frames[i][j],"actual control frame identity unchanged");}
  cache->close();cache->~BudgetCache();memory.release(cache);cache=nullptr;require(memory.active()==0,"all native record,frame,section and cache storage retired");memory.check();
 }
};
int main(int argc,char** argv){try{
 require(sizeof(void*)==8&&argc==3,"native output and low/high client-id profile only");const auto output=std::filesystem::absolute(argv[1]);require(output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable native output");
 const std::string profile=argv[2];require(profile=="low"||profile=="high","explicit scalar or fullwidth client id profile");std::ofstream out(output,std::ios::binary),callbacks(output.string()+".callbacks.bin",std::ios::binary);require(bool(out)&&bool(callbacks),"native budget streams open");
 auto scenario=std::make_unique<BudgetScenario>(out,callbacks,profile=="high");scenario->run();out.close();callbacks.close();require(bool(out)&&bool(callbacks),"native budget streams close");
 std::cout<<"{\"passed\":true,\"records\":3,\"states\":14,\"evictions\":3,\"callback_states\":3,\"record_returns\":3,\"fullwidth_contexts\":true,\"balanced_storage\":true,\"reentry_refusals\":3,\"pressure_admission_refusals\":1}\n";
 }catch(const std::exception& error){std::cerr<<"NATIVE_BUDGET_FAILURE: "<<error.what()<<'\n';return 1;}}
