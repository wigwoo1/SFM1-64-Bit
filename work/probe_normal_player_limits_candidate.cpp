#include "engine_keyvalues_reference_fixture.h"
#include "source_game_server_storage_candidate.h"
#include "source_map_whitelist_controls_candidate.h"
#include "source_normal_player_limits_candidate.h"
#include <limits>
struct Memory {void* allocate(size_t n){return ::allocate(n);}void release(void* p){::release(p);}};
int main(int argc,char** argv){try{
 require(argc==3,"input/output");std::ifstream in(argv[1],std::ios::binary);std::ofstream out(argv[2],std::ios::binary);
 require(in&&out,"owned test streams");Memory memory;using Storage=SourceGameServerStorageCandidate<Memory>;Storage storage(memory);
 SourceMapWhitelistControlsCandidate<Storage> controls(storage);SourceNormalPlayerLimitsCandidate<decltype(controls)> limits(controls);
#ifdef _WIN64
 require(uintptr_t(&controls)>UINT32_MAX&&uintptr_t(storage.allocation())>UINT32_MAX,"full-width borrowed controls/storage");
#endif
 uint32_t count=0;in.read(reinterpret_cast<char*>(&count),4);require(in&&count&&count<100000,"bounded input corpus");emit(out,count);
 for(unsigned k=0;k<count;++k){std::array<int32_t,9> row{};in.read(reinterpret_cast<char*>(row.data()),sizeof(row));require(bool(in),"complete input");
  SourceNormalPlayerLimitInputsCandidate input;input.gameClientsPresent=row[0]!=0;input.minimum=row[1];input.maximum=row[2];input.defaultPlayers=row[3];input.maxPlayersArgument=row[4];input.sourceTv=row[5]!=0;input.hl2=row[6]!=0;input.portal=row[7]!=0;input.serverModeAllowsMultiple=row[8]!=0;
  auto previous=controls.maxClients;auto lo=limits.minimum(),hi=limits.maximum();unsigned rejected=0;
  try{limits.initialize(input);}catch(const std::invalid_argument&){rejected=1;require(controls.maxClients==previous&&limits.minimum()==lo&&limits.maximum()==hi,"rejected domain preserves state");}
  emit(out,rejected);emit(out,limits.minimum());emit(out,limits.maximum());emit(out,controls.maxClients);
  require(liveCount()==1&&controls.pureMode==0&&controls.events.empty(),"sole storage owner and unrelated controls unchanged");guards();
 }
 require(in.peek()==std::char_traits<char>::eof(),"no trailing input");storage.close();require(!liveCount(),"storage retired");
 auto before=controls.maxClients;bool refused=false;try{limits.initialize({});}catch(const std::logic_error&){refused=true;}require(refused&&controls.maxClients==before,"retired borrowed owner rejected");
 out.close();require(bool(out),"complete output");std::cout<<"PASS typed normal-limit candidate; original runtime parity unverified\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
