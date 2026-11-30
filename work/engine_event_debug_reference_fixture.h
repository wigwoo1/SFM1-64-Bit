#pragma once
// Test-only genuine static debug ConVar construction. Include the shared
// KeyValues/CRT reference fixture first. No original machine-code arrays.
#ifndef _WIN64
struct EngineEventDebugReferenceFixture {
 inline static EngineEventDebugReferenceFixture* current=nullptr;
 NativePrivateWorldImageFixture& image;EngineCRTReferenceFixture& runtime;
 std::array<unsigned,2> phase{};std::array<uint32_t,2> payload{};
 unsigned initializing=0,registered=0,scanned=0,colorReturns=0,atofCalls=0;
 static constexpr uint32_t address[2]={0x106444f0,0x10644370};
 static constexpr uint32_t init[2]={0x1030d450,0x1030d480};
 static constexpr uint32_t cleanup[2]={0x10317500,0x10317510};
 static constexpr uint32_t names[2]={0x10355610,0x10355654};
 static constexpr uint32_t help[2]={0x10355620,0x1035566c};
 explicit EngineEventDebugReferenceFixture(NativePrivateWorldImageFixture& im,EngineCRTReferenceFixture& crt):image(im),runtime(crt){require(!current,"exclusive debug fixture");current=this;require(rd<uint32_t>(image.base,0x6a7630)==0&&rd<uint32_t>(image.base,0x6a7634)==0,"real untouched pending-list/registration precondition");for(unsigned i=0;i<2;++i)check(i);}
 ~EngineEventDebugReferenceFixture(){current=nullptr;}
 static void observe(unsigned slot,CONTEXT& c){auto& f=*current;auto* stack=reinterpret_cast<const void*>(c.Esp);
  if(slot==0){require(rd<uint32_t>(stack,4)==cleanup[f.initializing],"actual debug cleanup registration");++f.registered;PrivateX86BoundaryObserverFixture::returnCdecl(c);return;}
  if(slot==1){auto* stream=reinterpret_cast<const void*>(uintptr_t(rd<uint32_t>(stack,4)));auto p=rd<uint32_t>(stream,0);require(p==f.payload[f.initializing]&&live(reinterpret_cast<void*>(uintptr_t(p))),"scanf uses actual owned default copy");std::array<uint8_t,32> expected{};wr<uint32_t>(expected.data(),0,p);wr<uint32_t>(expected.data(),4,1);wr<uint32_t>(expected.data(),8,p);wr<uint32_t>(expected.data(),12,0x49);require(std::memcmp(stream,expected.data(),32)==0&&rd<uint32_t>(stack,8)==0x10328148&&rd<uint32_t>(stack,12)==0,"whole genuine input stream/default color format/locale");++f.scanned;}
  else if(slot==2){require(c.Eax==1,"actual zero default scanf returns one conversion");++f.colorReturns;}
  else{require(slot==3&&rd<uint32_t>(stack,4)==f.payload[f.initializing],"actual atof uses owned zero default");++f.atofCalls;}c.EFlags|=0x10000;
 }
 std::array<uint8_t,88> expected(unsigned i)const{std::array<uint8_t,88> a{};if(!phase[i])return a;
  wr<uint32_t>(a.data(),0,phase[i]==1?0x103b6efc:0x103b6cac);wr<uint32_t>(a.data(),4,i?address[0]:0);wr<uint32_t>(a.data(),12,names[i]);wr<uint32_t>(a.data(),16,help[i]);wr<uint32_t>(a.data(),24,0x103b6ed8);wr<uint32_t>(a.data(),28,address[i]);wr<uint32_t>(a.data(),32,0x1031ebfc);wr<uint32_t>(a.data(),36,phase[i]==1?payload[i]:0);wr<uint32_t>(a.data(),40,2);return a;
 }
 void check(unsigned i)const{auto a=expected(i);require(std::memcmp(reinterpret_cast<const void*>(address[i]),a.data(),a.size())==0,"all88debug ConVar bytes/padding/parents/caches");if(phase[i]==1){auto* p=reinterpret_cast<void*>(uintptr_t(payload[i]));require(payload[i]&&live(p)&&block(p).size==2&&rd<uint16_t>(p,0)==0x30,"exact independently owned zero string");}else if(phase[i]==2)require(!live(reinterpret_cast<void*>(uintptr_t(payload[i]))),"debug string retired");}
 void construct(unsigned i){require(i<2&&phase[i]==0&&registered==i&&(!i||phase[0]==1),"original debug initializer order");initializing=i;auto* thread=reinterpret_cast<uint8_t*>(runtime.errorSlot())-8;std::array<uint8_t,532> before{};std::memcpy(before.data(),thread,before.size());const auto count=liveCount();
  // The object itself records the newly allocated payload before sscanf enters.
  PrivateX86BoundaryObserverFixture observer{{0x102de494,0x102f1cbb,0x1024e9d4,0x102df214},[](unsigned slot,CONTEXT& c){if(slot==1){current->payload[current->initializing]=*reinterpret_cast<uint32_t*>(address[current->initializing]+36);}observe(slot,c);}};
  observer.configure(true);reinterpret_cast<void(__cdecl*)()>(init[i])();observer.configure(false);phase[i]=1;check(i);require(liveCount()==count+1,"one real debug string allocation");require(registered==i+1&&scanned==i+1&&colorReturns==i+1&&atofCalls==i+1,"all genuine constructor layers observed");require(rd<uint32_t>(image.base,0x6a7630)==address[i]&&rd<uint32_t>(image.base,0x6a7634)==0,"real pending-list link without registration bypass");require(std::memcmp(thread,before.data(),before.size())==0,"full real CRT record unchanged by debug construction");guards();
 }
 void retire(unsigned i){require(i<2&&phase[i]==1&&(i||phase[1]==2),"debug reverse lifetime");auto count=liveCount();reinterpret_cast<void(__cdecl*)()>(cleanup[i])();phase[i]=2;check(i);require(liveCount()+1==count,"real debug string free");require(rd<uint32_t>(image.base,0x6a7630)==address[1]&&rd<uint32_t>(image.base,0x6a7634)==0,"original pending head retained after global destruction");guards();}
 std::array<uint8_t,88> normalized(unsigned i)const{check(i);auto a=expected(i);if(phase[i]){wr<uint32_t>(a.data(),0,phase[i]);wr<uint32_t>(a.data(),4,i?1:0);wr<uint32_t>(a.data(),12,0xe101+i);wr<uint32_t>(a.data(),16,0xe201+i);wr<uint32_t>(a.data(),24,0xe301);wr<uint32_t>(a.data(),28,i+1);wr<uint32_t>(a.data(),32,0xe401);wr<uint32_t>(a.data(),36,phase[i]==1?0xe501+i:0);}return a;}
 void applyFinal(std::vector<uint8_t>& result)const{require(phase[0]==2&&phase[1]==2,"retired debug variables");for(unsigned i=0;i<2;++i){check(i);auto a=expected(i);std::memcpy(result.data()+address[i]-0x10000000,a.data(),a.size());}wr<uint32_t>(result.data(),0x6a7630,address[1]);}
};
#endif
