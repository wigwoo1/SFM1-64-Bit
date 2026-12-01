// TEST ONLY borrowed actual owner-root fields; original mixed oracle unchanged.
#include "cache_resource_owned_test_fixture.h"
#include "source_three_cache_sections_candidate.h"
#include "source_borrowed_root_game_system_dispatch_candidate.h"
#include <type_traits>
#include <filesystem>
using Frames=SourceThreeCacheSectionsCandidate<Cache>;
using Systems=SourceBorrowedRootGameSystemDispatchCandidate<Memory,Frames>;
constexpr uintptr_t marker=UINTPTR_MAX/255*165;
struct Root {SourceRootGameSystemCandidate state;Systems::Node node;unsigned id;const char* name;Root():node(state){}};
static_assert(!std::is_copy_constructible_v<Systems::Node>&&!std::is_move_constructible_v<Systems::Node>,"borrowed node address remains stable");
struct Observation {
 Cache& cache;std::array<Cache::Section*,3> sections;std::array<Root*,4> roots{};std::vector<std::array<uint32_t,5>> trace;bool enabled=true;
 explicit Observation(Cache& c,std::array<Cache::Section*,3> s):cache(c),sections(s){trace.reserve(256);}
 unsigned rootId(uintptr_t value)const{if(!value)return 0;if(value==marker)return 0xa5a5a5a5u;for(auto* p:roots)if(p&&value==uintptr_t(p))return p->id;throw std::runtime_error("native live/retained root identity");}
 void record(unsigned kind,unsigned id){if(!enabled)return;std::array<uint32_t,5> row{{kind,id,0,0,0}};for(unsigned i=0;i<3;++i){const auto* frame=sections[i]->frame(cache.selectedThreadSlot());row[i+2]=frame?frame->depth:0;}trace.push_back(row);}
 static void cacheEvent(void* context,unsigned kind,const void* section,uint32_t)noexcept{try{auto& self=*static_cast<Observation*>(context);require(kind==0||kind==3,"empty dispatch uses Begin/End only");auto found=std::find(self.sections.begin(),self.sections.end(),section);require(found!=self.sections.end(),"native actual forwarded section receiver");self.record(kind==0?0u:1u,unsigned(found-self.sections.begin())+1);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';ExitProcess(96);}}
 static Observation* current;
 static bool initialize(void* context){auto* root=static_cast<Root*>(context);require(current&&&root->node.root==&root->state&&root->state.identity==uintptr_t(root),"actual borrowed init root/owner receiver");current->record(2,root->id);return true;}
 static void preEntity(void* context){auto* root=static_cast<Root*>(context);require(current&&&root->node.root==&root->state&&root->state.identity==uintptr_t(root),"actual borrowed callback root/owner receiver");current->record(3,root->id);}
 // The supported auto-system leaves return true / have no effects. Those are
 // authenticated installed targets102468E0 and1002AC90, not arbitrary success.
};
Observation* Observation::current=nullptr;
void construct(Systems& systems,Root& root,bool frame){systems.construct(root.node,uintptr_t(&root),uintptr_t(root.name),frame,&root,&Observation::initialize,&Observation::preEntity);}
void snapshot(std::ostream& out,unsigned phase,Systems& systems,const Observation& observation){
 emit(out,uint32_t(phase));emit(out,uint32_t(systems.started()));emit(out,uint32_t(observation.rootId(systems.ordinaryDeferred())));emit(out,uint32_t(observation.rootId(systems.frameDeferredIdentity())));
 for(bool frame:{false,true}){require(systems.capacity(frame)==4,"tested retained four-slot mixed collections");emit(out,systems.count(frame));for(unsigned i=0;i<4;++i)emit(out,uint32_t(observation.rootId(systems.entry(i,frame))));}
 for(const auto* root:observation.roots){const auto& n=root->node;emit(out,n.root.stage);emit(out,uint32_t(n.root.stage?observation.rootId(n.root.next):0));if(n.root.stage){require(n.root.name==uintptr_t(root->name)&&uintptr_t(root->name)>UINT32_MAX&&n.context==root,"native fullwidth borrowed name and callback context");}emit(out,uint32_t(n.root.stage?root->id:0));}
 for(auto* section:observation.sections){const auto* frame=section->frame(observation.cache.selectedThreadSlot());emit(out,frame?frame->depth:0u);emit(out,section->taggedFreeState());require(observation.cache.actualUsage(section).items==0,"native generic sections remain empty");}
 emit(out,uint32_t(observation.trace.size()));for(const auto& row:observation.trace)for(auto value:row)emit(out,value);require(bool(out),"native dispatch wire write");
}
unsigned refusals=0;
template<class Action>void refused(Systems& systems,Observation& observation,Memory& memory,Action action){std::ostringstream before(std::ios::binary|std::ios::out);snapshot(before,0,systems,observation);const auto live=memory.active();bool caught=false;try{action();}catch(const std::invalid_argument&){caught=true;}std::ostringstream after(std::ios::binary|std::ios::out);snapshot(after,0,systems,observation);require(caught&&before.str()==after.str()&&memory.active()==live,"native mixed service refusal preserves collections/roots/cache/history");memory.check();++refusals;}
int main(int argc,char** argv){try{
 require(argc==2,"native output only");auto directory=std::filesystem::canonical(std::filesystem::path(argv[1]).parent_path());require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private native output root");
 Memory memory;auto client=std::make_unique<Client>();
 {Cache cache(memory);std::array<Cache::Section*,3> sections{};for(unsigned i=0;i<3;++i)sections[i]=cache.create("Dispatch"+std::to_string(i),client->service());Frames frames(cache,sections);auto observation=std::make_unique<Observation>(cache,sections);Observation::current=observation.get();cache.setObserver({observation.get(),&Observation::cacheEvent});
  Systems systems(memory,frames);require(uintptr_t(&cache)>UINT32_MAX&&uintptr_t(&frames)>UINT32_MAX&&uintptr_t(&systems)>UINT32_MAX,"native cache/forwarding/membership service widths");std::array<std::unique_ptr<Root>,4> roots;const char* names[]{"CGlobalState","FrameA","FrameB","OrdinaryB"};for(unsigned i=0;i<4;++i){roots[i]=std::make_unique<Root>();roots[i]->id=i+1;roots[i]->name=names[i];roots[i]->node.root.next=i?marker:0;observation->roots[i]=roots[i].get();require(uintptr_t(roots[i].get())>UINT32_MAX,"native root owner above4GiB");}
  require(uintptr_t(observation.get())>UINT32_MAX&&uintptr_t(&Observation::cacheEvent)>UINT32_MAX&&uintptr_t(&Observation::initialize)>UINT32_MAX&&uintptr_t(&Observation::preEntity)>UINT32_MAX,"native observer/callback function/context width");
  construct(systems,*roots[0],false);construct(systems,*roots[1],true);
  refused(systems,*observation,memory,[&]{Frames bad(cache,{nullptr,sections[1],sections[2]});});refused(systems,*observation,memory,[&]{Frames bad(cache,{sections[0],sections[1],sections[1]});});refused(systems,*observation,memory,[&]{frames.end();});
  {Memory otherMemory;{Cache other(otherMemory);auto* foreign=other.create("Foreign",client->service());refused(systems,*observation,memory,[&]{Frames bad(cache,{sections[0],sections[1],foreign});});}require(otherMemory.active()==0,"foreign section lifetime balanced");otherMemory.check();}
  SourceRootGameSystemCandidate unusedRoot;Systems::Node unused(unusedRoot);auto validInit=&Observation::initialize;auto validPre=&Observation::preEntity;
  refused(systems,*observation,memory,[&]{systems.construct(unused,0,uintptr_t(names[2]),true,roots[2].get(),validInit,validPre);});
  refused(systems,*observation,memory,[&]{systems.construct(unused,uintptr_t(roots[2].get()),0,true,roots[2].get(),validInit,validPre);});
  refused(systems,*observation,memory,[&]{systems.construct(unused,uintptr_t(roots[2].get()),uintptr_t(names[2]),true,nullptr,validInit,validPre);});
  refused(systems,*observation,memory,[&]{systems.construct(unused,uintptr_t(roots[2].get()),uintptr_t(names[2]),true,roots[2].get(),nullptr,validPre);});
  refused(systems,*observation,memory,[&]{systems.construct(unused,uintptr_t(roots[2].get()),uintptr_t(names[2]),true,roots[2].get(),validInit,nullptr);});
  refused(systems,*observation,memory,[&]{systems.close();});refused(systems,*observation,memory,[&]{systems.retire(roots[0]->node);});refused(systems,*observation,memory,[&]{systems.levelPreEntity();});
  refused(systems,*observation,memory,[&]{construct(systems,*roots[0],false);});refused(systems,*observation,memory,[&]{systems.construct(unused,uintptr_t(roots[0].get()),uintptr_t(names[2]),true,roots[2].get(),validInit,validPre);});
  Systems::Node alias(roots[0]->state);
  refused(systems,*observation,memory,[&]{systems.construct(alias,uintptr_t(&alias),uintptr_t(names[0]),false,roots[0].get(),validInit,validPre);});
  {Systems another(memory,frames);const auto before=memory.active();bool rejected=false;try{construct(another,*roots[0],false);}catch(const std::invalid_argument&){rejected=true;}require(rejected&&memory.active()==before&&!another.started()&&!another.count()&&another.ordinaryDeferred()==0,"borrowed node cannot join another service");another.close();++refusals;}
  for(const auto& root:roots)require(&root->node.root==&root->state&&uintptr_t(&root->state)>UINT32_MAX&&uintptr_t(&root->node)>UINT32_MAX,"actual separate fullwidth borrowed root/node bindings");
  for(size_t point=0;point<2;++point){Memory failed;failed.failAt=point;bool caught=false;try{Systems bad(failed,frames);}catch(const std::bad_alloc&){caught=true;}require(caught&&failed.active()==0,"partial native membership constructor failure balances storage");failed.check();++refusals;}
  std::ofstream out(argv[1],std::ios::binary);require(bool(out),"native dispatch output");snapshot(out,0,systems,*observation);
  require(systems.start(),"native mixed deferred startup");snapshot(out,1,systems,*observation);refused(systems,*observation,memory,[&]{systems.start();});refused(systems,*observation,memory,[&]{systems.retire(unused);});
  systems.levelPreEntity();snapshot(out,2,systems,*observation);construct(systems,*roots[2],true);construct(systems,*roots[3],false);snapshot(out,3,systems,*observation);
  bool workerRejected=false;std::thread worker([&]{try{systems.levelPreEntity();}catch(const std::invalid_argument&){workerRejected=true;}});worker.join();require(workerRejected,"native worker dispatch refused before mutation");++refusals;
  systems.levelPreEntity();snapshot(out,4,systems,*observation);frames.begin();snapshot(out,5,systems,*observation);systems.levelPreEntity();snapshot(out,6,systems,*observation);frames.end();snapshot(out,7,systems,*observation);
  systems.retire(roots[1]->node);snapshot(out,8,systems,*observation);systems.levelPreEntity();snapshot(out,9,systems,*observation);systems.retire(roots[0]->node);snapshot(out,10,systems,*observation);systems.retire(roots[3]->node);snapshot(out,11,systems,*observation);systems.retire(roots[2]->node);snapshot(out,12,systems,*observation);systems.levelPreEntity();snapshot(out,13,systems,*observation);
  require(observation->trace.size()==111,"native actual mixed dispatch event count");observation->enabled=false;bool threw=false;try{frames.withFrames([]{throw std::runtime_error("authored native exception");});}catch(const std::runtime_error&){threw=true;}require(threw,"native callback exception propagated");for(auto* s:sections)require(s->frame(0)==nullptr&&s->freeCount()==6&&s->taggedFreeState()==0x130006,"native exceptional callback releases all three frames");
  for(const auto& root:roots)require(root->state.stage==2&&&root->node.root==&root->state,"retirement updates actual owner field");
  require(unusedRoot.stage==0&&unusedRoot.identity==0&&unusedRoot.name==0&&unusedRoot.next==0,"all failed admissions preserve unregistered external root");
  systems.close();bool closedRejected=false;try{construct(systems,*roots[2],true);}catch(const std::invalid_argument&){closedRejected=true;}require(closedRejected&&roots[2]->node.root.stage==2,"closed service cannot reactivate retired root");++refusals;
  cache.close();require(client->notices.empty(),"no fake model client notification");Observation::current=nullptr;out.close();require(bool(out),"native output close");
 }
 require(memory.active()==0,"all typed cache/section/frame/vector storage retired");memory.check();require(refusals==22,"all twenty-two borrowed dispatch admission/failure cases");
 std::cout<<"{\"states\":14,\"systems\":4,\"callbacks\":15,\"trace_events\":111,\"native_refusals\":22,\"exception_cleanup\":true,\"balanced_storage\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"OWNED_DISPATCH_FAILURE: "<<e.what()<<'\n';return 1;}}
