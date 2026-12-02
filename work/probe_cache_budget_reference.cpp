// TEST ONLY real occupied cache-size enforcement; no native implementation here.
#define main acceptedEmptyCacheLifecycleMain
#include "probe_model_cache_empty_lifecycle_reference.cpp"
#undef main
#include <sstream>

struct BudgetPayload {
 std::array<uint8_t,112> storage{};uint32_t bytes=0;bool alive=true;
 explicit BudgetPayload(uint32_t n):bytes(n){storage.fill(0xaf);std::fill(storage.begin()+32,storage.begin()+32+n,uint8_t(0x40+n));}
 void* data(){return storage.data()+32;}
 void check()const{for(unsigned i=0;i<storage.size();++i)require(storage[i]==(i>=32&&i<32+bytes?(alive?uint8_t(0x40+bytes):0xdd):0xaf),"whole authored payload/redzones/retirement state");}
 void retire(){check();require(alive,"single payload retirement");std::fill(storage.begin()+32,storage.begin()+32+bytes,uint8_t(0xdd));alive=false;}
};
std::array<BudgetPayload,3> budgetPayloads{{BudgetPayload(32),BudgetPayload(48),BudgetPayload(16)}};
std::array<uint32_t,3> budgetHandles{};std::array<void*,3> budgetRecords{};
void* budgetData=nullptr;void* budgetSection=nullptr;Module* budgetModule=nullptr;
unsigned budgetPhase=0,budgetNotices=0;std::ostream* budgetCallbackWire=nullptr;
struct BudgetClient{uintptr_t* table;};std::array<uintptr_t,2> budgetClientTable{};BudgetClient budgetClient{budgetClientTable.data()};
std::vector<std::array<uint32_t,3>> budgetNoticeHistory;std::vector<void*> returnedRecordStorage;

void* budgetLookup(unsigned id){return reinterpret_cast<void*(__thiscall*)(void*,uint32_t)>(budgetModule->at(0x10016bf0))(static_cast<uint8_t*>(budgetData)+4,budgetHandles.at(id));}
uint8_t* budgetNode(unsigned id){const auto index=(budgetHandles.at(id)&0xffffu)-1;require(index<rd<uint32_t>(budgetData,0x40),"actual retained generation node index");return reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(budgetData,0x10)))+12*index;}
uint32_t budgetPoolActive(){return rd<uint32_t>(reinterpret_cast<void*>(budgetModule->at(0x1003e668)),0x10);}
std::vector<uint32_t> budgetList(unsigned kind){
 require(kind<3,"actual manager list role");auto* manager=static_cast<uint8_t*>(budgetData)+4;const auto id=rd<uint16_t>(manager,0x44+2*kind);
 auto* headers=reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(manager,0x18)));auto* nodes=reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(manager,0xc)));
 auto index=rd<uint16_t>(headers,10u*id);std::vector<uint32_t> values;
 while(index!=0xffffu){const auto identity=uint32_t(index)+1u;require(index<3&&values.size()<3&&std::find(values.begin(),values.end(),identity)==values.end(),"real acyclic three-record manager list");values.push_back(identity);index=rd<uint16_t>(nodes,12u*index+10);}
 return values;
}
void checkBudgetRecord(unsigned id){
 auto* record=budgetLookup(id);if(!record)return;
 require(record==budgetRecords.at(id)&&rd<uint32_t>(record,0)==uintptr_t(budgetPayloads[id].data())&&rd<uint32_t>(record,4)==budgetPayloads[id].bytes&&rd<uint32_t>(record,8)==0xb001u+id&&rd<uint32_t>(record,12)==uintptr_t(budgetSection)&&rd<uint32_t>(record,16)==budgetHandles[id],"real record/payload/client/section/handle ownership");
 for(unsigned frame=0;frame<6;++frame)require(rd<uint32_t>(record,0x14+4*frame)==UINT32_MAX,"no invented active frame links");
}
void budgetSnapshot(std::ostream& out,unsigned phase){
 emit(out,uint32_t(phase));emit(out,rd<uint32_t>(budgetData,8));emit(out,rd<uint32_t>(budgetData,12));
 for(unsigned at:{0x58u,0x5cu,0x60u,0x64u})emit(out,rd<uint32_t>(budgetData,at));
 emit(out,rd<uint32_t>(budgetSection,4));for(unsigned at:{0x8cu,0x90u,0x94u,0x98u})emit(out,rd<uint32_t>(budgetSection,at));
 emit(out,budgetPoolActive());emit(out,uint32_t(budgetNoticeHistory.size()));
 std::vector<uint32_t> partition;
 for(unsigned kind=0;kind<3;++kind){const auto values=budgetList(kind);emit(out,uint32_t(values.size()));for(auto value:values)emit(out,value);partition.insert(partition.end(),values.begin(),values.end());}
 std::sort(partition.begin(),partition.end());require(partition==std::vector<uint32_t>({1,2,3}),"actual manager partitions account for all retained slots");
 for(unsigned i=0;i<3;++i){checkBudgetRecord(i);budgetPayloads[i].check();auto* node=budgetNode(i);emit(out,uint32_t(budgetLookup(i)!=nullptr));emit(out,uint32_t(budgetPayloads[i].alive));emit(out,uint32_t(rd<uint16_t>(node,2)));emit(out,uint32_t(rd<uint16_t>(node,0)));}
 for(const auto& notice:budgetNoticeHistory)for(auto word:notice)emit(out,word);
 require(rd<uint32_t>(budgetData,0x50)==0&&rd<uint32_t>(budgetData,0x54)==0,"real manager mutex released before public return");
 require(rd<uint32_t>(budgetSection,0xd4)==0x60006,"unused actual frame pool unchanged");for(unsigned i=0;i<32;++i)require(rd<uint32_t>(budgetSection,0xc+4*i)==0,"no manufactured active frames");
 require(bool(out),"budget snapshot wire");
}
bool __fastcall budgetNotify(void* self,void*,const void* request){
 require(self==&budgetClient&&request&&budgetData&&budgetSection&&budgetModule&&budgetCallbackWire,"actual authored eviction client context");
 const auto reason=rd<uint32_t>(request,0),clientId=rd<uint32_t>(request,8),bytes=rd<uint32_t>(request,16);require(reason==1&&clientId>=0xb001&&clientId<=0xb003,"genuine capacity eviction notification reason");const auto id=clientId-0xb001;
 require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(request,4))))=="OwnedBudget"&&rd<uint32_t>(request,12)==uintptr_t(budgetPayloads[id].data())&&bytes==budgetPayloads[id].bytes,"real eviction payload and section name");
 require(!budgetLookup(id)&&rd<uint32_t>(budgetNode(id),4)==0&&rd<uint16_t>(budgetNode(id),2)==2&&rd<uint16_t>(budgetNode(id),0)==0,"real manager invalidates handle and generation before consuming client");
 auto* record=budgetRecords[id];require(rd<uint32_t>(record,0)==uintptr_t(budgetPayloads[id].data())&&rd<uint32_t>(record,12)==uintptr_t(budgetSection)&&rd<uint32_t>(record,16)==budgetHandles[id]&&budgetPayloads[id].alive,"original record and payload still live until client callback returns");
 emit(*budgetCallbackWire,uint32_t(budgetPhase));emit(*budgetCallbackWire,reason);emit(*budgetCallbackWire,clientId);emit(*budgetCallbackWire,bytes);
 emit(*budgetCallbackWire,rd<uint32_t>(budgetData,8));emit(*budgetCallbackWire,rd<uint32_t>(budgetData,12));for(unsigned at:{0x58u,0x5cu,0x60u,0x64u})emit(*budgetCallbackWire,rd<uint32_t>(budgetData,at));
 emit(*budgetCallbackWire,budgetPoolActive());emit(*budgetCallbackWire,uint32_t(rd<uint16_t>(budgetNode(id),2)));emit(*budgetCallbackWire,uint32_t(budgetNoticeHistory.size()));
 budgetPayloads[id].retire();budgetNoticeHistory.push_back({reason,clientId,bytes});++budgetNotices;return true;
}
void __fastcall budgetUnsupportedName(void*,void*){throw std::runtime_error("unverified authored client-name service");}
void observeBudgetPoolReturn(unsigned slot,CONTEXT& context){
 require(slot==0&&budgetModule,"actual record pool-return observer");auto* pointer=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(reinterpret_cast<void*>(context.Esp),4)));require(returnedRecordStorage.size()<3&&std::find(budgetRecords.begin(),budgetRecords.end(),pointer)!=budgetRecords.end(),"exact genuine record storage returned");
 const auto id=unsigned(std::find(budgetRecords.begin(),budgetRecords.end(),pointer)-budgetRecords.begin());require(!budgetPayloads[id].alive&&!budgetLookup(id)&&budgetNoticeHistory.size()==returnedRecordStorage.size()+1,"pool return follows successful notification and actual slot invalidation");returnedRecordStorage.push_back(pointer);context.EFlags|=0x10000;
}
int main(int argc,char** argv){try{
 require(argc==3,"private providers and disposable budget wire");const auto directory=std::filesystem::canonical(argv[1]),output=std::filesystem::absolute(argv[2]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0&&output.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated private D paths");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,fault);require(SetDllDirectoryW(directory.c_str())!=0,"private provider search");stage="normal genuine budget providers";
 Module tier(directory/"tier0.dll"),standard(directory/"vstdlib.dll"),cache(directory/"datacache.dll");factories={cache.factory(),standard.factory()};queries.reserve(256);budgetNoticeHistory.reserve(3);returnedRecordStorage.reserve(3);
 int status=-1;auto* console=factories[1]("VEngineCvar007",&status);require(console&&status==0&&reinterpret_cast<Connect>(vt(console)[0])(console,services),"actual console Connect");
 budgetData=factories[0]("VDataCache003",&status);require(budgetData&&status==0&&uintptr_t(vt(budgetData))==cache.at(0x1002a5bc),"actual data interface");auto* mdl=factories[0]("MDLCache004",&status);require(mdl&&status==0,"actual model interface");
 require(reinterpret_cast<Connect>(vt(budgetData)[0])(budgetData,services)&&reinterpret_cast<Connect>(vt(mdl)[0])(mdl,services),"actual provider Connect");require(reinterpret_cast<Int>(vt(budgetData)[3])(budgetData)==1&&reinterpret_cast<Int>(vt(mdl)[3])(mdl)==1,"actual provider Init");budgetModule=&cache;
 auto* capacityControl=reinterpret_cast<void*>(cache.at(0x1003e5a8));require(rd<uint32_t>(capacityControl,0x1c)==uintptr_t(capacityControl)&&rd<int32_t>(capacityControl,0x30)==32&&std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(capacityControl,0x20))))=="32"&&rd<uint32_t>(budgetData,8)==32u*1024u*1024u,"genuine datacachesize default and Connect-derived capacity");
 auto tierGet=reinterpret_cast<void*(__thiscall*)(void*)>(GetProcAddress(tier.handle,"?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ"));auto tierThread=GetProcAddress(tier.handle,"?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A");require(tierGet&&tierThread,"real current thread slot");const auto thread=unsigned(uintptr_t(tierGet(tierThread)));require(thread<32,"bounded actual slot");
 for(unsigned i=0;i<3;++i){sections[i].object=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(mdl,0xc+4*i)));}
 std::ostringstream modelBefore(std::ios::binary|std::ios::out);snapshot(modelBefore,0,0,budgetData,mdl,thread);require(bool(modelBefore)&&modelBefore.str().size()==172,"genuine model section baseline");
 budgetClientTable={uintptr_t(&budgetNotify),uintptr_t(&budgetUnsupportedName)};std::array<int32_t,4> limits{{-1,-1,0,0}};
 budgetSection=reinterpret_cast<void*(__thiscall*)(void*,void*,const char*,const void*,bool)>(vt(budgetData)[0x30/4])(budgetData,&budgetClient,"OwnedBudget",limits.data(),false);require(budgetSection&&rd<uint32_t>(budgetData,0x7c)==4,"real fourth authored section");
 using Insert=bool(__thiscall*)(void*,uint32_t,void*,uint32_t,uint32_t*);using Fetch=void*(__thiscall*)(void*,uint32_t);using Unlock=uint32_t(__thiscall*)(void*,uint32_t);using Limit=void(__thiscall*)(void*,uint32_t);
 for(unsigned i=0;i<3;++i){require(reinterpret_cast<Insert>(vt(budgetSection)[0x18/4])(budgetSection,0xb001+i,budgetPayloads[i].data(),budgetPayloads[i].bytes,&budgetHandles[i]),"genuine occupied cache insertion");require(budgetHandles[i]==0x10001+i,"actual fresh generation handles");budgetRecords[i]=budgetLookup(i);require(budgetRecords[i],"actual record backing");}
 std::ofstream out(output,std::ios::binary),callbacks(output.string()+".callbacks.bin",std::ios::binary);require(bool(out)&&bool(callbacks),"budget streams open");budgetCallbackWire=&callbacks;budgetSnapshot(out,0);
 {PrivateX86BoundaryObserverFixture observer{{uint32_t(cache.at(0x100016c0)),0,0,0},observeBudgetPoolReturn};observer.configure(true);
  auto state=[&](unsigned phase){budgetPhase=phase;budgetSnapshot(out,phase);};auto set=[&](unsigned phase,uint32_t value){budgetPhase=phase;reinterpret_cast<Limit>(vt(budgetData)[0x20/4])(budgetData,value);budgetSnapshot(out,phase);};
  budgetPhase=1;require(reinterpret_cast<Fetch>(vt(budgetSection)[0x28/4])(budgetSection,budgetHandles[0])==budgetPayloads[0].data(),"actual first explicit hold");state(1);budgetPhase=2;require(reinterpret_cast<Unlock>(vt(budgetSection)[0x2c/4])(budgetSection,budgetHandles[0])==0,"actual last unlock touches eligible order");state(2);
  budgetPhase=3;require(reinterpret_cast<Fetch>(vt(budgetSection)[0x28/4])(budgetSection,budgetHandles[2])==budgetPayloads[2].data(),"actual protected third record");state(3);budgetPhase=4;require(reinterpret_cast<Fetch>(vt(budgetSection)[0x28/4])(budgetSection,budgetHandles[2])==budgetPayloads[2].data(),"actual nested hold");state(4);
  set(5,64);set(6,16);set(7,0);budgetPhase=8;require(reinterpret_cast<Unlock>(vt(budgetSection)[0x2c/4])(budgetSection,budgetHandles[2])==1,"actual nonlast unlock");state(8);set(9,0);
  budgetPhase=10;require(reinterpret_cast<Unlock>(vt(budgetSection)[0x2c/4])(budgetSection,budgetHandles[2])==0,"actual last unlock enforces capacity after releasing hold");state(10);set(11,16);set(12,0);set(13,0);observer.configure(false);
 }
 require(budgetNotices==3&&budgetNoticeHistory==std::vector<std::array<uint32_t,3>>({{1,0xb002,48},{1,0xb001,32},{1,0xb003,16}}),"actual touched order,held protection and notification reasons");
 require(returnedRecordStorage==std::vector<void*>({budgetRecords[1],budgetRecords[0],budgetRecords[2]})&&budgetPoolActive()==0,"all actual record storage returned once after clients");for(const auto& p:budgetPayloads)require(!p.alive,"all client owners retired");
 stage="normal authored section and provider cleanup";reinterpret_cast<void(__thiscall*)(void*,const char*,bool)>(vt(budgetData)[0x34/4])(budgetData,"OwnedBudget",true);require(rd<uint32_t>(budgetData,0x7c)==3,"actual fourth section retired");budgetSection=nullptr;
 std::ostringstream modelAfter(std::ios::binary|std::ios::out);snapshot(modelAfter,0,0,budgetData,mdl,thread);require(modelBefore.str()==modelAfter.str(),"three actual model-owned sections unchanged");
 reinterpret_cast<Void>(vt(mdl)[4])(mdl);reinterpret_cast<Void>(vt(budgetData)[4])(budgetData);reinterpret_cast<Void>(vt(mdl)[1])(mdl);reinterpret_cast<Void>(vt(budgetData)[1])(budgetData);require(rd<uint32_t>(budgetData,0x7c)==0,"actual provider retirement");
 out.close();callbacks.close();require(bool(out)&&bool(callbacks),"budget streams close");cache.verify();standard.verify();tier.verify();cache.unload();reinterpret_cast<Void>(vt(console)[1])(console);standard.unload();tier.unload();require(SetDllDirectoryW(nullptr)!=0,"restore private search path");
 std::cout<<"{\"passed\":true,\"records\":3,\"states\":14,\"evictions\":3,\"callback_states\":3,\"pool_returns\":3,\"model_sections_unchanged\":true}\n";
 }catch(const std::exception& error){std::cerr<<"BUDGET_REFERENCE_FAILED: "<<error.what()<<'\n';TerminateProcess(GetCurrentProcess(),1);return 1;}}
