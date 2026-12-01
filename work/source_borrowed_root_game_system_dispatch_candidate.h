// New explicit BORROWED-root policy. Root,Node,context,name,Memory/cache
// must remain live until explicit retirement/close. Node owns no root;
// borrowed config/final owner fields are the sole authoritative state.
// Fresh roots only: no preconstructed-root adoption or implicit reset.
#pragma once
#include "source_game_system_growth_candidate.h"
#include <cstring>
#include <new>
#include <thread>
#include <vector>

// Mixed ordinary/per-frame root membership and cache-bracketed dispatch.
// Callback contexts and nodes are borrowed until explicit retirement; this is
// not the final-rules constructor or a complete CGlobalState payload port.
template<class Memory,class CacheFrames>class SourceBorrowedRootGameSystemDispatchCandidate {
public:
 struct Node {
  SourceRootGameSystemCandidate& root;Node* next=nullptr;bool perFrame=false;
  explicit Node(SourceRootGameSystemCandidate& borrowed):root(borrowed){}
  Node(const Node&)=delete;Node& operator=(const Node&)=delete;
  Node(Node&&)=delete;Node& operator=(Node&&)=delete;
 private:
  const SourceBorrowedRootGameSystemDispatchCandidate* registrar=nullptr;
  friend class SourceBorrowedRootGameSystemDispatchCandidate;
 public:
  void* context=nullptr;bool(*initialize)(void*)=nullptr;void(*preEntity)(void*)=nullptr;
 };
private:
 struct Buffers {
  Memory& memory;std::vector<uintptr_t*> owned;
  explicit Buffers(Memory& service):memory(service){}
  uintptr_t* allocate(size_t bytes){auto* p=static_cast<uintptr_t*>(memory.allocate(bytes));if(!p)throw std::bad_alloc();try{owned.push_back(p);}catch(...){memory.release(p);throw;}return p;}
  void release(uintptr_t* p){auto found=std::find(owned.begin(),owned.end(),p);if(found==owned.end())throw std::invalid_argument("owned membership buffer required");memory.release(p);owned.erase(found);}
  uintptr_t* reallocate(uintptr_t* p,size_t bytes){auto* q=allocate(bytes);returnCopy(p,q,bytes);return q;}
  // Growth callers provide the old extent explicitly below via oldBytes.
  size_t oldBytes=0;
  void returnCopy(uintptr_t* p,uintptr_t* q,size_t bytes){if(!oldBytes||oldBytes>bytes)throw std::invalid_argument("known membership growth extent required");std::memcpy(q,p,oldBytes);}
  ~Buffers(){for(auto* p:owned)memory.release(p);}
 } buffers;
 SourceGameSystemGrowingMembershipCandidate<Buffers> storage;
 CacheFrames& frames;std::vector<Node*> nodes;
 Node* ordinaryHead=nullptr;Node* frameHead=nullptr;
 uintptr_t ordinaryIdentity=0,frameIdentity=0;bool closed=false,dispatching=false;std::thread::id ownerThread=std::this_thread::get_id();
 void admission()const{if(std::this_thread::get_id()!=ownerThread||closed||dispatching)throw std::invalid_argument("live idle owner-thread game-system service required");}
 Node& lookup(uintptr_t identity)const{for(auto* node:nodes)if(node->root.identity==identity)return *node;throw std::invalid_argument("registered live game-system identity required");}
 void reserveFor(uint32_t primary,uint32_t secondary){
  if(primary>INT32_MAX||secondary>INT32_MAX)throw std::length_error("membership capacity overflow");
  auto* p=storage.slots;auto* q=storage.perFrame;auto pc=storage.capacity,qc=storage.perFrameCapacity;
  try{if(primary>uint32_t(pc)){buffers.oldBytes=size_t(pc)*sizeof(uintptr_t);growRecoveredStorageCandidate(p,pc,0,int32_t(primary)-pc,8,buffers);}if(secondary>uint32_t(qc)){buffers.oldBytes=size_t(qc)*sizeof(uintptr_t);growRecoveredStorageCandidate(q,qc,0,int32_t(secondary)-qc,8,buffers);}}
  catch(...){if(p!=storage.slots)buffers.release(p);if(q!=storage.perFrame)buffers.release(q);throw;}
  if(p!=storage.slots)buffers.release(storage.slots);if(q!=storage.perFrame)buffers.release(storage.perFrame);
  storage.slots=p;storage.perFrame=q;storage.capacity=pc;storage.perFrameCapacity=qc;
 }
 void append(Node& node){
  reserveFor(storage.count+1,storage.perFrameCount+uint32_t(node.perFrame));storage.slots[storage.count++]=node.root.identity;if(node.perFrame)storage.perFrame[storage.perFrameCount++]=node.root.identity;
 }
public:
 SourceBorrowedRootGameSystemDispatchCandidate(Memory& memory,CacheFrames& scope):buffers(memory),storage(buffers),frames(scope){}
 SourceBorrowedRootGameSystemDispatchCandidate(const SourceBorrowedRootGameSystemDispatchCandidate&)=delete;
 SourceBorrowedRootGameSystemDispatchCandidate&operator=(const SourceBorrowedRootGameSystemDispatchCandidate&)=delete;
 bool started()const{return storage.started;}
 uintptr_t ordinaryDeferred()const{return ordinaryIdentity;}
 uintptr_t frameDeferredIdentity()const{return frameIdentity;}
 uint32_t count(bool perFrame=false)const{return perFrame?storage.perFrameCount:storage.count;}
 uint32_t capacity(bool perFrame=false)const{return uint32_t(perFrame?storage.perFrameCapacity:storage.capacity);}
 uintptr_t entry(unsigned at,bool perFrame=false)const{if(at>=capacity(perFrame))throw std::invalid_argument("backed collection index required");return (perFrame?storage.perFrame:storage.slots)[at];}
 void construct(Node& node,uintptr_t identity,uintptr_t name,bool perFrame,void* context,bool(*initialize)(void*),void(*preEntity)(void*)){
  admission();if(node.registrar||node.root.stage||!identity||!name||!context||!initialize||!preEntity)throw std::invalid_argument("fresh backed callback/root bindings required");
  for(auto* p:nodes)if(p==&node||&p->root==&node.root||p->root.identity==identity)throw std::invalid_argument("unique live root required");nodes.reserve(nodes.size()+1);if(storage.started)reserveFor(storage.count+1,storage.perFrameCount+uint32_t(perFrame));
  node.root.identity=identity;node.root.name=name;node.perFrame=perFrame;node.context=context;node.initialize=initialize;node.preEntity=preEntity;
  if(storage.started)append(node);else{node.next=perFrame?frameHead:ordinaryHead;node.root.next=node.next?node.next->root.identity:0;if(perFrame){frameHead=&node;frameIdentity=identity;}else{ordinaryHead=&node;ordinaryIdentity=identity;}}
  node.root.stage=1;nodes.push_back(&node);node.registrar=this;
 }
 bool start(){
  admission();if(storage.started)throw std::invalid_argument("one genuine startup drain required");uint32_t secondary=0;for(auto* node:nodes)secondary+=uint32_t(node->perFrame);reserveFor(uint32_t(nodes.size()),secondary);
  for(auto* p=ordinaryHead;p;p=p->next)append(*p);ordinaryHead=nullptr;ordinaryIdentity=0;
  for(auto* p=frameHead;p;p=p->next)append(*p);frameHead=nullptr;storage.started=true;
  dispatching=true;struct Reset{bool& value;~Reset(){value=false;}} reset{dispatching};
  for(uint32_t i=0;i<storage.count;++i){auto& node=lookup(storage.slots[i]);if(!frames.withFrames([&]{return node.initialize(node.context);}))return false;}return true;
 }
 void levelPreEntity(){
  admission();if(!storage.started)throw std::invalid_argument("started systems required");const auto selectedCount=storage.count;
  dispatching=true;struct Reset{bool& value;~Reset(){value=false;}} reset{dispatching};
  for(uint32_t i=0;i<selectedCount;++i){auto& node=lookup(storage.slots[i]);frames.withFrames([&]{node.preEntity(node.context);});}
 }
 void retire(Node& node){
  admission();auto found=std::find(nodes.begin(),nodes.end(),&node);if(!storage.started||found==nodes.end()||node.registrar!=this||node.root.stage!=1)throw std::invalid_argument("live started registered root required");
  SourceGameSystemGrowingMembershipCandidate<Buffers>::remove(storage.slots,storage.count,node.root.identity);if(node.perFrame)SourceGameSystemGrowingMembershipCandidate<Buffers>::remove(storage.perFrame,storage.perFrameCount,node.root.identity);node.root.stage=2;node.registrar=nullptr;nodes.erase(found);
 }
 void close(){admission();if(!nodes.empty())throw std::invalid_argument("retire roots before membership storage");storage.clearStorage();closed=true;}
};
