#pragma once
// TEST ONLY named extraction from the accepted owner preflight.
// Frozen executable and source stay unchanged; no renamed-main inclusion.
namespace StartupOwnerReferenceParts {
const std::array<unsigned,6> callbackOffsets{{0x30,0x44,0x58,0x6c,0x80,0x94}};
const std::array<unsigned,6> callbackIds{{113,332,331,304,702,1201}};
const std::array<uint32_t,6> callbackMethods{{0x10083a50,0x10083b40,0x10083b90,0x10083c00,0x10083c90,0x101b3b10}};
HMODULE steam=nullptr;unsigned registered=0,unregistered=0,inits=0,initReturns=0,clients=0,clientReturns=0,shutdowns=0,captured=0;std::array<uint32_t,2> cleanups{};
enum class CallbackPhase {Idle,RegisterReturn,UnregisterReturn,InitReturn,ClientReturn};CallbackPhase callbackPhase=CallbackPhase::Idle;unsigned pendingCallback=0;uint32_t clientEntry=0;
void fourth(CONTEXT& c,uint32_t point){auto* f=PrivateX86BoundaryObserverFixture::active;f->entries[3]=point;c.Dr3=point;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;}
void captureOwners(unsigned slot,CONTEXT& c){const uint32_t expected[]={0x10314da0,0x10318b70};require(slot==0&&captured<2&&rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4)==expected[captured],"actual ordered app/reporting destructor registration");cleanups[captured]=expected[captured];++captured;PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void observeCallbacks(unsigned slot,CONTEXT& c){const auto* stack=reinterpret_cast<const uint32_t*>(c.Esp);
 if(c.Eip==0x102de494){captureOwners(0,c);return;}
 if(slot==0||slot==1){const auto pointer=stack[1];require(pointer>=0x104c4c18&&pointer<0x104c4cc0,"real callback belongs to actual app owner");const auto offset=pointer-0x104c4c18;auto found=std::find(callbackOffsets.begin(),callbackOffsets.end(),offset);require(found!=callbackOffsets.end()&&callbackPhase==CallbackPhase::Idle,"declared actual callback offset/lifetime");pendingCallback=unsigned(found-callbackOffsets.begin());
  if(slot==0){require(pendingCallback==registered&&stack[2]==callbackIds[pendingCallback],"real six callback registrations/IDs in constructor order");++registered;callbackPhase=CallbackPhase::RegisterReturn;}
  else{require(pendingCallback==5-unregistered,"real callbacks removed in reverse order");++unregistered;callbackPhase=CallbackPhase::UnregisterReturn;}
  fourth(c,stack[0]);
 }else if(slot==2){if(stack[0]==0x100839cb){require(callbackPhase==CallbackPhase::Idle,"real init lifetime phase");++inits;callbackPhase=CallbackPhase::InitReturn;fourth(c,stack[0]);}else{require(stack[0]==0x10083d2b,"real app cleanup SteamAPI_Shutdown caller");++shutdowns;}}
 else if(callbackPhase!=CallbackPhase::Idle){auto* object=reinterpret_cast<uint8_t*>(uintptr_t(0x104c4c18+callbackOffsets[pendingCallback]));switch(callbackPhase){
   case CallbackPhase::RegisterReturn:require(rd<uint32_t>(object,8)==callbackIds[pendingCallback]&&(object[4]&1)!=0,"actual API publishes callback ID/registered flag");break;
   case CallbackPhase::UnregisterReturn:require((object[4]&1)==0,"actual API clears callback registered flag");break;
   case CallbackPhase::InitReturn:require(c.Eax==0,"admitted genuine unavailable Steam init,not a substituted return");++initReturns;break;
   case CallbackPhase::ClientReturn:require(c.Eax==0,"genuine unavailable SteamClient,not injected interface");++clientReturns;break;
   default:require(false,"callback phase");}
  callbackPhase=CallbackPhase::Idle;fourth(c,clientEntry);
 }else if(stack[0]==0x10083780){++clients;callbackPhase=CallbackPhase::ClientReturn;fourth(c,stack[0]);}
 c.EFlags|=0x10000;
}
void verifyApp(bool active,bool retired){std::array<uint8_t,172> expected{};for(size_t i=0;i<6;++i){const auto at=callbackOffsets[i];wr<uint32_t>(expected.data(),at,0x10333bc0+uint32_t(i)*16);expected[at+4]=retired?0:1;wr<uint32_t>(expected.data(),at+8,callbackIds[i]);wr<uint32_t>(expected.data(),at+12,0x104c4c18);wr<uint32_t>(expected.data(),at+16,callbackMethods[i]);}expected[0xa8]=uint8_t(active);require(std::memcmp(reinterpret_cast<void*>(0x104c4c18),expected.data(),expected.size())==0,"entire independent172byte actual Steam callback owner");}
std::vector<void*> reportingOwners;
void reportingSnapshot(std::ostream& out,unsigned step){emit(out,step);for(unsigned phase=0;phase<4;++phase){const auto* owner=reinterpret_cast<uint8_t*>(0x1066db48);const auto count=rd<uint32_t>(owner,phase*4);auto* vector=owner+16+phase*20;const auto size=rd<uint32_t>(vector,12),capacity=rd<uint32_t>(vector,4);auto* data=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(vector,0)));require(count==size&&count<16,"actual reporting phase count/vector agreement");if(size){require(live(data)&&block(data).size==capacity*4&&capacity==8&&rd<uint32_t>(vector,8)==0&&rd<uint32_t>(vector,16)==uintptr_t(data),"genuine reporting vector extent/growth/published identity");if(std::find(reportingOwners.begin(),reportingOwners.end(),data)==reportingOwners.end())reportingOwners.push_back(data);}else require(!data&&!capacity&&!rd<uint32_t>(vector,8)&&!rd<uint32_t>(vector,16),"untouched empty reporting phase");emit(out,count);
  for(unsigned i=0;i<count;++i){auto* record=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(data,i*4)));require(live(record)&&block(record).size==28,"real reporting label record owner,not executable callback");if(std::find(reportingOwners.begin(),reportingOwners.end(),record)==reportingOwners.end())reportingOwners.push_back(record);text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(record,0))));text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(record,4))));emit(out,rd<int32_t>(record,8));emit(out,rd<uint32_t>(record,12));emit(out,uint32_t(rd<uint8_t>(record,16)));require(rd<uint32_t>(record,20)==0&&rd<uint32_t>(record,24)==0,"report record unused timing fields remain0");auto* bytes=static_cast<uint8_t*>(record);require(bytes[17]==0xa5&&bytes[18]==0xa5&&bytes[19]==0xa5,"report record padding retains allocator pattern");}
 }}
}
