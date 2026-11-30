#pragma once
// Test-only authored inspection promoted unchanged from frozen file probe.
#ifndef _WIN64
std::array<uint32_t,256> hashTable;
uint32_t filenameHash(const std::string& s){return hashOwnerSymbolCandidate(s.c_str(),hashTable);}
void inspectFilenames(const Operation& current,std::vector<const void*>& allocations){
 const auto n=uint32_t(filenameNames.size()),tc=capacity(n,3),fc=capacity(n,16);auto* t=manager+0x2c;
 require(n>0&&rd<uint32_t>(t,0)==0&&rd<uint32_t>(t,8)==tc&&rd<uint32_t>(t,12)==0,"symbol allocator controls");
 auto* tree=ptr(rd<uint32_t>(t,4));claim(allocations,tree,size_t(tc)*12);
 require(rd<uint16_t>(t,18)==n&&rd<uint16_t>(t,20)==0xffff&&rd<uint16_t>(t,22)==n-1&&rd<uint32_t>(t,24)==uintptr_t(tree),"symbol count/free/last/cache");
 require(rd<uint8_t>(t,28)==0&&rd<uint8_t>(t,29)==0&&rd<uint16_t>(t,30)==filenameHash(current.filename)&&rd<uint32_t>(t,32)==uintptr_t(current.filename.c_str()),"case-sensitive hash and borrowed query");
 // Independent first-fit arena packing, including every unused poison byte.
 std::vector<std::vector<uint8_t>> expected;std::vector<uint32_t> used,tokens;
 for(const auto& s:filenameNames){auto bytes=(uint32_t(s.size())+4)&~1u;size_t arena=0;for(;arena<expected.size();++arena)if(expected[arena].size()-12-used[arena]>=bytes)break;
  if(arena==expected.size()){expected.emplace_back(std::max(size_t(2048),size_t(bytes)+12),uint8_t(0xa5));used.push_back(0);}
  tokens.push_back(uint32_t(arena)|(used[arena]<<16));auto& data=expected[arena];wr<uint16_t>(data.data(),8+used[arena],uint16_t(filenameHash(s)));std::memcpy(data.data()+10+used[arena],s.c_str(),s.size()+1);used[arena]+=bytes;
 }
 const auto ac=uint32_t(expected.size()),vc=((ac+7)/8)*8;auto* arenas=ptr(rd<uint32_t>(t,36));claim(allocations,arenas,size_t(vc)*4);
 require(rd<uint32_t>(t,40)==vc&&rd<uint32_t>(t,44)==8&&rd<uint32_t>(t,48)==ac&&rd<uint32_t>(t,52)==uintptr_t(arenas),"arena vector five controls");
 for(uint32_t a=0;a<vc;++a){auto raw=rd<uint32_t>(arenas,a*4);if(a>=ac){require(raw==0xa5a5a5a5,"arena pointer poison tail");continue;}auto& e=expected[a];wr<uint32_t>(e.data(),0,uint32_t(e.size()-12));wr<uint32_t>(e.data(),4,used[a]);auto* p=ptr(raw);claim(allocations,p,e.size());require(std::memcmp(p,e.data(),e.size())==0,"whole symbol arena contents including padding/tails");}
 std::vector<uint8_t> seen(n);using Key=std::pair<uint32_t,std::string>;std::function<unsigned(uint32_t,uint32_t,const Key*,const Key*)> walk;
 walk=[&](uint32_t id,uint32_t parent,const Key* low,const Key* high)->unsigned{if(id==0xffff)return 1;require(id<n&&!seen[id],"symbol tree unique reachable ID");seen[id]=1;auto* p=tree+id*12;require(rd<uint16_t>(p,4)==parent&&rd<uint32_t>(p,8)==tokens[id],"symbol tree parent/token identity");Key key{filenameHash(filenameNames[id]),filenameNames[id]};require((!low||*low<key)&&(!high||key<*high),"symbol hash/name tree order");auto l=rd<uint16_t>(p,0),r=rd<uint16_t>(p,2),color=rd<uint16_t>(p,6);require(color<=1,"symbol color");if(!color){require((l==0xffff||(l<n&&rd<uint16_t>(tree+l*12,6)==1))&&(r==0xffff||(r<n&&rd<uint16_t>(tree+r*12,6)==1)),"red symbol children black");}auto a=walk(l,id,low,&key),b=walk(r,id,&key,high);require(a==b,"symbol black height");return a+color;};
 auto root=rd<uint16_t>(t,16);require(root<n&&rd<uint16_t>(tree+root*12,6)==1,"black symbol root");walk(root,0xffff,nullptr,nullptr);for(auto v:seen)require(v==1,"all symbols reachable");for(size_t i=size_t(n)*12;i<size_t(tc)*12;++i)require(tree[i]==0xa5,"symbol tree poison tail");
 auto* files=ptr(rd<uint32_t>(manager,0x64));claim(allocations,files,size_t(fc)*2);require(rd<uint32_t>(manager,0x68)==fc&&rd<uint32_t>(manager,0x6c)==0&&rd<uint32_t>(manager,0x70)==n&&rd<uint32_t>(manager,0x74)==uintptr_t(files),"filename list five controls");for(uint32_t i=0;i<fc;++i)require(rd<uint16_t>(files,i*2)==(i<n?i:0xa5a5),"all filename list active IDs and tail");
 std::memcpy(filenameManager.data(),t,filenameManager.size());
}
#endif
