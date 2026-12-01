#include "source_round_rules_candidate.h"
#include <filesystem>
#include <fstream>
#include <iostream>

void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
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
 bool read(const std::string& name,std::string& bytes){require(name=="cfg/skill1.cfg"||name=="cfg/listenserver.cfg"||name=="scripts/voicecommands.txt","only authored relative inputs");opened.push_back(name);std::ifstream in(root/name,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();}
};
using Rules=SourceRoundRulesCandidate<Memory>;
template<class FilesT>void verifyRejectedDomains(FilesT& files){
 auto rejected=[&](int32_t clients,const void* edicts,bool nonempty){
  SourceRoundRulesServicesCandidate services;services.maxClients=clients;services.edicts=edicts;Memory memory;Rules owner(services,memory);if(nonempty)owner.teamList[0]='x';
  bool didReject=false;try{owner.construct(files,[](const std::string&){});}catch(const std::runtime_error&){didReject=true;}
  require(didReject&&!services.base.currentRules&&!services.skill.helperCalls&&memory.active()==0,"out-of-profile input rejected before mutation");services.retire();
 };
 rejected(1,nullptr,true);rejected(2,nullptr,false);rejected(1,reinterpret_cast<const void*>(uintptr_t(1)),false);
 auto roundRejected=[&](unsigned kind){SourceRoundRulesServicesCandidate services;Memory memory;Files local=files;Rules owner(services,memory);if(kind==0)services.clock=1.0f;if(kind==1)services.debugControl.set("1");if(kind==2){SourceEventSchemaDescriptorCandidate schema;schema.name="unsupported";services.eventSchemas.descriptors.push_back(std::move(schema));}if(kind==3)services.preStartNetworkProxyBound=true;bool didReject=false;try{owner.construct(local,[](const std::string&){});}catch(const std::runtime_error&){didReject=true;}require(didReject&&!services.base.currentRules&&!services.skill.helperCalls&&memory.active()==0&&services.eventCreateAttempts==0,"round-specific out-of-profile input rejected before inherited mutation");services.retire();require(services.debugControl.stage==2&&services.restartControl.stage==2,"rejected round controls retire");};
 for(unsigned kind=0;kind<4;++kind)roundRejected(kind);
}
int main(int argc,char** argv){try{
 require(sizeof(void*)==8&&argc==5&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native64 without original runtime required");
 auto root=std::filesystem::canonical(argv[3]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated canonical disposable root");Files files{root,{}};verifyRejectedDomains(files);Memory memory;
 auto services=std::make_unique<SourceRoundRulesServicesCandidate>();auto& s=*services;auto& e=s.skill.execution;
 require(uintptr_t(services.get())>UINT32_MAX&&uintptr_t(s.buffer.data())>UINT32_MAX&&s.base.service.header>UINT32_MAX,"fullwidth native services and borrowed identities");
 const auto borrowedBuffer=s.buffer;const auto borrowedHeader=s.serviceHeader;
 auto observer=std::make_unique<SourceConfigExecutionCandidate::Command>();auto exec=std::make_unique<SourceConfigExecutionCandidate::Command>();auto module=e.core.registry.allocateModule();
 require(uintptr_t(observer.get())>UINT32_MAX&&uintptr_t(exec.get())>UINT32_MAX,"fullwidth native commands");
 std::vector<std::vector<std::string>> history;std::vector<std::string> diagnostics;
 {Rules guards(s,memory);require(!guards.lookupPlayer(0)&&!guards.lookupPlayer(2)&&s.playerLookupCalls==2,"invalid player indices rejected by bounds guards");s.playerLookupCalls=0;}
 e.readFile=[&](const std::string& name,std::string& bytes){return files.read(name,bytes);};
 observer->name="owned_observe";observer->owner=module;observer->callback=[&](const auto& args){history.push_back(args);};
 exec->name="exec";exec->owner=module;exec->callback=[&](const auto& args){s.skill.executeConfigWithSuffix(args);};e.core.registry.add(*exec);e.core.registry.add(*observer);
 std::unique_ptr<Rules> rules;uintptr_t identity=0;
 std::ofstream out(argv[4],std::ios::binary);require(bool(out),"wire opens");
 auto snapshot=[&](unsigned phase){
  auto word=[&](uint32_t v){put(out,v);};auto id=[&](uintptr_t p){if(!p)return 0u;require(p==identity,"known fullwidth rules identity");return 1u;};
  word(phase);word(uint32_t(bool(rules)));if(rules){require(rules->live&&rules->base.live&&rules->base.root.stage==1,"live inherited native owner");word(1);word(id(rules->base.root.next));text(out,reinterpret_cast<const char*>(rules->base.root.name));word(0);}
  word(id(s.base.currentRules));require(s.base.service.header==uintptr_t(&s.serviceHeader),"native borrowed service header");word(1);word(s.base.service.reserved);require(!s.base.service.buffer||s.base.service.buffer==uintptr_t(s.buffer.data()),"native borrowed buffer identity");word(uint32_t(s.base.service.buffer!=0));word(uint32_t(s.base.service.limit));for(auto v:s.base.bounds)word(v);
  word(uint32_t(s.systems.started));require(s.ordinaryDeferred==uintptr_t(&s.configRoot)&&s.configRoot.identity==s.ordinaryDeferred&&s.ordinaryDeferred>UINT32_MAX,"fullwidth distinct global-system pending identity");word(1);word(id(s.systems.deferred));word(s.systems.count);word(s.systems.perFrameCount);
  word(s.configRoot.stage);require(s.configRoot.next==0,"global-system empty prior chain");word(0);text(out,reinterpret_cast<const char*>(s.configRoot.name));
  require(!e.core.processing&&!e.inConfig,"idle native queue snapshots");for(unsigned i=0;i<5;++i){word(uint32_t(e.core.tick));word(uint32_t(i==4?e.core.pending():0));word(0);}
  word(uint32_t(e.core.pending()));for(auto index:e.core.queue.order()){auto* record=e.core.queue.records[index].get();if(!e.core.consumed.count(record)){word(uint32_t(record->tick));text(out,record->text);}}
  word(uint32_t(s.skill.skill.get()));word(uint32_t(s.skill.entries.size()));for(const auto& v:s.skill.entries){text(out,v.name);text(out,v.map);word(uint32_t(v.state));}
  for(const auto& c:s.controls){text(out,c.name);word(uint32_t(c.registered));word(c.flags);bool live=c.control.stage==1;word(uint32_t(live));word(c.control.capacity);put(out,c.control.number);word(uint32_t(c.control.integer));if(live){require(uintptr_t(c.control.bytes.data())>UINT32_MAX,"fullwidth owned control string");text(out,reinterpret_cast<const char*>(c.control.bytes.data()));}}
  if(!rules){word(0);word(0);word(0);}else{
   auto& v=rules->voices;require(v.data==v.cached&&v.count==1&&v.capacity==2&&memory.find(v.data).bytes==2*sizeof(SourceVoiceCommandMenuCandidate),"native outer vector controls/extent");word(uint32_t(v.capacity));word(uint32_t(v.growSize));word(v.count);
   auto* spare=reinterpret_cast<const uint8_t*>(v.data+1);for(size_t i=0;i<sizeof(*v.data);++i)require(spare[i]==0xa5,"unused native outer slot unchanged");
   for(unsigned i=0;i<v.count;++i){auto& menu=v.data[i];require(menu.data==menu.cached&&menu.count==1&&menu.capacity==1&&memory.find(menu.data).bytes==sizeof(SourceVoiceCommandItemCandidate),"native inner controls/extent");word(uint32_t(menu.capacity));word(uint32_t(menu.growSize));word(menu.count);for(unsigned j=0;j<menu.count;++j){auto& item=menu.data[j];word(uint32_t(item.concept));word(item.showSubtitle);word(item.distanceCheckSubtitle);out.write(item.activity.data(),item.activity.size());}}
  }
  word(uint32_t(history.size()));for(const auto& row:history){word(uint32_t(row.size()));for(const auto& arg:row)text(out,arg);}word(uint32_t(e.recordingHookTexts.size()));for(const auto& value:e.recordingHookTexts)text(out,value);word(e.fileReads);
  if(rules)rules->emitExtra(out);
  for(auto score:s.teamScores)put(out,score);
  for(const auto& name:s.teamNames)out.write(reinterpret_cast<const char*>(name.data()),name.size());
  word(s.teamCount);word(s.tokenizerCalls?1u:0u);
  require(s.buffer==borrowedBuffer&&s.serviceHeader==borrowedHeader,"native borrowed data unchanged");memory.check();require(bool(out),"native snapshot write");
 };
 snapshot(0);
 rules=Rules::create(s,memory,files,[&](const std::string& value){diagnostics.push_back(value);});identity=uintptr_t(rules.get());require(identity>UINT32_MAX&&uintptr_t(static_cast<SourceInheritedRulesCandidate<Memory>*>(rules.get()))==identity&&rules->base.root.identity==identity&&s.base.currentRules==identity,"fullwidth actual derived factory owner is published");require(memory.active()==2&&s.tokenizerCalls==1&&s.playerLookupCalls==1,"nested ownership and actual empty recount operations");require(rules->round.state304==1&&rules->round.flag241==1&&rules->round.flag242==1&&rules->round.flag243==1&&Rules::floatBits(rules->round.deadline23c)==0x3dcccccd,"typed PREGAME, reset flags, and rounded deadline");require(uintptr_t(&rules->pregame)>UINT32_MAX&&s.notificationAttempts==1&&s.deliveredNotifications==0&&s.deliveredEvents==0&&s.eventCreateAttempts==1,"fullwidth descriptor, null proxy, no empty-schema delivery");require(s.debugControl.bytes==std::vector<uint8_t>{'0',0}&&s.restartControl.bytes==std::vector<uint8_t>{'0',0},"additional controls use native pending-string lifecycle");snapshot(1);
 s.skill.execute();snapshot(2);
 rules.reset();require(memory.active()==0&&memory.blocks.size()==2,"complete nested native retirement");s.retire();require(s.debugControl.stage==2&&s.restartControl.stage==2,"additional native controls retired");snapshot(3);
 require(diagnostics==std::vector<std::string>{"Executing listen server config file"},"native config diagnostic");require(files.opened==std::vector<std::string>{"cfg/skill1.cfg","scripts/voicecommands.txt","cfg/listenserver.cfg"},"real authored file read order");
 require(s.skill.helperCalls==1&&s.skill.executorCalls==2&&e.core.tick==2&&e.core.pending()==0&&e.core.queue.records.empty()&&!s.skill.setting&&s.retired,"native lifetime completion");e.core.registry.unregisterModule(module);require(!exec->registered&&!observer->registered&&!e.core.registry.head,"complete native console retirement");memory.check();out.close();require(bool(out),"wire closes");
 std::cout<<"{\"passed\":true,\"snapshots\":4,\"commands_dispatched\":3,\"recorder_calls\":5,\"config_opens\":2,\"native_voice_allocations_retired\":2,\"tokenizer_calls\":1,\"null_player_lookups\":1,\"out_of_profile_rejections\":7,\"invalid_index_guards\":2,\"round_deadline_bits\":1036831949,\"empty_event_deliveries\":0,\"round_controls_retired\":2,\"round_event_create_attempts\":1,\"round_specific_rejections\":4,\"delivered_notifications\":0}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
