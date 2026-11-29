#include "outer_spawn_live_services_test_fixture.h"
#include "source_server_hull_ray_candidate.h"
#include "live_static_geometry_child_services_test_fixture.h"
#include "outer_live_dispatch_services_test_fixture.h"

int main(int argc,char** argv){try{
 require(argc==9,"server, entities, queries, child, engine, bsp, permutation, output required");childPath=argv[4];enginePath=argv[5];bspPath=argv[6];permutationPath=argv[7];outputBase=argv[8];
 std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n==93,"map count");
 for(unsigned i=0;i<n;++i){uint32_t bytes=0;require(bool(input.read(reinterpret_cast<char*>(&bytes),4))&&bytes<1024,"classname extent");std::string name(bytes,'\0');Vec p{};require(bool(input.read(name.data(),bytes))&&bool(input.read(reinterpret_cast<char*>(p.data()),12)),"map record");names.push_back(name);authoredPositions.push_back(p);if(name=="info_player_teamspawn"){require(!authoredSpawn,"single authored spawn");authoredSpawn=i+1;}}
 require(authoredSpawn==79&&input.peek()==std::char_traits<char>::eof(),"map extent");names.insert(names.end(),{"info_player_teamspawn","info_player_teamspawn","info_player_teamspawn","<null>"});authoredPositions.insert(authoredPositions.end(),{Vec{},Vec{},Vec{},Vec{}});const auto originalNames=names;
 std::array<std::array<Vec,4>,4> queries{};std::ifstream measured(argv[3],std::ios::binary);require(bool(measured.read(reinterpret_cast<char*>(queries.data()),sizeof(queries)))&&measured.peek()==std::char_traits<char>::eof(),"query extent");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);engineVtable[5]=uintptr_t(&liveEngine);engineObject=uintptr_t(engineVtable.data());at<uintptr_t>(0x10635ccc)=uintptr_t(&engineObject);at<uintptr_t>(0x1066f8bc)=uintptr_t(debugCvar.data());image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f010,0x103ef5a3,0x103eb9c7,0x10019790},composedBoundary};observer.configure(true);
#endif
 std::ofstream output(outputBase,std::ios::binary);require(bool(output),"output");unsigned cases=0;
 for(activeFace=0;activeFace<2;++activeFace)for(unsigned scenario=0;scenario<8;++scenario){
  names=originalNames;entries.assign(names.size(),{});for(unsigned id=1;id<=names.size();++id)entries[id-1].origin=authoredPositions[id-1];playerTeam=2;cacheMode=0;worldState=0;present=1;pattern=1;
  auto enable=[&](unsigned id,const Vec& position,bool disabled=false){auto& entry=entries.at(id-1);entry.team=playerTeam;entry.typed=true;entry.disabled=disabled;entry.origin=position;};
  if(scenario<2){enable(authoredSpawn,authoredPositions[authoredSpawn-1]);if(scenario==1)cacheMode=1;}
  else if(scenario==2){cacheMode=1;enable(authoredSpawn,authoredPositions[authoredSpawn-1],true);}
  else if(scenario==3){present=0;cacheMode=2;for(auto& name:names)if(name=="info_player_teamspawn")name="fixture_nonspawn";}
  else if(scenario==4){playerTeam=0;cacheMode=3;}
  else if(scenario==5){playerTeam=1;worldState=2;}
  else if(scenario==6){enable(n+1,queries[0][1]);enable(n+2,queries[1][1]);}
  else{playerTeam=3;cacheMode=5;worldState=4;pattern=2;enable(n+1,queries[1][0]);}
  require(std::none_of(entries.begin(),entries.end(),[](const Entry& e){return e.dirty;}),"clean fixture only");
  order.clear();for(unsigned id=1;id<=names.size();++id)order.push_back(id);if(scenario==7)std::reverse(order.begin(),order.end());nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
  initialCaches={0x11110000,0x22220001,0x33330002,0x44440003};initialCaches[playerTeam]=initialCache();caches=initialCaches;typedSelected=99;outerSelected=0;current=0;events.clear();runOuter();
  std::vector<uint32_t> row{activeFace,scenario,playerTeam,cacheMode,present,worldState,outerSelected,typedSelected,caches[0],caches[1],caches[2],caches[3],uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(const auto& entry:entries){require(!entry.dirty,"clean state preserved");row.push_back(unsigned(entry.dirty));}output.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(output),"write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 output.close();require(bool(output),"close");std::cout<<"{\"cases\":"<<cases<<",\"requests\":"<<requestNumber<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
