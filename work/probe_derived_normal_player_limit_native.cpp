#include "engine_keyvalues_reference_fixture.h"
#include "source_game_server_storage_candidate.h"
#include "source_map_whitelist_controls_candidate.h"
#include "source_derived_normal_player_limits_candidate.h"
#ifndef _WIN64
#error Native x64 comparison required
#endif
struct NormalMemory {void* allocate(size_t n){return ::allocate(n);}void release(void* p){::release(p);}};
struct NormalDiagnostics {
 std::vector<std::pair<std::string,int32_t>> messages;
 void maxPlayers(bool tv,int32_t n){messages.push_back({tv?"maxplayers set to %i (extra slot was added for SourceTV)\n":"maxplayers set to %i\n",n});}
};
int main(int argc,char** argv){try{
 require(argc==3,"owned typed input/output");std::ifstream in(argv[1],std::ios::binary);std::ofstream out(argv[2],std::ios::binary),effects(std::string(argv[2])+".events",std::ios::binary);require(in&&out&&effects,"native streams");uint32_t count=0;in.read(reinterpret_cast<char*>(&count),4);require(in&&count==17,"admitted comparison matrix");emit(out,count);emit(effects,count);
 NormalMemory memory;SourceGameServerStorageCandidate<NormalMemory> storage(memory);SourceMapWhitelistControlsCandidate<decltype(storage)> controls(storage);
 SourcePendingStringControlCandidate tv,death;tv.construct("0");death.construct("0");SourceNormalServerControlsCandidate services{tv,death};NormalDiagnostics diagnostic;SourceDerivedNormalPlayerLimitsCandidate<decltype(controls),decltype(services),NormalDiagnostics> normal(controls,services,diagnostic);
 require(uintptr_t(&controls)>UINT32_MAX&&uintptr_t(storage.allocation())>UINT32_MAX&&uintptr_t(&tv)>UINT32_MAX,"full-width sole control/storage owners");
 for(unsigned step=0;step<count;++step){std::array<int32_t,9> row{};in.read(reinterpret_cast<char*>(row.data()),sizeof(row));require(bool(in),"input row");SourceNormalPlayerLimitInputsCandidate input;input.gameClientsPresent=row[0]!=0;input.minimum=row[1];input.maximum=row[2];input.defaultPlayers=row[3];input.maxPlayersArgument=row[4];input.hl2=row[6]!=0;input.portal=row[7]!=0;input.serverModeAllowsMultiple=row[8]!=0;
  unsigned callbacks=0,initializers=0;diagnostic.messages.clear();auto initialize=[&](){++initializers;normal.initialize(input);};auto changed=[&](){++callbacks;if(tv.integer!=0)initialize();};services.setTv(row[5]?"1":"0",changed);initialize();
  emit(out,uint32_t(0));emit(out,normal.minimum());emit(out,normal.maximum());emit(out,controls.maxClients);emit(effects,step);emit(effects,callbacks);emit(effects,initializers);emit(effects,initializers);emit(effects,uint32_t(diagnostic.messages.size()));for(const auto& m:diagnostic.messages){text(effects,m.first);emit(effects,m.second);}
  require(death.integer==int32_t(controls.maxClients>1)&&death.capacity==2&&tv.capacity==2&&liveCount()==1&&controls.pureMode==0&&controls.events.empty(),"derived effects,single storage and unrelated controls preserved");guards();
 }
 require(in.peek()==std::char_traits<char>::eof(),"complete input");tv.retire();death.retire();storage.close();require(!liveCount(),"selected ownership retired");out.close();effects.close();require(out&&effects,"outputs close");std::cout<<"PASS native derived normal-limit service\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
