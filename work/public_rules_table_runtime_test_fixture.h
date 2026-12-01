#pragma once
// TEST ONLY original-service composition. Include the mechanically adapted
// final reference and its resume-only observation helper before this file.
template<class R,class... A> R publicTableMethod(void* self,unsigned offset,A... args){
 const auto address=rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(self,0))),offset);
 return reinterpret_cast<R(__thiscall*)(void*,A...)>(address)(self,args...);
}
struct PublicRulesCreationTableReference {
 FinalRulesReferenceFixture& f;
 void* container=nullptr;void* tableOwner=nullptr;
 std::array<char,13> query{};
 uint32_t cleanup=0;unsigned publicCalls=0,postCalls=0;
 bool stopped=false;
 inline static PublicRulesCreationTableReference* current=nullptr;
 static void capture(unsigned slot,CONTEXT& c){
  require(current&&slot==0&&!current->cleanup,"single genuine public table cleanup");
  current->cleanup=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);
  require(current->cleanup==0x10318390,"authentic network table cleanup");
  PrivateX86BoundaryObserverFixture::returnCdecl(c);
 }
 explicit PublicRulesCreationTableReference(FinalRulesReferenceFixture& fixture,Providers& providers):f(fixture){
  require(!current&&!f.rules&&rd<uint32_t>(f.server.at(0x10636664),0)==0,"fresh public-creation context");current=this;
  std::memcpy(query.data(),"cTfGaMeRuLeS",13);
  auto error=GetProcAddress(providers.tier,"Error");require(error,"real fatal Error export");f.crt.bind(0x1043c238,uint32_t(uintptr_t(error)));
  const auto initialOwners=liveCount();
  {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},capture};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030fc60)();observer.configure(false);}
  require(rd<uint32_t>(reinterpret_cast<void*>(0x106a77b8),0)==0,"fresh engine interface registry");
  reinterpret_cast<void(__cdecl*)()>(0x1030fc80)();
  int status=-1;container=reinterpret_cast<void*(__cdecl*)(const char*,int*)>(0x10251cf0)("VEngineServerStringTable001",&status);
  require(container==reinterpret_cast<void*>(0x10665658)&&status==0&&rd<uint8_t>(container,4)==0,"genuine acquired closed singleton");
  require(rd<uint32_t>(f.server.at(0x10636850),0)==0,"fresh server rules factory registry");
  reinterpret_cast<void(__cdecl*)()>(f.server.at(0x1042c100))();
  require(rd<uint32_t>(f.server.at(0x10636850),0)==uintptr_t(f.server.at(0x106cd274))&&rd<uint32_t>(f.server.at(0x106cd274),0)==uintptr_t(f.server.at(0x105036d4))&&rd<uint32_t>(f.server.at(0x106cd274),4)==uintptr_t(f.server.at(0x102ffe30))&&rd<uint32_t>(f.server.at(0x106cd274),8)==0,"actual registered CTF factory node");
  f.crt.bind(0x10635cb4,uint32_t(uintptr_t(container)));
  reinterpret_cast<void(__thiscall*)(void*,bool)>(0x101a8fe0)(container,true);
  reinterpret_cast<void(__cdecl*)()>(f.server.at(0x10151950))();
  tableOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(f.server.at(0x10636854),0)));
  reinterpret_cast<void(__thiscall*)(void*,bool)>(0x101a8fe0)(container,false);
  require(tableOwner&&live(tableOwner)&&block(tableOwner).size==64&&liveCount()==initialOwners+4,"whole genuine table creation allocation delta");
 }
 void checkPayload()const{
  require(!stopped&&tableOwner&&live(tableOwner)&&publicTableMethod<int>(tableOwner,0xc)==1,"live single-entry publication");
  require(std::string(publicTableMethod<const char*>(tableOwner,0x24,0))=="classname","genuine public key");
  int length=-1;const auto* payload=publicTableMethod<const uint8_t*>(tableOwner,0x2c,0,&length);
  require(payload&&live(payload)&&block(const_cast<uint8_t*>(payload)).size==13&&length==13&&std::memcmp(payload,"cTfGaMeRuLeS",13)==0,"query spelling and NUL genuinely copied");
  require(payload!=reinterpret_cast<const uint8_t*>(query.data()),"table does not borrow public query buffer");
 }
 void invoke(){
  require(!stopped&&!publicCalls&&!postCalls&&!f.rules&&rd<uint32_t>(f.server.at(0x10636664),0)==0,"fresh successful public-wrapper domain");
  ++publicCalls;reinterpret_cast<void(__cdecl*)(const char*)>(f.server.at(0x10151970))(query.data());
  require(postCalls==1&&f.rules&&live(f.rules)&&rd<uint32_t>(f.server.at(0x10636664),0)==uintptr_t(f.rules),"public creation returned after actual post-create call");checkPayload();
 }
 void snapshot(std::ostream& out,unsigned phase){
  require(phase<5&&stopped==(phase==4),"public table snapshot lifecycle");
  emit(out,uint32_t(phase));emit(out,uint32_t(!stopped));emit(out,uint32_t(rd<uint32_t>(f.server.at(0x10636664),0)!=0));emit(out,uint32_t(postCalls));
  require(rd<uint32_t>(container,0)==(stopped?0x1035d134u:0x1035d5bcu),"actual container lifecycle class");
  require(rd<uint8_t>(container,4)==0&&rd<uint32_t>(f.server.at(0x10636854),0)==uintptr_t(tableOwner),"closed creation window and authentic retained table identity");
  emit(out,uint32_t(stopped?2:1));emit(out,rd<uint32_t>(container,0x1c));emit(out,uint32_t(rd<uint8_t>(container,4)));emit(out,uint32_t(stopped?2:1));
  if(!stopped){
   require(publicTableMethod<void*>(container,0x10,0)==tableOwner&&publicTableMethod<void*>(container,0xc,"GameRulesCreation")==tableOwner,"actual container table identities");
   require(live(tableOwner)&&block(tableOwner).size==64&&rd<uint32_t>(tableOwner,0)==0x1035d32c,"whole genuine table owner");
   auto* nameOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(tableOwner,8)));
   auto* dictOwner=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(tableOwner,0x38)));
   require(live(nameOwner)&&block(nameOwner).size==18&&std::string(static_cast<char*>(nameOwner))=="GameRulesCreation","actual owned table name");
   require(live(dictOwner)&&block(dictOwner).size==36&&rd<uint32_t>(dictOwner,0)==0x1035d88c,"actual owned dictionary");
   std::array<uint8_t,64> bytes{};std::memcpy(bytes.data(),tableOwner,64);wr<uint32_t>(bytes.data(),0,0x701);wr<uint32_t>(bytes.data(),8,0x702);wr<uint32_t>(bytes.data(),0x38,0x703);out.write(reinterpret_cast<const char*>(bytes.data()),64);
   text(out,publicTableMethod<const char*>(tableOwner,4));emit(out,uint32_t(publicTableMethod<int>(tableOwner,0xc)));emit(out,uint32_t(publicTableMethod<int>(tableOwner,0x10)));emit(out,uint32_t(publicTableMethod<int>(tableOwner,0x14)));
   if(phase){checkPayload();text(out,publicTableMethod<const char*>(tableOwner,0x24,0));int length=-1;auto* data=publicTableMethod<const uint8_t*>(tableOwner,0x2c,0,&length);emit(out,uint32_t(length));out.write(reinterpret_cast<const char*>(data),length);}
  }else require(!live(tableOwner)&&rd<uint32_t>(container,0x10)==0&&rd<uint32_t>(container,0x14)==0&&rd<uint32_t>(container,0x1c)==0,"actual container storage retirement");
  guards();f.server.verify();require(bool(out),"public table wire write");
 }
 void stop(){
  require(!stopped&&publicCalls==1&&postCalls==1&&!f.rules&&rd<uint32_t>(f.server.at(0x10636664),0)==0,"rules retired before table cleanup");checkPayload();
  const auto before=liveCount();reinterpret_cast<void(__cdecl*)()>(cleanup)();
  require(liveCount()+7==before&&!live(tableOwner),"actual table cleanup retires all seven retained owners");stopped=true;
 }
};
void invokePublicRulesCreation(FinalRulesReferenceFixture& f){
 require(PublicRulesCreationTableReference::current&&&PublicRulesCreationTableReference::current->f==&f,"actual public fixture receiver");PublicRulesCreationTableReference::current->invoke();
}
void observePublicRulesCreation(unsigned slot,CONTEXT& c){
 auto* fixture=PublicRulesCreationTableReference::current;require(fixture&&!fixture->stopped,"live public-creation observation");
 const auto post=uint32_t(uintptr_t(fixture->f.server.at(0x1002ac90)));
 if(slot==3&&middleObservationPhase==13&&c.Eip==post){
  require(!fixture->postCalls&&fixture->publicCalls==1&&fixture->f.rules&&c.Ecx==uintptr_t(fixture->f.rules),"genuine post-create owner/tailcall");
  fixture->checkPayload();++fixture->postCalls;
  PrivateX86BoundaryObserverFixture::active->entries[3]=0x100acd50;c.Dr3=0x100acd50;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;c.EFlags|=0x10000;return;
 }
 observeMiddleRecorder(slot,c);
 if(middleObservationPhase==13&&!fixture->postCalls){
  PrivateX86BoundaryObserverFixture::active->entries[3]=post;c.Dr3=post;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;
 }
}
