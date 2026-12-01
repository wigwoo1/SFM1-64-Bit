// TEST ONLY reuse actual registry/table admission and publication checks.
#pragma once
// TEST ONLY: observations and admission tests; production candidates contain
// actual typed registry/table operations and no original ABI emission.
using PublicTableContainer=SourceRulesCreationTableContainerCandidate<Memory>;
using PublicTable=PublicTableContainer::Table;

unsigned verifyOwnedCreationTableStandalone(){
 Memory storage;uintptr_t currentRules=0;PublicTableContainer container(storage,currentRules);
 unsigned refusals=0;
 auto refuse=[&](auto action){const auto active=storage.active(),allocations=storage.blocks.size();bool rejected=false;try{action();}catch(const std::invalid_argument&){rejected=true;}require(rejected&&storage.active()==active&&storage.blocks.size()==allocations,"table admission rejects without allocation mutation");++refusals;storage.check();};
 refuse([&]{container.create("GameRulesCreation",1);});container.openCreation(true);
 refuse([&]{container.create("wrong",1);});refuse([&]{container.create("GameRulesCreation",2);});refuse([&]{container.create("GameRulesCreation",1,1);});refuse([&]{container.create("GameRulesCreation",1,0,1);});refuse([&]{container.create("GameRulesCreation",1,0,0,1);});
 auto* table=container.create("GameRulesCreation",1);require(uintptr_t(table)>UINT32_MAX&&storage.find(table).bytes==sizeof(PublicTable),"guarded fullwidth native table representation");
 refuse([&]{container.create("GameRulesCreation",1);});container.openCreation(false);
 require(container.find("gAmErUlEsCrEaTiOn")==table&&container.find("unknown")==nullptr&&container.get(-1)==nullptr&&container.get(1)==nullptr,"real table lookup and index guards");
 const char value[]="CTFGameRules";
 refuse([&]{table->addString(false,"classname",13,value);});refuse([&]{table->addString(true,"other",13,value);});refuse([&]{table->addString(true,"classname",12,value);});refuse([&]{table->addString(true,"classname",13,nullptr);});
 const char other[]="otherclass00";refuse([&]{table->addString(true,"classname",13,other);});
 std::array<char,13> mutableQuery{};std::memcpy(mutableQuery.data(),value,13);
 require(table->addString(true,"classname",13,mutableQuery.data())==0,"actual native first entry insertion");mutableQuery[0]='X';
 size_t length=0;auto* first=table->userData(0,length);require(length==13&&std::memcmp(first,value,13)==0&&first!=reinterpret_cast<const uint8_t*>(mutableQuery.data()),"actual copied native user data");
 const auto owners=storage.blocks.size();require(table->addString(true,"classname",13,value)==0&&table->userData(0,length)==first&&storage.blocks.size()==owners,"identical native publication preserves actual storage");
 const char mixed[]="cTfGaMeRuLeS";require(table->addString(true,"classname",13,mixed)==0&&table->userData(0,length)!=first,"changed native publication owns fresh data");
 bool firstRetired=false;for(const auto& b:storage.blocks)if(reinterpret_cast<const uint8_t*>(b.storage.get())+32==first)firstRetired=!b.active;
 require(firstRetired&&std::memcmp(table->userData(0,length),mixed,13)==0,"old native payload retired; current bytes exact");
 container.retire();require(storage.active()==0&&container.retired&&container.count()==0&&container.publishedTableIdentity==uintptr_t(table),"complete typed table retirement retains numeric identity only");
 refuse([&]{container.openCreation(true);});storage.check();require(refusals==13,"all standalone table refusal cases ran");return refusals;
}

struct PublicFinalFactory {
 Services& services;Memory& memory;Memberships& memberships;Files& files;FinalTeamHost& host;std::vector<std::string>& diagnostics;
 void validate(){Rules guard(services,memory,memberships,teamManager);guard.requireProfile();}
 std::unique_ptr<Rules> create(){return Rules::create(services,memory,memberships,teamManager,files,host,[&](const std::string& value){diagnostics.push_back(value);});}
};
struct PublicRulesOwnedFixture {
 using Registry=SourceRulesFactoryRegistryCandidate<PublicFinalFactory>;
 Services& s;Memory& memory;Memory& tableMemory;
 PublicFinalFactory factory;Registry registry;Registry::Node node;
 PublicTableContainer tables;SourcePublicRulesCreationCandidate<PublicFinalFactory,Memory> creation;
 PublicTable* tableIdentity=nullptr;std::array<char,13> query{};unsigned refusals=0;
 inline static constexpr char registeredName[]="CTFGameRules";
 PublicRulesOwnedFixture(Services& services,Memory& voiceMemory,Memberships& subscriptions,Files& files,FinalTeamHost& host,std::vector<std::string>& diagnostics,Memory& ownedTableMemory)
  :s(services),memory(voiceMemory),tableMemory(ownedTableMemory),factory{services,voiceMemory,subscriptions,files,host,diagnostics},tables(ownedTableMemory,s.base.currentRules),creation(registry,tables,s.base.currentRules){
  registry.install(node,registeredName,factory);tables.openCreation(true);tableIdentity=tables.create("GameRulesCreation",1);tables.openCreation(false);std::memcpy(query.data(),"cTfGaMeRuLeS",13);
  require(uintptr_t(&registry)>UINT32_MAX&&uintptr_t(&node)>UINT32_MAX&&uintptr_t(&factory)>UINT32_MAX&&uintptr_t(node.name)>UINT32_MAX&&uintptr_t(&tables)>UINT32_MAX&&uintptr_t(tableIdentity)>UINT32_MAX&&uintptr_t(query.data())>UINT32_MAX,"fullwidth rules registry/node/name/factory/table/query identities");
  require(registry.head()==&node&&node.factory==&factory&&!node.next&&node.registered&&registry.find("cTfGaMeRuLeS")==&factory&&registry.find("unknown")==nullptr,"real separate native rules factory registry");
 }
 template<class Action>void refused(Action action){
  auto& execution=s.skill.execution;const auto tickBefore=execution.core.tick;const auto pendingBefore=execution.core.pending();
  const auto voiceOwners=memory.active(),tableOwners=tableMemory.active(),otherOwners=::liveCount(),filesBefore=factory.files.opened.size(),diagnosticsBefore=factory.diagnostics.size();
  const auto helperBefore=s.skill.helperCalls;const auto currentBefore=s.base.currentRules;const auto callsBefore=creation.factoryCalls,postBefore=creation.postCreateCalls;const auto countBefore=tableIdentity?tableIdentity->count():0;
  bool rejected=false;try{action();}catch(const std::exception&){rejected=true;}
  require(rejected&&execution.core.tick==tickBefore&&execution.core.pending()==pendingBefore&&memory.active()==voiceOwners&&tableMemory.active()==tableOwners&&::liveCount()==otherOwners&&factory.files.opened.size()==filesBefore&&factory.diagnostics.size()==diagnosticsBefore&&s.skill.helperCalls==helperBefore&&s.base.currentRules==currentBefore&&creation.factoryCalls==callsBefore&&creation.postCreateCalls==postBefore&&(!tableIdentity||tableIdentity->count()==countBefore),"public guard preserves files/queue/history/owners/publication");
  ++refusals;memory.check();tableMemory.check();::guards();
 }
 void checkAdmission(){
  refused([&]{creation.create("unknown");});refused([&]{creation.create("");});
  std::array<char,12> bad{};std::memcpy(bad.data(),"CTFGameRules",12);reinterpret_cast<unsigned char*>(bad.data())[0]=0x80;refused([&]{creation.create(std::string_view(bad.data(),12));});
  s.base.currentRules=uintptr_t(this);refused([&]{creation.create("CTFGameRules");});s.base.currentRules=0;
  tables.openCreation(true);refused([&]{creation.create("CTFGameRules");});tables.openCreation(false);
  s.clock=1;refused([&]{creation.create("CTFGameRules");});s.clock=0;
  Registry emptyRegistry;SourcePublicRulesCreationCandidate<PublicFinalFactory,Memory> missing(emptyRegistry,tables,s.base.currentRules);refused([&]{missing.create("CTFGameRules");});
  {Memory spare;PublicTableContainer empty(spare,s.base.currentRules);SourcePublicRulesCreationCandidate<PublicFinalFactory,Memory> noTable(registry,empty,s.base.currentRules);refused([&]{noTable.create("CTFGameRules");});require(spare.active()==0,"missing-table guard has no allocation");}
  {Memory spare;PublicTableContainer occupied(spare,s.base.currentRules);occupied.openCreation(true);auto* prior=occupied.create("GameRulesCreation",1);occupied.openCreation(false);prior->addString(true,"classname",13,"CTFGameRules");SourcePublicRulesCreationCandidate<PublicFinalFactory,Memory> present(registry,occupied,s.base.currentRules);const auto* previous=prior->payload.data();refused([&]{present.create("CTFGameRules");});require(prior->payload.data()==previous&&std::memcmp(previous,"CTFGameRules",13)==0,"occupied publication preserved");occupied.retire();require(spare.active()==0,"occupied temporary table retired");spare.check();}
  Registry::Node duplicate;refused([&]{registry.install(duplicate,registeredName,factory);});require(!duplicate.registered&&!duplicate.name&&!duplicate.factory&&!duplicate.next&&registry.head()==&node,"duplicate registry admission preserves both nodes");
  Registry wrongRegistry;Registry::Node wrongNode;refused([&]{wrongRegistry.install(wrongNode,"other",factory);});require(!wrongRegistry.head()&&!wrongNode.registered&&!wrongNode.name&&!wrongNode.factory&&!wrongNode.next,"wrong static registration refused before installation");
  Registry otherRegistry;refused([&]{otherRegistry.install(node,registeredName,factory);});require(!otherRegistry.head()&&registry.head()==&node&&node.registered&&!node.next&&node.factory==&factory&&node.name==registeredName,"borrowed node cannot join two registries");
  tableIdentity->tick=1;refused([&]{creation.create("CTFGameRules");});require(tableIdentity->tick==1,"unsupported table tick preserved");tableIdentity->tick=0;
  tableIdentity->reserved34=1;refused([&]{creation.create("CTFGameRules");});require(tableIdentity->reserved34==1,"unsupported table reserved input preserved");tableIdentity->reserved34=0;
  require(refusals==14,"all new public pre-mutation refusals executed");
 }
 std::unique_ptr<Rules> create(){return creation.create(std::string_view(query.data(),12));}
 void checkPayload()const{
  require(!tables.retired&&tables.get(0)==tableIdentity&&tableIdentity->count()==1,"live typed published table");size_t length=0;auto* data=tableIdentity->userData(0,length);
  require(length==13&&std::memcmp(data,"cTfGaMeRuLeS",13)==0&&uintptr_t(data)>UINT32_MAX&&data!=reinterpret_cast<const uint8_t*>(query.data())&&tableMemory.find(const_cast<uint8_t*>(data)).bytes==13,"fullwidth independently copied original query spelling");
 }
 void checkLiveGuards(){refused([&]{creation.create("CTFGameRules");});refused([&]{tables.retire();});checkPayload();require(refusals==16,"live replacement and service-retirement guards");}
 void snapshot(std::ostream& out,unsigned phase){
  require(phase<5&&tables.retired==(phase==4),"typed public publication lifecycle");
  put(out,uint32_t(phase));put(out,uint32_t(!tables.retired));put(out,uint32_t(s.base.currentRules!=0));put(out,uint32_t(creation.postCreateCalls));
  put(out,uint32_t(tables.retired?2:1));put(out,uint32_t(tables.count()));put(out,uint32_t(tables.creationOpen));
  require(!tables.creationOpen&&tables.publishedTableIdentity==uintptr_t(tableIdentity),"actual current or retained numeric native table identity");put(out,uint32_t(tables.retired?2:1));
  if(!tables.retired){
   auto& table=*tableIdentity;require(table.live&&tableMemory.find(&table).bytes==sizeof(PublicTable)&&uintptr_t(table.name.data())>UINT32_MAX&&uintptr_t(&table.key)>UINT32_MAX,"native table/name/logical dictionary identities");
   require(tables.find("GameRulesCreation")==&table&&table.tableName()=="GameRulesCreation"&&table.callback==0&&table.callbackContext==0,"actual table identity and verified no-callback domain");
   std::array<uint8_t,64> wire{};auto word=[&](size_t at,uint32_t value){std::memcpy(wire.data()+at,&value,4);};
   word(0,0x701);word(4,table.id);word(8,0x702);word(0xc,table.maxEntries);word(0x10,table.entryBits);word(0x14,table.tick);word(0x18,table.lastChangedTick);
   // Canonical reference-only reserved poison bits/bytes. Native flags below
   // remain actual typed values; no native object padding/vtable is read.
   word(0x1c,0xa5a5a5a0u|(table.flags&0x0f));word(0x20,table.flags);word(0x24,table.fixedUserDataSize);word(0x28,table.fixedUserDataBits);word(0x2c,uint32_t(table.callback));word(0x30,uint32_t(table.callbackContext));word(0x34,table.reserved34);word(0x38,0x703);
   out.write(reinterpret_cast<const char*>(wire.data()),wire.size());text(out,std::string(table.tableName()));put(out,uint32_t(table.count()));put(out,table.maxEntries);put(out,table.entryBits);
   if(phase){checkPayload();text(out,std::string(reinterpret_cast<const char*>(table.key.data())));put(out,uint32_t(table.payload.size()));out.write(reinterpret_cast<const char*>(table.payload.data()),table.payload.size());}
  }else require(tableMemory.active()==0&&tables.get(0)==nullptr,"native table completely retired before stale identity observation");
  tableMemory.check();require(bool(out),"native public wire write");
 }
 void stop(){
  require(!s.base.currentRules&&creation.factoryCalls==1&&creation.postCreateCalls==1,"actual final owner gone after exactly one complete public creation");checkPayload();tables.retire();
  require(tableMemory.active()==0,"all native table owners retired");tableMemory.check();
 }
};
