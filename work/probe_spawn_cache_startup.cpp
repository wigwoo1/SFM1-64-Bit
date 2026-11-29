#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include "source_spawn_cache_startup_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#endif
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();
 auto* bytes=reinterpret_cast<uint8_t*>(0x106d6c58);
#else
 std::array<uint8_t,128> storage{};auto* bytes=storage.data();
#endif
 std::ofstream output(argv[2],std::ios::binary);require(bool(output),"output");
 for(uint32_t seed=0;seed<16;++seed){
  std::memset(bytes,int(0xa5u^seed),128);std::array<uint32_t,4> before{};
  for(unsigned i=0;i<4;++i)before[i]=seed==0?0u:seed==1?UINT32_MAX:(0x9e3779b9u*(seed+i))^(0x12340000u+i);
  std::memcpy(bytes+48,before.data(),16);std::array<uint8_t,128> expected{};std::memcpy(expected.data(),bytes,128);std::memset(expected.data()+48,255,16);
#ifndef _WIN64
  reinterpret_cast<void(__cdecl*)()>(0x1042ceb0)();
#else
  auto after=before;sourceSpawnCacheStartupCandidate(after);std::memcpy(bytes+48,after.data(),16);
#endif
  require(std::memcmp(bytes,expected.data(),128)==0,"cache initializer changed guards or wrong handles");
  output.write(reinterpret_cast<const char*>(&seed),4);output.write(reinterpret_cast<const char*>(before.data()),16);output.write(reinterpret_cast<const char*>(bytes+48),16);require(bool(output),"write");
 }
#ifndef _WIN64
 image.verify();
#endif
 output.close();require(bool(output),"close");std::cout<<"{\"cases\":16,\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
