#pragma once
// Full reference field/storage inspection. Requires probe-specific wrapper
// normalization and shared accepted node/CRT services;no original code here.
#ifndef _WIN64
uint8_t* ptr(uint32_t value){return reinterpret_cast<uint8_t*>(uintptr_t(value));}
uint32_t capacity(uint32_t n,uint32_t start){if(!n)return 0;while(start<n)start*=2;return start;}
void claim(std::vector<const void*>& a,const void* p,size_t size){require(p&&live(p)&&block(const_cast<void*>(p)).size==size,"owned allocation extent");require(std::find(a.begin(),a.end(),p)==a.end(),"exclusive allocation ownership");a.push_back(p);}
void checkManager(uint32_t n,bool retired=false){auto expected=emptyManager;std::copy(filenameManager.begin(),filenameManager.end(),expected.begin()+0x2c);wr<uint32_t>(expected.data(),0,retired?0x1033e76c:0x103555ac);
 const auto dc=capacity(n,1);const auto tc=retired?0:capacity(retainedCount,2);const auto dp=rd<uint32_t>(manager,4),tp=rd<uint32_t>(manager,0x7c);
 wr<uint32_t>(expected.data(),4,dp);wr<uint32_t>(expected.data(),8,dc);wr<uint32_t>(expected.data(),0x10,n);wr<uint32_t>(expected.data(),0x14,dp);
 for(size_t at:{0x18u,0x1cu,0x24u,0x28u})wr<uint32_t>(expected.data(),at,rd<uint32_t>(manager,at));
 wr<uint32_t>(expected.data(),0x7c,tp);wr<uint32_t>(expected.data(),0x80,tc);wr<uint32_t>(expected.data(),0x88,rd<uint32_t>(manager,0x88));wr<uint32_t>(expected.data(),0x8c,n);
 wr<uint32_t>(expected.data(),0x90,(!n&&tc)?retainedCount-1:UINT32_MAX);wr<uint32_t>(expected.data(),0x94,tc?retainedCount-1:UINT32_MAX);wr<uint32_t>(expected.data(),0x98,uint32_t(retainedTree));
 require(std::memcmp(manager,expected.data(),expected.size())==0,"all manager fields/padding");require((n?dp!=0:dp==0)&&(tc?tp==retainedTree:tp==0),"storage null/lifetime");
 if(!n)require(rd<uint32_t>(manager,0x88)==UINT32_MAX,"empty dictionary root");
 if(retired&&retainedTree)require(!live(reinterpret_cast<void*>(retainedTree)),"retired dictionary cache opaque identity");
}
std::string registry(std::vector<const void*>& allocations){const auto n=rd<uint32_t>(manager,0x10);require(n<=512,"descriptor count");checkManager(n);auto* ds=ptr(rd<uint32_t>(manager,4));auto* ts=ptr(rd<uint32_t>(manager,0x7c));const auto dc=capacity(n,1),tc=capacity(retainedCount,2);
 if(n)claim(allocations,ds,size_t(dc)*52);if(tc)claim(allocations,ts,size_t(tc)*24);
 std::ostringstream out(std::ios::binary);inspectSlots(out,manager+0x18,allocations,true);
 std::vector<std::string> names(n);std::vector<uint32_t> ids(n,UINT32_MAX);std::vector<uint8_t> visited(n,0);
 for(uint32_t i=0;i<n;++i){const auto* t=ts+i*24;const auto index=rd<uint32_t>(t,20);require(index<n&&ids[index]==UINT32_MAX,"dictionary descriptor bijection");auto* s=ptr(rd<uint32_t>(t,16));require(live(s)&&block(s).size>0&&std::memchr(s,0,block(s).size)==s+block(s).size-1,"exact copied name termination");claim(allocations,s,block(s).size);names[index]=reinterpret_cast<const char*>(s);ids[index]=i;}
 if(n){std::function<unsigned(uint32_t,uint32_t,const std::string*,const std::string*)> walk;
  walk=[&](uint32_t id,uint32_t parent,const std::string* low,const std::string* high)->unsigned{if(id==UINT32_MAX)return 1;require(id<n&&!visited[id],"tree child indices/no cycle");visited[id]=1;const auto* t=ts+id*24;require(rd<uint32_t>(t,8)==parent,"tree parent link");auto key=sourceMaterialPatchLowerCandidate(names[rd<uint32_t>(t,20)]);require((!low||*low<key)&&(!high||key<*high),"strict CI tree order");auto color=rd<uint32_t>(t,12);require(color<=1,"tree color");auto l=rd<uint32_t>(t,0),r=rd<uint32_t>(t,4);if(!color){require((l==UINT32_MAX||(l<n&&rd<uint32_t>(ts+l*24,12)==1))&&(r==UINT32_MAX||(r<n&&rd<uint32_t>(ts+r*24,12)==1)),"red children black");}auto a=walk(l,id,low,&key),b=walk(r,id,&key,high);require(a==b,"tree black height");return a+color;};
  const auto root=rd<uint32_t>(manager,0x88);require(root<n&&rd<uint32_t>(ts+root*24,12)==1,"black dictionary root");walk(root,UINT32_MAX,nullptr,nullptr);for(auto v:visited)require(v==1,"entire dictionary reachable");
 }
 for(size_t i=size_t(n)*52;i<size_t(dc)*52;++i)require(ds[i]==0xa5,"uninitialized descriptor tail");for(size_t i=size_t(n)*24;i<size_t(tc)*24;++i)require(ts[i]==0xa5,"uninitialized dictionary tail");
 emit(out,n);
 for(uint32_t i=0;i<n;++i){auto* d=ds+i*52;std::array<uint8_t,52> expected{};wr<uint32_t>(expected.data(),0,UINT32_MAX);wr<uint32_t>(expected.data(),4,ids[i]);wr<uint32_t>(expected.data(),8,rd<uint32_t>(d,8));for(size_t at:{12u,16u,24u,28u})wr<uint32_t>(expected.data(),at,rd<uint32_t>(d,at));expected[32]=d[32];expected[33]=d[33];expected[34]=expected[35]=0xa5;require(d[32]<=1&&d[33]<=1&&std::memcmp(d,expected.data(),52)==0,"full descriptor fields/padding/listener vector controls");auto fields=extract(ptr(rd<uint32_t>(d,8)),allocations);text(out,names[i]);emit(out,uint32_t(d[32]));emit(out,uint32_t(d[33]));writeNode(out,fields);inspectSlots(out,d+12,allocations,false);}
 return out.str();
}
#endif
