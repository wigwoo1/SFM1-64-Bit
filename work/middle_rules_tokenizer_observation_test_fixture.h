#pragma once
// Resume-only hardware observations. Original tokenizer and player lookup run
// intact. Reuse slot3 after each boundary; slots0..2 retain recorder/file checks.
unsigned middleObservationPhase=0,middleLookupCalls=0;uint32_t middleCopyIdentity=0;
void observeMiddleRecorder(unsigned slot,CONTEXT& c){
 if(slot<3){observeRecorder(slot,c);return;}
 auto* f=MiddleRulesReferenceFixture::current;require(slot==3&&f,"live middle services");
 auto move=[&](uint32_t address){PrivateX86BoundaryObserverFixture::active->entries[3]=address;c.Dr3=address;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;};
 if(middleObservationPhase==0){
  require(c.Eip==uintptr_t(f->server.at(0x103ec50e)),"actual tokenizer entry");auto* stack=reinterpret_cast<void*>(c.Esp);
  require(rd<uint32_t>(stack,0)==uintptr_t(f->server.at(0x1023d9d6)),"whole recount calls actual tokenizer");
  middleCopyIdentity=rd<uint32_t>(stack,4);require(middleCopyIdentity==c.Ebp-0x204,"actual helper local copy identity");
  auto* delimiters=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8)));require(std::string(delimiters)==";","original team separator");
  for(unsigned i=0;i<512;++i)require(rd<uint8_t>(reinterpret_cast<void*>(uintptr_t(middleCopyIdentity)),i)==0,"actual empty copied team buffer");
  require(rd<uint32_t>(f->crt.thread,0x18)==0&&f->crt.tokenizerContinuation==0,"initial genuine server tokenizer state");f->crt.checkThread();
  move(uint32_t(uintptr_t(f->server.at(0x1023d9d6))));middleObservationPhase=1;
 }else if(middleObservationPhase==1){
  require(c.Eip==uintptr_t(f->server.at(0x1023d9d6))&&c.Eax==0,"actual empty tokenizer returns null");
  require(middleCopyIdentity==c.Ebp-0x204&&rd<uint32_t>(f->crt.thread,0x18)==middleCopyIdentity,"only genuine borrowed continuation identity");
  f->crt.tokenizerContinuation=middleCopyIdentity;f->crt.checkThread();move(uint32_t(uintptr_t(f->server.at(0x10261520))));middleObservationPhase=2;
 }else if(middleObservationPhase==2){
  require(c.Eip==uintptr_t(f->server.at(0x10261520))&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==1,"actual maxClients1 player lookup");
  require(rd<uint32_t>(f->clock.data()+32,0x58)==0,"genuine null-edict pre-start input");++middleLookupCalls;
  move(uint32_t(uintptr_t(f->server.at(0x1023da76))));middleObservationPhase=3;
 }else if(middleObservationPhase==3){
  require(c.Eip==uintptr_t(f->server.at(0x1023da76))&&c.Eax==0,"actual null-edict lookup returns null");
  move(0x100acd50);middleObservationPhase=4;
 }else{require(c.Eip==0x100acd50,"actual restored demo writer boundary");observeRecorder(slot,c);return;}
 c.EFlags|=0x10000;
}
