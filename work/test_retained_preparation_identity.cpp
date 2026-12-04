#define DMX_GRAPH_NO_MAIN
#include "dmx_graph.cpp"
#include "retained_session_scene_candidate.h"
#include "retained_preparation_worker_candidate.h"
#include <iostream>
static void need(bool b,const char*m){if(!b)throw std::runtime_error(m);}
static Graph fixture(){
 Graph g;auto el=[&](const char*t){Element e{};e.type=internString(g,t);e.name=e.type;e.id[0]=char(g.elements.size()+1);g.elements.push_back(e);};
 for(auto t:{"DmeFilmClip","DmeTimeFrame","DmeTrackGroup","DmeTrack","DmeFilmClip","DmeTimeFrame","DmeDag","DmeCamera","DmeTransform","DmElement","DmElement","DmElement"})el(t);
 auto a=[&](uint32_t e,const char*n,uint8_t type,Value v){g.elements[e].attributes.push_back({internString(g,n),type,{v}});};
 auto ref=[&](uint32_t e,const char*n,uint32_t target,uint8_t type=1){Value v;v.reference=target;a(e,n,type,v);};
 auto num=[&](uint32_t e,const char*n,uint8_t type,uint32_t bits){Value v;v.wire.resize(4);std::memcpy(v.wire.data(),&bits,4);a(e,n,type,v);};
 ref(0,"timeFrame",1);ref(0,"subClipTrackGroup",2);ref(2,"tracks",3,15);ref(3,"children",4,15);num(3,"clipType",2,3);ref(4,"timeFrame",5);ref(4,"scene",6);ref(4,"camera",7);
 for(auto i:{1u,5u}){num(i,"start",7,0);num(i,"duration",7,1000);num(i,"offset",7,0);num(i,"scale",3,0x3f800000);}
 ref(7,"transform",8);num(7,"fieldOfView",3,0x42700000);num(7,"znear",3,0x3f800000);num(7,"zfar",3,0x42c80000);Value flag;flag.wire={0};a(7,"ortho",4,flag);
 Value pos;pos.wire.resize(12);a(8,"position",10,pos);Value q;q.wire.resize(16);float one=1;std::memcpy(q.wire.data()+12,&one,4);a(8,"orientation",13,q);
 ref(9,"activeClip",0);ref(9,"settings",10);ref(10,"renderSettings",11);num(11,"frameRate",3,0x41c00000);return g;
}
#ifndef SFM64_IDENTITY_FIXTURE_ONLY
int main(){try{
 static_assert(sizeof(void*)==8,"x64");auto g=fixture();auto mount=std::filesystem::current_path();RetainedSessionSceneCandidate owner(g,0,{mount},1),other(g,0,{mount},1);
 auto first=owner.sample(100,32,24);auto repeat=owner.sample(100,32,24);auto shutter=owner.sampleShutter(100,101,32,24,false);
 need(first.preparationIdentity&&first.preparationIdentity!=repeat.preparationIdentity,"repeated samples distinct");need(first.preparationIdentity->generation()==repeat.preparationIdentity->generation(),"same generation");need(shutter.preparationIdentity->outputTick()==100&&shutter.preparationIdentity->sampleTick()==101,"shutter ticks");need(owner.ownsPreparationIdentity(first.preparationIdentity)&&!other.ownsPreparationIdentity(first.preparationIdentity),"owner separation");
 need(first.camera.rows==repeat.camera.rows&&first.upload.indices==repeat.upload.indices&&first.materialAlpha==repeat.materialAlpha,"repeat rendering unchanged");
 auto saved=first;auto identity=first.preparationIdentity;bool rejected=false;try{owner.replaceSession(Graph{},0);}catch(const std::exception&){rejected=true;}need(rejected&&owner.ownsPreparationIdentity(identity),"failed replacement preserves generation");
 owner.replaceSession(g,0);need(!owner.ownsPreparationIdentity(identity)&&saved.preparationIdentity==identity,"old frame retained but stale");auto next=owner.sample(100,32,24);need(owner.ownsPreparationIdentity(next.preparationIdentity)&&next.preparationIdentity->generation()!=identity->generation(),"new generation published");
 FilmTimelineStateCandidate state;auto blank=owner.sampleTimeline(2000,32,24,state);need(blank.preparationIdentity&&blank.modelSourceSnapshots.empty()&&blank.preparationIdentity->outputTick()==2000&&blank.preparationIdentity->sampleTick()==2000,"blank identity");
 bool fail=false;owner.addSceneDecorationCandidate([](const auto&,const auto&,const auto&,const auto&,auto&){throw std::runtime_error("injected preparation failure");});try{owner.sample(100,32,24);}catch(const std::runtime_error&){fail=true;}need(fail&&owner.ownsPreparationIdentity(next.preparationIdentity),"failed preparation preserves preceding frame identity");
 std::future<PreparedSessionSceneCandidate>future;{RetainedPreparationWorkerCandidate worker;future=worker.submit([&]{return other.sample(100,32,24);});}auto drained=future.get();other.replaceSession(g,0);need(drained.preparationIdentity&&!other.ownsPreparationIdentity(drained.preparationIdentity),"worker drained before replacement; returned frame retains old identity");
 std::cout<<"PASS actual_retained_producer repeated_samples shutter_ticks independent_owners replacement_failure old_frame_retention new_generation blank_frame preparation_failure worker_drain rendering_unchanged runtime_entity=UNKNOWN\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
#endif
