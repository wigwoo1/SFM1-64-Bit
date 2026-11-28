#include "registered_hull_scene_test_fixture.h"
#include "source_registered_static_prop_hull_clip_candidate.h"
#include "physics_search_test_fixture.h"
#include <iostream>
int main(int argc,char**argv){try{
    static_assert(sizeof(void*)==8,"owned AMD64");if(argc!=5)throw std::runtime_error("BSP manifest queries output required");
    auto scene=registeredHullSceneFixture(argv[1],argv[2]);
    unsigned rejected=0;SourceServerHullRayCandidate safetyRay;safetyRay.extents={24,24,41};
    auto reject=[&](uint64_t id,uint32_t mask){bool caught=false;unsigned callbacks=0;try{sourceRegisteredStaticPropHullClipCandidate(*scene,id,safetyRay,mask,0,1,[&](uint32_t,uint32_t){++callbacks;});}catch(const std::exception&){caught=true;}if(!caught||callbacks)throw std::runtime_error("invalid registered hull clip dispatched");++rejected;};
    reject(0,1);bool checkedAvailable=false;
    for(size_t i=0;i<scene->size();++i){const auto& e=scene->registrationAt(i);if(!e.physicalBounds)reject(e.entityId,1);else if(!checkedAvailable){reject(e.entityId,0x40000000u);checkedAvailable=true;}}
    if(rejected!=342||!checkedAvailable)throw std::runtime_error("benchmark clip rejection coverage");
    std::ifstream in(argv[3],std::ios::binary);
    std::ofstream out(argv[4],std::ios::binary),events(std::string(argv[4])+".events",std::ios::binary),contents(std::string(argv[4])+".contents",std::ios::binary);
    if(!in||!out||!events||!contents)throw std::runtime_error("registered hull streams");
    uint32_t index=0;
    while(in.peek()!=std::char_traits<char>::eof()){
        uint64_t id,world;uint32_t mask,surface;std::array<uint8_t,80>raw;
        supportGet(in,id);supportGet(in,raw);supportGet(in,mask);supportGet(in,surface);supportGet(in,world);
        uint32_t transform;std::memcpy(&transform,raw.data()+64,4);
        if(surface>65535||raw[68]!=0||raw[69]>1||transform)throw std::runtime_error("registered hull query controls");
        SourceServerHullRayCandidate ray;std::memcpy(ray.center.data(),raw.data(),12);std::memcpy(ray.delta.data(),raw.data()+16,12);std::memcpy(ray.offset.data(),raw.data()+32,12);std::memcpy(ray.extents.data(),raw.data()+48,12);ray.isRay=false;ray.swept=raw[69]!=0;
        const auto answer=sourceRegisteredStaticPropHullClipCandidate(*scene,id,ray,mask,uint16_t(surface),world,[&](uint32_t gameData,uint32_t value){supportPut(contents,index);supportPut(contents,gameData);supportPut(contents,value);});
        searchWriteTrace(out,answer.trace);supportPut(events,uint32_t(answer.physicsDispatched));supportPut(events,uint32_t(answer.trace.fraction<1||answer.trace.allSolid||answer.trace.startSolid));++index;
    }
    if(!index)throw std::runtime_error("empty registered hull queries");out.flush();events.flush();contents.flush();if(!out||!events||!contents)throw std::runtime_error("registered hull output");std::cout<<"PASS registered hull clips="<<index<<" rejection_checks="<<rejected<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
