// TEST ONLY explicit started snapshot; every other full owner check retained.
#pragma once
// Observation-only wire emitter. Does not write original state or substitute
// any constructor/queue/parser/destructor. Must follow the accepted owner checks.
void finalSnapshot(std::ostream& out,unsigned phase,FinalRulesReferenceFixture& f,
                       NativePrivateWorldImageFixture& image,uintptr_t identity){
 auto word=[&](uint32_t n){emit(out,n);};
 auto id=[&](uintptr_t p){if(!p)return 0u;require(p==identity,"observed rules identity");return 1u;};
 auto* object=f.rules;word(phase);word(uint32_t(object!=nullptr));
 if(object){
  require(live(object)&&block(object).size==0x90c&&rd<uint32_t>(object,0)==uintptr_t(f.server.at(0x10506404)),"whole actual inherited owner");
  word(1);word(id(rd<uint32_t>(object,4)));
  text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(object,8))));word(rd<uint32_t>(object,12));
 }
 word(id(rd<uint32_t>(f.server.at(0x10636664),0)));
 auto* service=f.server.at(0x105e46d0);
 require(rd<uint32_t>(service,0)==uintptr_t(f.server.at(0x104e9014)),"genuine service header");word(1);word(rd<uint32_t>(service,4));
 auto buffer=rd<uint32_t>(service,8);require(!buffer||buffer==uintptr_t(f.server.at(0x105ec7b0)),"genuine shared buffer identity");word(uint32_t(buffer!=0));word(rd<uint32_t>(service,12));
 for(unsigned i=0;i<21;++i)word(rd<uint32_t>(f.server.at(0x105da668),i*4));
 word(rd<uint8_t>(f.server.at(0x10638a34),0));
 require(rd<uint8_t>(f.server.at(0x10638a34),0)==1&&rd<uint32_t>(f.server.at(0x10638a44),0)==0&&rd<uint32_t>(f.server.at(0x10638a48),0)==0,"real started state and drained ordinary/empty frame pending heads");word(0);word(0);
 word(rd<uint32_t>(f.server.at(0x105b33c8),12));word(rd<uint32_t>(f.server.at(0x105b33dc),12));
 auto* globalRoot=f.server.at(0x10638418);auto vt=rd<uint32_t>(globalRoot,0);require(vt==uintptr_t(f.server.at(phase==3?0x1044644c:0x1049c31c)),"actual global-system lifecycle class");word(phase==3?2u:1u);word(rd<uint32_t>(globalRoot,4));text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(globalRoot,8))));
 for(unsigned i=0;i<5;++i){auto* b=image.base+0x6297b0+i*0x2554;word(rd<uint32_t>(b,0x2034));word(rd<uint32_t>(b,0x2020));word(rd<uint8_t>(b,0x2048));}
 auto* queue=image.base+0x6297b0+4*0x2554;auto pending=rd<uint32_t>(queue,0x2020);word(pending);
 auto node=rd<uint32_t>(queue,0x2014);for(unsigned i=0;i<pending;++i){bool contained=false;for(const auto& b:blocks){auto begin=uintptr_t(b.bytes.get()+32);if(b.live&&b.size>=20&&uintptr_t(node)>=begin&&uintptr_t(node)-begin<=b.size-20)contained=true;}require(node&&contained,"actual pending node within live pool allocation");auto* p=reinterpret_cast<void*>(uintptr_t(node));word(rd<uint32_t>(p,0));text(out,reinterpret_cast<const char*>(queue+rd<uint32_t>(p,4)));node=rd<uint32_t>(p,16);}require(node==0,"complete pending list");
 word(rd<uint32_t>(f.server.at(0x106383bc),0));
 auto* global=f.server.at(0x10638418);auto count=rd<uint32_t>(global,0x54);require(count<=1,"bounded actual processed entries");word(count);
 auto* rows=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(global,0x48)));auto resolve=reinterpret_cast<const char*(__thiscall*)(void*,uint16_t)>(f.server.at(0x1038a600));
 for(unsigned i=0;i<count;++i){text(out,resolve(static_cast<uint8_t*>(global)+12,rd<uint16_t>(rows,i*12)));text(out,resolve(static_cast<uint8_t*>(global)+12,rd<uint16_t>(rows,i*12+2)));word(rd<uint32_t>(rows,i*12+4));}
 for(auto address:f.controls){auto* c=f.server.at(address);text(out,reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(c,12))));auto* cv=*reinterpret_cast<uintptr_t**>(f.console);auto name=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(c,12)));auto found=reinterpret_cast<void*(__thiscall*)(void*,const char*)>(cv[15])(f.console,name);require(!found||found==c,"actual named control membership");word(uint32_t(found!=nullptr));word(rd<uint32_t>(c,20));auto value=rd<uint32_t>(c,36);word(uint32_t(value!=0));word(rd<uint32_t>(c,40));word(rd<uint32_t>(c,44));word(rd<uint32_t>(c,48));if(value){require(live(reinterpret_cast<void*>(uintptr_t(value))),"observed control owns live string");text(out,reinterpret_cast<const char*>(uintptr_t(value)));}}
 if(!object){word(0);word(0);word(0);}else{
  word(rd<uint32_t>(object,20));word(rd<uint32_t>(object,24));auto n=rd<uint32_t>(object,28);word(n);require(n==1,"bounded live menu");auto* menu=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(object,16)));
  for(unsigned i=0;i<n;++i){auto* m=static_cast<uint8_t*>(menu)+i*20;word(rd<uint32_t>(m,4));word(rd<uint32_t>(m,8));auto items=rd<uint32_t>(m,12);word(items);require(items==1,"bounded live voice item");auto* data=reinterpret_cast<uint8_t*>(uintptr_t(rd<uint32_t>(m,0)));for(unsigned j=0;j<items;++j){word(rd<uint32_t>(data,j*72));word(rd<uint8_t>(data,j*72+4));word(rd<uint8_t>(data,j*72+5));out.write(reinterpret_cast<const char*>(data+j*72+6),64);}}
 }
 word(uint32_t(deliveries.size()));for(const auto& row:deliveries){word(uint32_t(row.size()));for(const auto& arg:row)text(out,arg);}
 word(uint32_t(recordedTexts.size()));for(const auto& value:recordedTexts)text(out,value);word(configOpens);
 if(object){std::vector<uint8_t> extra(static_cast<const uint8_t*>(object)+36,static_cast<const uint8_t*>(object)+0x90c);require(rd<uint32_t>(extra.data(),0x22c-36)==uintptr_t(f.server.at(0x105dd730)),"actual PREGAME descriptor identity");require(rd<uint32_t>(extra.data(),0x45c-36)==uintptr_t(f.server.at(0x105063f4)),"actual final listener interface");wr<uint32_t>(extra.data(),0x22c-36,1);wr<uint32_t>(extra.data(),0x45c-36,2);out.write(reinterpret_cast<const char*>(extra.data()),extra.size());}
 out.write(static_cast<const char*>(f.server.at(0x10665230)),128);out.write(static_cast<const char*>(f.server.at(0x106652b0)),512);word(rd<uint32_t>(f.server.at(0x106654b0),0));
 word(f.crt.tokenizerContinuation?1u:0u);
 guards();f.server.verify();require(bool(out),"reference snapshot write");
}
