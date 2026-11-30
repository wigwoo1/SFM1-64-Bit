#include "engine_keyvalues_reference_fixture.h"

void setString(Node root,const char* key,const char* source){
 const std::string before=source?source:"";
#ifndef _WIN64
 using F=void(__thiscall*)(void*,const char*,const char*);reinterpret_cast<F>(0x102536e0)(root,key,source);
#else
 auto* p=find(root,key,true);require(p!=nullptr,"owned string target");p->kind=1;p->text=source?source:"";
#endif
 require((source?std::string(source):std::string())==before,"borrowed source changed");
}
void capture(std::ostream& out,Node root,unsigned scenario,unsigned step){
 std::vector<Node> nodes;
#ifndef _WIN64
 std::vector<const void*> ownedAddresses;
 auto visit=[&](auto&& self,Node p)->void{require(p&&live(p)&&block(p).size==36,"live reference node storage");require(std::find(nodes.begin(),nodes.end(),p)==nodes.end(),"node alias/cycle");nodes.push_back(p);for(auto c=child(p);c;c=peer(c))self(self,c);};visit(visit,root);
#else
 verifyOwned();auto visit=[&](auto&& self,Node p)->void{require(uintptr_t(p)>UINT32_MAX,"owned typed node above4GiB");nodes.push_back(p);for(auto& c:p->children)self(self,&c);};visit(visit,root);
#endif
 emit(out,uint32_t(scenario));emit(out,uint32_t(step));emit(out,uint32_t(nodes.size()));
 for(auto p:nodes){
#ifndef _WIN64
 auto n=name(p);const auto sym=std::find_if(symbols.begin(),symbols.end(),[&](const Symbol& s){return s.name==n&&(rd<uint32_t>(p,0)&0xffffff)==s.ci;});require(sym!=symbols.end()&&rd<uint8_t>(p,3)==uint8_t(sym->cs)&&rd<uint16_t>(p,18)==uint16_t(sym->cs>>8),"real packed name symbols");
 const auto kind=rd<uint8_t>(p,16),escape=rd<uint8_t>(p,17);require(kind<=2&&escape==0&&rd<uint32_t>(p,8)==0&&rd<uint32_t>(p,28)==0,"reference node flags/wide/chain state");require(rd<uint32_t>(p,32)==uint32_t(poison)*0x01010101u,"unwritten reference tail poison");
 const auto value=rd<uint32_t>(p,12);auto* payload=reinterpret_cast<char*>(uintptr_t(rd<uint32_t>(p,4)));std::string content;
 ownedAddresses.push_back(p);if(payload){require(live(payload),"live narrow payload");auto& b=block(payload);require(b.size<=8193&&b.size>0,"narrow payload extent");require(payload[b.size-1]==0&&std::memchr(payload,0,b.size)==payload+b.size-1,"exact terminated owned payload");content.assign(payload,b.size-1);ownedAddresses.push_back(payload);}require(kind!=1||payload!=nullptr,"empty strings still own terminated payload");
 auto index=[&](Node q){if(!q)return uint32_t(0);auto it=std::find(nodes.begin(),nodes.end(),q);require(it!=nodes.end(),"reference link bounds");return uint32_t(it-nodes.begin()+1);};const auto next=index(peer(p)),first=index(child(p));
#else
 const auto& n=p->key;auto kind=uint8_t(p->kind);const auto value=p->bits;const auto& content=p->text;uint32_t next=0,first=0;auto index=[&](Node q){return uint32_t(std::find(nodes.begin(),nodes.end(),q)-nodes.begin()+1);};if(!p->children.empty())first=index(&p->children.front());for(auto parent:nodes)for(size_t i=0;i+1<parent->children.size();++i)if(&parent->children[i]==p)next=index(&parent->children[i+1]);
#endif
 text(out,n);emit(out,uint32_t(kind));emit(out,value);text(out,content);emit(out,next);emit(out,first);
 }
#ifndef _WIN64
 require(ownedAddresses.size()==liveCount(),"every live node/payload reachable");std::sort(ownedAddresses.begin(),ownedAddresses.end(),std::less<const void*>());require(std::adjacent_find(ownedAddresses.begin(),ownedAddresses.end())==ownedAddresses.end(),"exclusive node/payload ownership");
#endif
 guards();require(bool(out),"snapshot stream");++snapshots;
}
int main(int argc,char** argv){try{require(argc==4,"engine/private providers/output");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);table[1]=uintptr_t(&allocateBoundary);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&releaseBoundary);*reinterpret_cast<uint32_t*>(0x1031a6a0)=uint32_t(uintptr_t(&keyValuesSystem));*reinterpret_cast<uint32_t*>(0x1031a4e8)=uint32_t(uintptr_t(&allocatorOwner));const std::vector<uint8_t> before(image.base,image.base+image.size);
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output");const std::string shortText="short",largeText(4096,'x'),nestedText="nested/value // {}";
 for(unsigned scenario=0;scenario<4;++scenario){poison=scenario&1?0:0xa5;auto root=make(scenario<2?"Root":"root");capture(out,root,scenario,0);
 setString(root,"Field",shortText.c_str());capture(out,root,scenario,1);setString(root,"Field",shortText.c_str());capture(out,root,scenario,2);setString(root,"Field",largeText.c_str());capture(out,root,scenario,3);setString(root,"field","");capture(out,root,scenario,4);setString(root,"Field",nullptr);capture(out,root,scenario,5);setString(root,"Field","kept by integer");set(root,"Field",uint32_t(-17));capture(out,root,scenario,6);setString(root,"Field","after integer");capture(out,root,scenario,7);
 find(root,"Branch",true);capture(out,root,scenario,8);setString(find(root,"Branch",false),"Leaf",nestedText.c_str());capture(out,root,scenario,9);setString(root,nullptr,"root text");capture(out,root,scenario,10);setString(find(root,"Branch",false),"Leaf",nullptr);capture(out,root,scenario,11);setString(root,"Field","final");capture(out,root,scenario,12);
#ifndef _WIN64
 dispose(root);require(liveCount()==0,"all node and non-null payload frees balanced");
#else
 verifyOwned();owned.reset();
#endif
 guards();emit(out,uint32_t(scenario));emit(out,uint32_t(13));emit(out,uint32_t(0));++snapshots;}
#ifndef _WIN64
 require(symbols.size()==16&&blocks.size()==60,"actual node/payload allocation totals");image.verify();providers.verify();require(std::memcmp(image.base,before.data(),image.size)==0,"unrelated engine state changed");
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"snapshots\":"<<snapshots<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
