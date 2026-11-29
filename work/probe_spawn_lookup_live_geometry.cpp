#include "lookup_live_policy_services_test_fixture.h"
#include "source_server_hull_ray_candidate.h"
#include "live_static_geometry_child_services_test_fixture.h"

Trace traceService(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){
 require(current&&a==b&&mask==0x201400b&&(group==0||group==8),"live trace context");
 latestQuery={a,b,lo,hi};latestMask=mask;latestGroup=group;
 events.insert(events.end(),{6,current,group,mask});for(const auto& v:{a,b,lo,hi})for(float f:v)events.push_back(bits(f));
 const auto t=computeGeometry();events.insert(events.end(),{bits(t.fraction),t.allSolid,t.startSolid});return t;
}
#ifndef _WIN64
void liveTraceBoundary(CONTEXT& c){
 require(at<uintptr_t>(c.Esp+24)==player,"live trace actor");
 for(unsigned i=0;i<4;++i)latestQuery[i]=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+4+4*i));
 latestMask=at<uint32_t>(c.Esp+20);latestGroup=at<uint32_t>(c.Esp+28);
 require(latestQuery[0]==latestQuery[1]&&latestMask==0x201400b&&(latestGroup==0||latestGroup==8),"live original wrapper request");
 c.EFlags|=0x10000u; // Execute the intact original server wrapper.
}
#endif
int main(int argc,char** argv){try{
 require(argc==9,"server, entities, queries, child, engine, bsp, permutation, output required");
 childPath=argv[4];enginePath=argv[5];bspPath=argv[6];permutationPath=argv[7];outputBase=argv[8];
 std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n==93,"map entity count");unsigned authoredSpawn=0;
 for(unsigned i=0;i<n;++i){uint32_t size=0;require(bool(input.read(reinterpret_cast<char*>(&size),4))&&size<1024,"classname extent");std::string name(size,'\0');Vec p{};require(bool(input.read(name.data(),size))&&bool(input.read(reinterpret_cast<char*>(p.data()),12)),"map record");names.push_back(name);authoredPositions.push_back(p);if(name=="info_player_teamspawn"){require(!authoredSpawn,"one authored teamspawn fixture");authoredSpawn=i+1;}}
 require(authoredSpawn&&input.peek()==std::char_traits<char>::eof(),"map record extent");
 names.insert(names.end(),{"info_player_teamspawn","info_player_teamspawn","info_player_teamspawn","<null>"});authoredPositions.insert(authoredPositions.end(),{Vec{},Vec{},Vec{},Vec{}});
 std::array<std::array<Vec,4>,4> queries{};std::ifstream measured(argv[3],std::ios::binary);require(bool(measured.read(reinterpret_cast<char*>(queries.data()),sizeof(queries)))&&measured.peek()==std::char_traits<char>::eof(),"measured query extent");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);engineVtable[5]=uintptr_t(&liveEngine);engineObject=uintptr_t(engineVtable.data());at<uintptr_t>(0x10635ccc)=uintptr_t(&engineObject);at<uintptr_t>(0x1066f8bc)=uintptr_t(debugCvar.data());image.seal();
 PrivateX86BoundaryObserverFixture observer{{0x1010f010,0x103ef5a3,0x103eb9c7,0x10019790},composedBoundary};observer.configure(true);
#endif
 std::ofstream output(outputBase,std::ios::binary);require(bool(output),"output");unsigned cases=0;playerTeam=2;
 for(activeFace=0;activeFace<2;++activeFace)for(unsigned scenario=0;scenario<8;++scenario){
  entries.assign(names.size(),{});for(unsigned id=1;id<=names.size();++id)entries[id-1].origin=authoredPositions[id-1];
  auto enable=[&](unsigned id,const Vec& position,bool disabled=false){auto& e=entries.at(id-1);e.team=2;e.typed=true;e.disabled=disabled;e.origin=position;};
  previousId=0;serialMode=scenario==1?1u:0u;
  if(scenario<2){enable(authoredSpawn,authoredPositions[authoredSpawn-1]);if(scenario==1)previousId=authoredSpawn;}
  else if(scenario==3)enable(authoredSpawn,authoredPositions[authoredSpawn-1],true);
  else if(scenario==4)enable(n+1,queries[0][0]);
  else if(scenario==5)enable(n+1,queries[1][0]);
  else if(scenario==6){enable(n+1,queries[0][1]);enable(n+2,queries[1][1]);}
  else if(scenario==7){enable(n+1,Vec{});enable(n+2,queries[1][0]);}
  require(std::none_of(entries.begin(),entries.end(),[](const Entry& e){return e.dirty;}),"live clean fixture only");
  order.clear();for(unsigned id=1;id<=names.size();++id)order.push_back(id);if(scenario==5)std::reverse(order.begin(),order.end());if(scenario==6){order.clear();for(unsigned parity=0;parity<2;++parity)for(unsigned id=1;id<=names.size();++id)if(id%2==parity)order.push_back(id);}
  nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
  current=0;events.clear();composedRun();require(std::none_of(entries.begin(),entries.end(),[](const Entry& e){return e.dirty;}),"clean state preserved");
  std::vector<uint32_t> row{activeFace,scenario,selected,unsigned(selectedSuccess),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(const auto& e:entries)row.push_back(unsigned(e.dirty));output.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(output),"result write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 output.close();require(bool(output),"close");std::cout<<"{\"cases\":"<<cases<<",\"requests\":"<<requestNumber<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
