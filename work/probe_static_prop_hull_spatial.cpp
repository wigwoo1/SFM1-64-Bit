#define NOMINMAX
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "source_static_prop_hull_spatial_candidate.h"
#include <iterator>
#include <sstream>
template<class T>static void get(std::istream& in,T& value){if(!in.read(reinterpret_cast<char*>(&value),sizeof(value)))throw std::runtime_error("hull partition fixture truncated");}
template<class T>static void put(std::ostream& out,const T& value){out.write(reinterpret_cast<const char*>(&value),sizeof(value));}
template<class T>static T word(const uint8_t* bytes,size_t at){T value;std::memcpy(&value,bytes+at,sizeof(value));return value;}
int main(int argc,char**argv){try{
 static_assert(sizeof(void*)==8,"owned hull AMD64");if(argc!=5)throw std::runtime_error("BSP model-manifest queries output required");
 SourceBspStaticPropsCandidate props(readBinaryAssetCandidate(argv[1]));std::ifstream manifest(argv[2]);if(!manifest)throw std::runtime_error("manifest read");
 std::vector<SourceStaticPropHullModelCandidate>models;std::vector<uint64_t>ids;
 for(size_t i=0;i<props.models().size();++i){std::string name,mdl,phy,cache;if(!std::getline(manifest,name)||!std::getline(manifest,mdl)||!std::getline(manifest,phy)||!std::getline(manifest,cache))throw std::runtime_error("model manifest truncated");
  SourceStaticPropHullModelCandidate m;m.name=name;m.modelId=((uint64_t(i)+1)<<32)|0x12345678u;m.cache=static_cast<SourceStaticPropHullCacheCandidate>(std::stoul(cache));
  if(m.cache==SourceStaticPropHullCacheCandidate::Available)m.asset=std::make_shared<const SourceStudioLooseHullCollisionAssetCandidate>(readBinaryAssetCandidate(mdl),SourceStudioCollisionReadCandidate{SourceStudioCollisionReadKindCandidate::Bytes,phy,readBinaryAssetCandidate(phy)});models.push_back(std::move(m));
 }
 if(manifest.peek()!=std::char_traits<char>::eof())throw std::runtime_error("model manifest trailing data");
 for(size_t i=0;i<props.records().size();++i)ids.push_back(((uint64_t(i)+1)<<32)|0xdecafbadu);
 auto scene=std::make_unique<SourceStaticPropHullSpatialCandidate>(props,models,ids);
 // Retain a lease from a temporary snapshot and prove its shape survives both
 // model input release and snapshot destruction. Contents remain with its owner.
 SourceStaticPropHullLeaseCandidate retained;for(size_t i=0;i<scene->size();++i)if(scene->registrationAt(i).physicalBounds){retained=scene->retain(ids[i]);break;}
 if(!retained.asset||!retained.physicalBounds)throw std::runtime_error("safety available lease absent");
 unsigned safety=0;auto reject=[&](const std::vector<SourceStaticPropHullModelCandidate>&m,const std::vector<uint64_t>&e){bool caught=false;try{SourceStaticPropHullSpatialCandidate bad(props,m,e);}catch(const std::exception&){caught=true;}if(!caught)throw std::runtime_error("invalid hull population accepted");++safety;};
 auto bad=models;bad[0].cache=SourceStaticPropHullCacheCandidate::Unresolved;reject(bad,ids);
 bad=models;bad[0].cache=static_cast<SourceStaticPropHullCacheCandidate>(99);reject(bad,ids);
 bad=models;bad[0].cache=SourceStaticPropHullCacheCandidate::Available;bad[0].asset.reset();reject(bad,ids);
 bad=models;bad[0].cache=SourceStaticPropHullCacheCandidate::KnownMissing;bad[0].asset=retained.asset;reject(bad,ids);
 bad=models;bad.pop_back();reject(bad,ids);bad=models;bad[0].name="models/wrong.mdl";reject(bad,ids);bad=models;bad[0].modelId=0;reject(bad,ids);
 auto invalidIds=ids;invalidIds[0]=0;reject(models,invalidIds);invalidIds=ids;invalidIds[0]=invalidIds[1];reject(models,invalidIds);invalidIds=ids;invalidIds.pop_back();reject(models,invalidIds);
 bool unknown=false;try{scene->retain(0);}catch(const std::exception&){unknown=true;}if(!unknown)throw std::runtime_error("unknown identity accepted");++safety;
 scene.reset();if(retained.asset->sharedShape()->bounds(retained.diskBinding.origin,retained.diskBinding.angles)!=*retained.physicalBounds)throw std::runtime_error("lease invalid after scene destruction");++safety;
 scene=std::make_unique<SourceStaticPropHullSpatialCandidate>(props,models,ids);models.clear();models.shrink_to_fit();ids.clear();
 std::ifstream in(argv[3],std::ios::binary);std::ofstream out(argv[4],std::ios::binary),stored(std::string(argv[4])+".stored-boxes",std::ios::binary),states(std::string(argv[4])+".registrations",std::ios::binary);if(!in||!out||!stored||!states)throw std::runtime_error("hull population streams");
 const auto&partition=scene->partition();const uint32_t count=uint32_t(scene->registeredCount());put(out,count);
 for(size_t i=0;i<scene->size();++i){const auto&e=scene->registrationAt(i);put(states,e.entityId);put(states,e.diskBinding.solidType);put(states,e.effectiveSolidType);put(states,uint32_t(e.partitionHandle));put(states,uint32_t(bool(e.physicalBounds)));put(states,e.physicalBounds.value_or(std::array<float,6>{}));if(e.physicalBounds)put(out,e.partitionHandle);}
 for(uint32_t i=0;i<count;++i){put(stored,partition.storedBounds(i));put(stored,partition.storedMask(i));put(stored,partition.storedFlags(i));}
 uint32_t queries;get(in,queries);if(queries>100000)throw std::runtime_error("hull partition query count");put(out,queries);
 for(uint32_t i=0;i<queries;++i){uint32_t mask,coarse,stop;std::array<uint8_t,80> raw;get(in,mask);get(in,raw);get(in,coarse);get(in,stop);if(coarse>1||raw[68]!=0||raw[69]>1||word<uint32_t>(raw.data(),64))throw std::runtime_error("hull partition query flags");SourceServerHullRayCandidate ray;
  std::memcpy(ray.center.data(),raw.data(),12);std::memcpy(ray.delta.data(),raw.data()+16,12);std::memcpy(ray.offset.data(),raw.data()+32,12);std::memcpy(ray.extents.data(),raw.data()+48,12);ray.isRay=false;ray.swept=raw[69]!=0;
  const auto answer=scene->enumerateCandidates(ray,mask,coarse!=0,stop);put(out,uint32_t(answer.size()));for(uint64_t id:answer)put(out,id);
 }
 if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("trailing hull partition fixture");out.flush();stored.flush();states.flush();if(!out||!stored||!states)throw std::runtime_error("hull partition write");std::cout<<"PASS owned hull partition entities="<<count<<" safety="<<safety<<" queries="<<queries<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
