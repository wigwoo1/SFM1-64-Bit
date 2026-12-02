// TEST ONLY actual owned map lifecycle with authoritative config/root state.
// TEST ONLY actual native config+final callback composition.
// TEST ONLY genuine initialized derived final owner,all prior full checks retained.
// TEST ONLY actual started config/root policy with full native final/public leaves.
// TEST ONLY mechanically adapted frozen native full-final probe.
#include "source_level_map_lifecycle_candidate.h"
#include "source_cache_resource_section_candidate.h"
#include "source_three_cache_sections_candidate.h"
#include "source_borrowed_root_game_system_dispatch_candidate.h"
#include "source_public_rules_creation_candidate.h"
#include "source_event_definition_files_candidate.h"
#include "unified_final_owned_team_test_fixture.h"
#include <filesystem>
#include <fstream>
#include <iostream>

template<class T>void put(std::ostream& out,T value){out.write(reinterpret_cast<const char*>(&value),sizeof(value));}
void text(std::ostream& out,const std::string& value){put(out,uint32_t(value.size()));out.write(value.data(),value.size());}
struct Memory {
 struct Block {std::unique_ptr<uint64_t[]> storage;size_t bytes,words;bool active;};
 std::vector<Block> blocks;
 void* allocate(size_t bytes){
  require(bytes>0,"positive native allocation");size_t words=(bytes+7)/8+8;auto storage=std::make_unique<uint64_t[]>(words);std::memset(storage.get(),0xaf,words*8);auto* data=reinterpret_cast<uint8_t*>(storage.get())+32;std::memset(data,0xa5,bytes);require(uintptr_t(data)>UINT32_MAX,"fullwidth native allocation");blocks.push_back({std::move(storage),bytes,words,true});return data;
 }
 Block& find(void* p){for(auto& b:blocks)if(reinterpret_cast<uint8_t*>(b.storage.get())+32==p){require(b.active,"live owned buffer");return b;}throw std::runtime_error("unknown owned buffer");}
 void release(void* p){auto& b=find(p);b.active=false;std::memset(p,0xdd,b.bytes);}
 void* reallocate(void* p,size_t bytes){size_t old=find(p).bytes;auto* result=allocate(bytes);std::memcpy(result,p,std::min(old,bytes));release(p);return result;}
 size_t active()const{size_t count=0;for(const auto& b:blocks)count+=size_t(b.active);return count;}
 void check()const{for(const auto& b:blocks){auto* p=reinterpret_cast<const uint8_t*>(b.storage.get());for(size_t i=0;i<b.words*8;++i){if(i<32||i>=32+b.bytes)require(p[i]==0xaf,"native allocation redzones");else if(!b.active)require(p[i]==0xdd,"retired native storage unchanged");}}}
};
struct Files {
 std::filesystem::path root;std::vector<std::string> opened;
 bool read(const std::string& name,std::string& bytes){require(name=="cfg/skill1.cfg"||name=="cfg/listenserver.cfg"||name=="scripts/voicecommands.txt"||name=="cfg/owned_map.cfg"||name=="owned.events","only authored relative inputs");opened.push_back(name);std::ifstream in(root/name,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();}
};
struct EventStorage {
 uintptr_t* allocate(size_t n){return reinterpret_cast<uintptr_t*>(::allocate(n));}
 uintptr_t* reallocate(uintptr_t* p,size_t n){return reinterpret_cast<uintptr_t*>(::resize(p,n));}
 void release(uintptr_t* p){::release(p);}
 uintptr_t wrapperIdentity=0;
 uintptr_t newWrapper(uintptr_t listener,uint32_t mode){auto* p=new(::allocate(sizeof(SourceEventListenerWrapperCandidate))) SourceEventListenerWrapperCandidate{listener,mode};require(uintptr_t(p)>UINT32_MAX,"fullwidth event wrapper");wrapperIdentity=uintptr_t(p);return uintptr_t(p);}
 SourceEventListenerWrapperCandidate& wrapper(uintptr_t p){require(::live(reinterpret_cast<void*>(p)),"live event wrapper");return *reinterpret_cast<SourceEventListenerWrapperCandidate*>(p);}
 void retireWrapper(uintptr_t p){wrapper(p).~SourceEventListenerWrapperCandidate();::release(reinterpret_cast<void*>(p));}
};
using Memberships=SourceEventListenerRegistryCandidate<EventStorage>;
using Cache=SourceCacheResourcesCandidate<Memory>;using Frames=SourceThreeCacheSectionsCandidate<Cache>;using Systems=SourceBorrowedRootGameSystemDispatchCandidate<Memory,Frames>;
using Services=SourceLevelMapServicesCandidate<Systems>;using Rules=SourceInitializedFinalRulesCandidate<Memory,Memberships,decltype(teamManager),Systems>;
struct FinalTeamHost:ManagerHost {void observeTeamResult(int32_t value){require(value>=0,"native default team creation");entryResults.push_back(uint32_t(value));}} finalHost;
void servicesSnapshot(std::ostream& out,unsigned phase,Services& s,Memberships& eventMemberships){
 put(out,phase);for(const auto& value:s.finalControls){put(out,value.stage);put(out,value.capacity);put(out,Rules::floatBits(value.number));put(out,uint32_t(value.integer));text(out,value.stage==1?reinterpret_cast<const char*>(value.bytes.data()):std::string{});}
 const uint32_t cap=phase?8u:0u,count=uint32_t(phase==1||phase==2);auto slots=[&](const auto& v){require(v.capacity==int32_t(cap)&&v.count==count,"actual native event slot controls");if(cap){require(uintptr_t(v.data)>UINT32_MAX&&::live(v.data)&&::block(v.data).size==sizeof(uintptr_t)*8,"fullwidth native event slots");require(v.data[0]==eventMemberships.storage.wrapperIdentity,"same native wrapper identity in all vectors");for(unsigned i=1;i<8;++i)require(v.data[i]==UINT64_C(0xa5a5a5a5a5a5a5a5),"native event unused slot poison");}put(out,cap);put(out,count);};
 slots(eventMemberships.listeners);require(eventMemberships.events.size()==5,"typed event list extent");for(unsigned i=0;i<5;++i){text(out,s.eventSchemas.descriptors[i].name);slots(eventMemberships.events[i]);}if(eventMemberships.storage.wrapperIdentity)require(::live(reinterpret_cast<void*>(eventMemberships.storage.wrapperIdentity))==bool(count),"native wrapper retired on final deletion");::guards();
}
#include "started_public_rules_owned_test_fixture.h"
#include "started_public_rules_owned_observation_fixture.h"
#include "final_rules_init_owned_observation_fixture.h"
#include "level_map_owned_observation_fixture.h"
int main(int argc,char** argv){try{
 require(sizeof(void*)==8&&argc==5&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native64 without original runtime required");
 auto root=std::filesystem::canonical(argv[3]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated canonical disposable root");Files files{root,{}};Memory memory;Memory tableMemory;
 Memory cacheMemory;Cache cache(cacheMemory);std::array<Cache::Section*,3> parts{};for(unsigned i=0;i<3;++i)parts[i]=cache.create("Started"+std::to_string(i),{&cacheMemory,&StartedOwnedObservation::noRetirement});Frames frames(cache,parts);Systems systems(cacheMemory,frames);
 auto services=std::make_unique<Services>(systems);auto& s=*services;auto& e=s.skill.execution;
 require(uintptr_t(services.get())>UINT32_MAX&&uintptr_t(s.buffer.data())>UINT32_MAX&&s.base.service.header>UINT32_MAX,"fullwidth native services and borrowed identities");
 const auto borrowedBuffer=s.buffer;const auto borrowedHeader=s.serviceHeader;
 auto observer=std::make_unique<SourceConfigExecutionCandidate::Command>();auto exec=std::make_unique<SourceConfigExecutionCandidate::Command>();auto module=e.core.registry.allocateModule();
 require(uintptr_t(observer.get())>UINT32_MAX&&uintptr_t(exec.get())>UINT32_MAX,"fullwidth native commands");
 std::vector<std::vector<std::string>> history;std::vector<std::string> diagnostics;

 e.readFile=[&](const std::string& name,std::string& bytes){return files.read(name,bytes);};
 observer->name="owned_observe";observer->owner=module;observer->callback=[&](const auto& args){history.push_back(args);};
 exec->name="exec";exec->owner=module;exec->callback=[&](const auto& args){s.skill.executeConfigWithSuffix(args);};e.core.registry.add(*exec);e.core.registry.add(*observer);
 
 SourceEventDefinitionFilesCandidate definitionFiles;require(definitionFiles.load("owned.events",files)==5,"real native authored event file parse");s.eventSchemas=std::move(definitionFiles.schemas);EventStorage eventStorage;Memberships memberships(s.eventSchemas,eventStorage);memberships.sync();
 registry.install(ownedTeamFactory,"tf_team");stream=order=provided=0;made=randomRequests=entityAllocations=entityReleases=recordRequests=0;clockBytes.fill(0xe7);put<float>(clockBytes.data(),0x0c,0);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);accessBytes.fill(0xd7);for(auto& arena:arenas)arena.fill(0xa5);
 for(auto index:indexOrders[order]){auto* r=recordAt(index);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);edicts[index]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};}
 sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);indexedBindings={};timedEvents={};pending=nullptr;s.records=edicts.data();s.recordCount=edicts.size();s.edicts=s.records;
 StartedOwnedObservation started(cache,parts,s);cache.setObserver({&started,&StartedOwnedObservation::cacheEvent});s.configNode.initialize=&StartedOwnedObservation::initializeConfig;std::ofstream startedOut(std::string(argv[4])+".started.bin",std::ios::binary);require(bool(startedOut),"native started wire opens");started.snapshot(startedOut,0);require(systems.start(),"actual native config startup");started.snapshot(startedOut,1);
 require(verifyOwnedCreationTableStandalone()==13,"native standalone table behavior and admission tests");PublicRulesOwnedFixture publication(s,memory,memberships,files,finalHost,diagnostics,tableMemory);std::ofstream publicationOut(std::string(argv[4])+".publication.bin",std::ios::binary);require(bool(publicationOut),"native publication wire opens");publication.snapshot(publicationOut,0);
 std::unique_ptr<Rules> rules;uintptr_t identity=0;
 std::ofstream serviceOut(std::string(argv[4])+".services.bin",std::ios::binary);std::ofstream teamOut(std::string(argv[4])+".teams.bin",std::ios::binary);for(auto v:{0u,0u,1u})put(teamOut,v);std::ofstream out(argv[4],std::ios::binary);require(bool(out),"wire opens");
 auto snapshot=[&](unsigned phase,std::ostream& wireStream){
  auto word=[&](uint32_t v){put(wireStream,v);};auto id=[&](uintptr_t p){if(!p)return 0u;require(p==identity,"known fullwidth rules identity");return 1u;};
  word(phase);word(uint32_t(bool(rules)));if(rules){require(rules->live&&rules->base.live&&rules->base.root.stage==1,"live inherited native owner");word(1);word(id(rules->base.root.next));text(wireStream,reinterpret_cast<const char*>(rules->base.root.name));word(0);}
  word(id(s.base.currentRules));require(s.base.service.header==uintptr_t(&s.serviceHeader),"native borrowed service header");word(1);word(s.base.service.reserved);require(!s.base.service.buffer||s.base.service.buffer==uintptr_t(s.buffer.data()),"native borrowed buffer identity");word(uint32_t(s.base.service.buffer!=0));word(uint32_t(s.base.service.limit));for(auto v:s.base.bounds)word(v);
  require(s.systems.started()&&!s.systems.ordinaryDeferred()&&!s.systems.frameDeferredIdentity(),"real drained started membership");word(1);word(0);word(0);word(s.systems.count());word(s.systems.count(true));
  word(s.configRoot.stage);require(s.configRoot.next==0,"global-system empty prior chain");word(0);text(wireStream,reinterpret_cast<const char*>(s.configRoot.name));
  require(!e.core.processing&&!e.inConfig,"idle native queue snapshots");for(unsigned i=0;i<5;++i){word(uint32_t(e.core.tick));word(uint32_t(i==4?e.core.pending():0));word(0);}
  word(uint32_t(e.core.pending()));for(auto index:e.core.queue.order()){auto* record=e.core.queue.records[index].get();if(!e.core.consumed.count(record)){word(uint32_t(record->tick));text(wireStream,record->text);}}
  word(uint32_t(s.skill.skill.get()));word(uint32_t(s.skill.entries.size()));for(const auto& v:s.skill.entries){text(wireStream,v.name);text(wireStream,v.map);word(uint32_t(v.state));}
  for(const auto& c:s.controls){text(wireStream,c.name);word(uint32_t(c.registered));word(c.flags);bool live=c.control.stage==1;word(uint32_t(live));word(c.control.capacity);put(wireStream,c.control.number);word(uint32_t(c.control.integer));if(live){require(uintptr_t(c.control.bytes.data())>UINT32_MAX,"fullwidth owned control string");text(wireStream,reinterpret_cast<const char*>(c.control.bytes.data()));}}
  if(!rules){word(0);word(0);word(0);}else{
   auto& v=rules->voices;require(v.data==v.cached&&v.count==1&&v.capacity==2&&memory.find(v.data).bytes==2*sizeof(SourceVoiceCommandMenuCandidate),"native outer vector controls/extent");word(uint32_t(v.capacity));word(uint32_t(v.growSize));word(v.count);
   auto* spare=reinterpret_cast<const uint8_t*>(v.data+1);for(size_t i=0;i<sizeof(*v.data);++i)require(spare[i]==0xa5,"unused native outer slot unchanged");
   for(unsigned i=0;i<v.count;++i){auto& menu=v.data[i];require(menu.data==menu.cached&&menu.count==1&&menu.capacity==1&&memory.find(menu.data).bytes==sizeof(SourceVoiceCommandItemCandidate),"native inner controls/extent");word(uint32_t(menu.capacity));word(uint32_t(menu.growSize));word(menu.count);for(unsigned j=0;j<menu.count;++j){auto& item=menu.data[j];word(uint32_t(item.concept));word(item.showSubtitle);word(item.distanceCheckSubtitle);wireStream.write(item.activity.data(),item.activity.size());}}
  }
  word(uint32_t(history.size()));for(const auto& row:history){word(uint32_t(row.size()));for(const auto& arg:row)text(wireStream,arg);}word(uint32_t(e.recordingHookTexts.size()));for(const auto& value:e.recordingHookTexts)text(wireStream,value);word(e.fileReads);
  if(rules)rules->emitExtra(wireStream);
  for(auto score:s.teamScores)put(wireStream,score);
  for(const auto& name:s.teamNames)wireStream.write(reinterpret_cast<const char*>(name.data()),name.size());
  word(s.teamCount);word(s.tokenizerCalls?1u:0u);
  require(s.buffer==borrowedBuffer&&s.serviceHeader==borrowedHeader,"native borrowed data unchanged");memory.check();require(bool(wireStream),"native snapshot write");
 };
 snapshot(0,out);servicesSnapshot(serviceOut,0,s,memberships);
 for(unsigned invalid=0;invalid<10;++invalid){
 const auto priorFiles=files.opened.size();const auto priorMemory=::liveCount();Rules rejected(s,memory,memberships,teamManager);const auto flagsBefore=s.records[1].flags;
 if(invalid==0)s.clock=1;if(invalid==1)s.maxClients=2;if(invalid==2)s.records[1].flags&=~2u;if(invalid==3)s.preStartNetworkProxyBound=true;if(invalid==4)s.mapName="other_map";if(invalid==5)rejected.teamList[0]='x';if(invalid==6)s.eventSchemas.descriptors[0].name="other_event";if(invalid==7)s.finalControls[0].set("1");if(invalid==8)rejected.base.root.stage=2;if(invalid==9)memberships.events[0].count=1;
 bool refused=false;try{rejected.construct(files,finalHost,[](const std::string&){});}catch(const std::runtime_error&){refused=true;}
 require(refused&&!rejected.live&&!s.base.currentRules&&!s.skill.helperCalls&&e.core.tick==0&&e.core.pending()==0&&memberships.listeners.count==0&&teamManager.count==0&&made==0&&memory.active()==0&&::liveCount()==priorMemory&&files.opened.size()==priorFiles,"unsupported final input rejected before ownership/history/file mutation");
 memberships.events[0].count=0;s.clock=0;s.maxClients=1;s.records[1].flags=flagsBefore;s.preStartNetworkProxyBound=false;s.mapName="owned_map";s.eventSchemas.descriptors[0].name=Rules::eventNames[0];s.finalControls[0].set("0");
 }
 unsigned initializationRejections=0;{Rules fresh(s,memory,memberships,teamManager);bool refused=false;try{fresh.initialize();}catch(const std::invalid_argument&){refused=true;}require(refused&&!fresh.initAttempted&&!fresh.initialized&&!s.base.currentRules&&!s.skill.helperCalls&&memory.active()==0,"unconstructed Init rejected without root/publication/queue/file mutation");++initializationRejections;}
 publication.checkAdmission();constructing=true;rules=publication.create();constructing=false;started.rulesIdentity=uintptr_t(rules.get());started.snapshot(startedOut,2);publication.checkLiveGuards();publication.snapshot(publicationOut,1);publication.query[0]='X';identity=uintptr_t(rules.get());require(identity>UINT32_MAX&&uintptr_t(&rules->base)==identity&&rules->base.root.identity==identity&&s.base.currentRules==identity,"actual fullwidth final factory root");require(memory.active()==2&&s.tokenizerCalls==1&&s.playerLookupCalls==1,"one actual empty recount/free-edict lookup and voice ownership");require(rules->finalReady&&rules->round.deadline23c==0&&s.eventCreateAttempts==2&&memberships.listeners.count==1,"final state, two actual missing-event creates and actual listener registration");require(eventStorage.wrapper(eventStorage.wrapperIdentity).listener==uintptr_t(&rules->listener)&&uintptr_t(&rules->listener)>UINT32_MAX&&eventStorage.wrapper(eventStorage.wrapperIdentity).mode==0,"actual fullwidth final listener published to typed event registry");require(made==4&&randomRequests==8192&&recordRequests==4&&entryResults==std::vector<uint32_t>({0,1,2,3})&&accessorTrace.size()==7,"native four-team factory history");bool earlyRetirementRefused=false;try{s.retire();}catch(const std::runtime_error&){earlyRetirementRefused=true;}require(earlyRetirementRefused&&s.base.currentRules==identity&&s.finalControls[0].stage==1&&s.debugControl.stage==1&&!s.retired&&memory.active()==2,"premature service retirement refuses without consuming live values");snapshot(1,out);servicesSnapshot(serviceOut,1,s,memberships);managerSnapshot(teamOut,0);
 std::ofstream initStates(std::string(argv[4])+".init-states.bin",std::ios::binary),initCalls(std::string(argv[4])+".init-calls.bin",std::ios::binary);require(bool(initStates)&&bool(initCalls),"actual native Init streams open");snapshot(1,initStates);
 ownedInitTrace.reserve(4);rules->setInitObservation(&started,&observeOwnedFinalInit);require(rules->rootNode.initialize==&Rules::initializeRegistered&&uintptr_t(rules->rootNode.initialize)>UINT32_MAX,"actual fullwidth registered derived Init callback");
 require(rules->rootNode.initialize(rules->rootNode.context),"actual native final Init returns after skill/config execution");require(rules->initialized&&rules->initAttempted&&ownedInitTrace.size()==4,"actual full native Init completed");
 for(const auto& row:ownedInitTrace)for(auto value:row)put(initCalls,value);snapshot(2,initStates);initStates.close();initCalls.close();require(bool(initStates)&&bool(initCalls),"native Init streams close");
 {std::ofstream mapStates(std::string(argv[4])+".map-states.bin",std::ios::binary),mapCalls(std::string(argv[4])+".preentity.bin",std::ios::binary);require(bool(mapStates)&&bool(mapCalls),"native map streams open");LevelMapOwnedObservation maps(started,*rules,frames);maps.run(mapStates,mapCalls);mapStates.close();mapCalls.close();require(bool(mapStates)&&bool(mapCalls),"native map streams close");}

 {std::ostringstream before(std::ios::binary|std::ios::out),after(std::ios::binary|std::ios::out);snapshot(2,before);bool refused=false;try{rules->rootNode.initialize(rules->rootNode.context);}catch(const std::invalid_argument&){refused=true;}snapshot(2,after);require(refused&&before.str()==after.str()&&s.skill.helperCalls==2&&s.skill.executorCalls==2&&ownedInitTrace.size()==4,"repeated native Init rejected before replaying side effects");++initializationRejections;}
 s.skill.execute();started.snapshot(startedOut,3);snapshot(2,out);servicesSnapshot(serviceOut,2,s,memberships);publication.snapshot(publicationOut,2);
 rules.reset();started.snapshot(startedOut,4);require(memory.active()==0&&memory.blocks.size()==2,"complete nested native retirement");s.retire();started.snapshot(startedOut,5);systems.close();started.snapshot(startedOut,6);cache.close();cacheMemory.check();require(cacheMemory.active()==0,"native cache/collection storage balanced");startedOut.close();require(bool(startedOut),"native started wire closes");require(s.debugControl.stage==2&&s.restartControl.stage==2,"additional native controls retired");snapshot(3,out);servicesSnapshot(serviceOut,3,s,memberships);publication.snapshot(publicationOut,3);
 require(teamManager.count==0&&timedQueue.count==4,"final deletion preserves external teams/timers");managerSnapshot(teamOut,1);for(unsigned step=0;step<timerOps.size();++step){auto [which,interval]=timerOps[step];managerHost.schedule(states[which],interval);managerSnapshot(teamOut,step+2);}sourceTeamEntityInitializeCandidate(states[0],defaultNames[0],0,managerHost,[](unsigned){});managerSnapshot(teamOut,14);timedQueue.clear();managerSnapshot(teamOut,15);for(unsigned i:{2u,0u,3u,1u})classnameIndex.remove(&indexedBindings[i]);classnameIndex.clear();managerSnapshot(teamOut,16,true);for(actor=0;actor<4;++actor){current=entityAt(actor);require(sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){}),"native external team slot retirement");++entityReleases;}pool.clear();registry.clear();memberships.reset();publication.stop();publication.snapshot(publicationOut,4);publicationOut.close();require(bool(publicationOut),"native publication wire closes");
 require(diagnostics==std::vector<std::string>{"Executing listen server config file"},"native config diagnostic");require(files.opened==std::vector<std::string>{"owned.events","cfg/skill1.cfg","scripts/voicecommands.txt","cfg/listenserver.cfg","cfg/owned_map.cfg","cfg/skill1.cfg"},"real authored file read order");
 require(s.skill.helperCalls==2&&s.skill.executorCalls==3&&e.core.tick==3&&e.core.pending()==0&&e.core.queue.records.empty()&&!s.skill.setting&&s.retired,"native lifetime completion");e.core.registry.unregisterModule(module);require(!exec->registered&&!observer->registered&&!e.core.registry.head,"complete native console retirement");memory.check();::guards();require(::liveCount()==0,"all team/event owned allocations retired");serviceOut.close();teamOut.close();out.close();require(bool(out),"wire closes");
 std::cout<<"{\"passed\":true,\"reference_owner_wire_bytes\":2316,\"teams\":4,\"subscriptions\":5,\"commands_dispatched\":6,\"config_opens\":4,\"recorder_calls\":10,\"unsupported_rejections\":10,\"native_owner_bytes\":"<<sizeof(Rules)<<",\"native_table_bytes\":"<<sizeof(PublicTable)<<",\"public_rejections\":"<<publication.refusals<<",\"table_rejections\":13,\"factory_calls\":"<<publication.creation.factoryCalls<<",\"post_create_calls\":"<<publication.creation.postCreateCalls<<",\"initialization_rejections\":"<<initializationRejections<<"}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
