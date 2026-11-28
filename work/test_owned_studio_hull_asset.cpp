#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include "physics_search_test_fixture.h"
#include "source_engine_studio_hull_clip_candidate.h"
#include "source_studio_loose_hull_collision_asset_candidate.h"
static void require(bool v,const char*m){if(!v)throw std::runtime_error(m);}
static std::vector<uint8_t>read(const char*p){std::ifstream f(p,std::ios::binary);require(bool(f),"asset input read");return {(std::istreambuf_iterator<char>(f)),{}};}
static uint32_t word(const std::vector<uint8_t>&v,size_t p){require(p<=v.size()&&v.size()-p>=4,"test word bounds");uint32_t x;std::memcpy(&x,v.data()+p,4);return x;}
static void put(std::vector<uint8_t>&v,size_t p,uint32_t x){require(p<=v.size()&&v.size()-p>=4,"test put bounds");std::memcpy(v.data()+p,&x,4);}
static std::unique_ptr<SourceStudioLooseHullCollisionAssetCandidate>makeAfterLocalInputsExpire(const char*mdlPath,const char*phyPath){
    auto mdl=read(mdlPath),phy=read(phyPath);SourceStudioCollisionReadCandidate descriptor;
    descriptor.kind=SourceStudioCollisionReadKindCandidate::Bytes;descriptor.source=phyPath;descriptor.bytes=phy;
    return std::make_unique<SourceStudioLooseHullCollisionAssetCandidate>(mdl,descriptor);
}
static std::string clip(const SourcePhyHullTraceCandidate*shape,const SourceStudioPhysicsContentsCandidate&studio,unsigned&callbacks){
    SourceServerHullRayCandidate ray;ray.center={1,2,3};ray.delta={4,5,6};ray.extents={2,4,8};ray.offset={-1,-2,-3};ray.swept=true;
    SourceEngineStudioHullClipParametersCandidate p;p.mask=1;p.referenceHandle=0x40000001u;
    const auto result=sourceEngineStudioHullClipCandidate(shape,studio,ray,p,[&](uint32_t,uint32_t){++callbacks;});
    std::ostringstream out(std::ios::binary);searchWriteTrace(out,result.trace);return out.str();
}
int main(int argc,char**argv){try{
    static_assert(sizeof(void*)==8,"owned x64 safety test");require(argc==5,"two MDL/PHY pairs required");
    auto mdl=read(argv[1]),phy=read(argv[2]),mdl2=read(argv[3]),phy2=read(argv[4]);
    auto detached=makeAfterLocalInputsExpire(argv[1],argv[2]);unsigned detachedCalls=0;const auto detachedTrace=clip(detached->sharedShape().get(),detached->studio(),detachedCalls);require(!detachedTrace.empty(),"caller buffers/descriptors expired after owner creation");
    SourceStudioCollisionReadCandidate descriptor;descriptor.kind=SourceStudioCollisionReadKindCandidate::Bytes;descriptor.source=argv[2];descriptor.bytes=phy;
    auto owner=std::make_unique<SourceStudioLooseHullCollisionAssetCandidate>(mdl,descriptor);
    require(owner->source()==std::filesystem::path(argv[2])&&owner->sharedShape(),"asset source/shape");
    auto lease=owner->sharedShape();auto contents=owner->studio();unsigned beforeCalls=0;const auto expected=clip(lease.get(),contents,beforeCalls);
    require(!expected.empty(),"serialized clip");
    std::fill(mdl.begin(),mdl.end(),uint8_t(0));std::fill(descriptor.bytes.begin(),descriptor.bytes.end(),uint8_t(0));descriptor.kind=static_cast<SourceStudioCollisionReadKindCandidate>(99);descriptor.source.clear();
    unsigned afterCalls=0;require(owner->source()==std::filesystem::path(argv[2])&&clip(owner->sharedShape().get(),owner->studio(),afterCalls)==expected&&afterCalls==beforeCalls,"owner survives caller input/descriptor changes");
    require(detachedTrace==expected&&detachedCalls==beforeCalls,"owner survives destruction of caller input/descriptor scope");
    owner.reset();unsigned leaseCalls=0;require(clip(lease.get(),contents,leaseCalls)==expected&&leaseCalls==beforeCalls,"shared geometry lease survives owner destruction with retained contents");
    SourceStudioCollisionReadCandidate second;second.kind=SourceStudioCollisionReadKindCandidate::Bytes;second.source=argv[4];second.bytes=phy2;
    SourceStudioLooseHullCollisionAssetCandidate other(mdl2,second);require(other.sharedShape().get()!=lease.get(),"independent assets own distinct shapes");

    const auto goodMdl=read(argv[1]),goodPhy=read(argv[2]);auto retainedRead=SourceStudioCollisionReadCandidate{SourceStudioCollisionReadKindCandidate::Bytes,argv[2],goodPhy};
    SourceStudioLooseHullCollisionAssetCandidate retained(goodMdl,retainedRead);const auto retainedLease=retained.sharedShape();unsigned retainedCalls=0;const auto retainedExpected=clip(retainedLease.get(),retained.studio(),retainedCalls);
    unsigned checks=0;
    auto rejects=[&](const std::vector<uint8_t>&m,const SourceStudioCollisionReadCandidate&r,const char*label){bool failed=false;try{SourceStudioLooseHullCollisionAssetCandidate invalid(m,r);}catch(const std::exception&){failed=true;}require(failed,label);unsigned calls=0;require(clip(retained.sharedShape().get(),retained.studio(),calls)==retainedExpected&&calls==retainedCalls,"rejection disturbed retained valid lease");++checks;};
    auto r=retainedRead;r.kind=SourceStudioCollisionReadKindCandidate::Unresolved;rejects(goodMdl,r,"unresolved read rejected");
    r=retainedRead;r.kind=SourceStudioCollisionReadKindCandidate::MissingInConfiguredLooseMounts;rejects(goodMdl,r,"missing read rejected");
    r=retainedRead;r.kind=static_cast<SourceStudioCollisionReadKindCandidate>(99);rejects(goodMdl,r,"invalid read kind rejected");
    r=retainedRead;r.bytes.clear();rejects(goodMdl,r,"empty Bytes rejected");
    r=retainedRead;r.source.clear();rejects(goodMdl,r,"Bytes without path rejected");
    r=retainedRead;r.bytes.pop_back();rejects(goodMdl,r,"truncated PHY rejected");
    auto multi=goodPhy;const uint32_t start=word(multi,0),solidBytes=word(multi,start)+4;require(start+solidBytes<multi.size(),"PHY fixture script present");std::vector<uint8_t>multiSolid(multi.begin(),multi.begin()+start+solidBytes);multiSolid.insert(multiSolid.end(),multi.begin()+start,multi.begin()+start+solidBytes);multiSolid.insert(multiSolid.end(),multi.begin()+start+solidBytes,multi.end());put(multiSolid,8,2);r=retainedRead;r.bytes=multiSolid;rejects(goodMdl,r,"multisolid PHY rejected");
    auto included=goodMdl;put(included,336,1);rejects(included,retainedRead,"included-model MDL rejected");
    std::cout<<"PASS owned studio hull asset lifetime and rejection checks="<<(checks+3)<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
