#define NOMINMAX
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "source_spatial_hull_partition_candidate.h"
template<class T>static void get(std::istream& in,T& value){if(!in.read(reinterpret_cast<char*>(&value),sizeof(value)))throw std::runtime_error("hull partition fixture truncated");}
template<class T>static void put(std::ostream& out,const T& value){out.write(reinterpret_cast<const char*>(&value),sizeof(value));}
template<class T>static T word(const uint8_t* bytes,size_t at){T value;std::memcpy(&value,bytes+at,sizeof(value));return value;}
int main(int argc,char**argv){try{
 static_assert(sizeof(void*)==8,"owned hull AMD64");if(argc!=3)throw std::runtime_error("fixture output required");std::ifstream in(argv[1],std::ios::binary);std::ofstream out(argv[2],std::ios::binary),stored(std::string(argv[2])+".stored-boxes",std::ios::binary);if(!in||!out||!stored)throw std::runtime_error("hull partition streams");
 uint32_t count;get(in,count);if(count>4096)throw std::runtime_error("hull partition entry count");std::vector<SourceSpatialPointEntryCandidate> entries(count);for(auto& e:entries){get(in,e.entityId);get(in,e.mask);get(in,e.bounds);}const SourceSpatialHullPartitionCandidate partition(entries);put(out,count);
 for(uint32_t i=0;i<count;++i){put(out,uint16_t(i));put(stored,partition.storedBounds(i));put(stored,partition.storedMask(i));put(stored,partition.storedFlags(i));}
 uint32_t queries;get(in,queries);if(queries>100000)throw std::runtime_error("hull partition query count");put(out,queries);
 for(uint32_t i=0;i<queries;++i){uint32_t mask,coarse,stop;std::array<uint8_t,80> raw;get(in,mask);get(in,raw);get(in,coarse);get(in,stop);if(coarse>1||raw[68]!=0||raw[69]>1||word<uint32_t>(raw.data(),64))throw std::runtime_error("hull partition query flags");SourceServerHullRayCandidate ray;
  std::memcpy(ray.center.data(),raw.data(),12);std::memcpy(ray.delta.data(),raw.data()+16,12);std::memcpy(ray.offset.data(),raw.data()+32,12);std::memcpy(ray.extents.data(),raw.data()+48,12);ray.isRay=false;ray.swept=raw[69]!=0;
  const auto answer=partition.queryHullRay(ray,mask,coarse!=0,stop);put(out,uint32_t(answer.size()));for(uint64_t id:answer)put(out,id);
 }
 if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("trailing hull partition fixture");out.flush();stored.flush();if(!out||!stored)throw std::runtime_error("hull partition write");std::cout<<"PASS owned hull partition entities="<<count<<" queries="<<queries<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
