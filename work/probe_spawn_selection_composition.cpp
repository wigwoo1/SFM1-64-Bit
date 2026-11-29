// Reuse accepted service codecs while executing a new combined policy chain.
#include "spawn_eligibility_services_test_fixture.h"
#include "source_team_spawn_traversal_candidate.h"
#include "source_spawn_occupancy_candidate.h"
struct Entry{unsigned team=0;bool typed=false,disabled=false,dirty=false;Vec origin{};};
std::array<Entry,3> entries{};unsigned length=0,pattern=0,zeroMask=0,dirtyMask=0,occupancy=0,current=0;
unsigned nextEntry(unsigned from){const auto to=from<length?from+1:0;events.insert(events.end(),{9,from,to});return to;}
void chooseTrace(unsigned group){traceCase=(occupancy&(group==0?1:2))?2:0;}
#ifndef _WIN64
std::array<std::array<uint8_t,0x400>,3> spawnStorage{};
uintptr_t objectPointer(unsigned id){return id?uintptr_t(spawnStorage.at(id-1).data()):0;}
unsigned objectId(uintptr_t p){for(unsigned i=1;i<=length;++i)if(objectPointer(i)==p)return i;require(p==0,"foreign selected object");return 0;}
void composedBoundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){current=objectId(at<uintptr_t>(c.Esp+4));require(current!=0,"cast null");spawn=objectPointer(current);typed=entries[current-1].typed;disabled=entries[current-1].disabled;events.insert(events.end(),{8,current});boundary(0,c);}
 else if(slot==1){require(c.Ecx==0x1060eeb8,"list owner");require(std::strcmp(reinterpret_cast<const char*>(at<uintptr_t>(c.Esp+8)),"info_player_teamspawn")==0,"spawn classname");O::returnCdecl(c,uint32_t(objectPointer(nextEntry(objectId(at<uintptr_t>(c.Esp+4))))));c.Esp+=8;}
 else if(slot==2){const auto a=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+4)),b=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+8));const auto lo=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+12)),hi=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+16));const auto group=at<uint32_t>(c.Esp+28);require(group==0||group==8,"occupancy group");require(at<uint32_t>(c.Esp+20)==0x201400b&&at<uintptr_t>(c.Esp+24)==player&&a==b,"occupancy context");chooseTrace(group);const auto t=traceService(a,lo,hi,0x201400b,group);const auto out=at<uintptr_t>(c.Esp+32);std::memset(reinterpret_cast<void*>(out),0,84);at<float>(out+44)=t.fraction;at<uint8_t>(out+54)=t.allSolid;at<uint8_t>(out+55)=t.startSolid;O::returnCdecl(c);}
 else {require(slot==3,"unknown composed service");const auto id=objectId(c.Ecx);require(id&&entries[id-1].dirty,"dirty spawn");entries[id-1].dirty=false;events.push_back(4);at<uint32_t>(c.Ecx+0x11c)&=~0x800u;O::returnCdecl(c);}
}
unsigned selectedId=0;bool selectedSuccess=false;
void composedRun(unsigned cached){playerBytes.fill(0);player=uintptr_t(playerBytes.data());std::array<uintptr_t,180> playerTable{};playerTable[0x2b4/4]=0x101b9f60;at<uintptr_t>(player)=uintptr_t(playerTable.data());at<unsigned>(player+0x1ec)=playerTeam;
 ruleTable.fill(0);ruleTable[0x78/4]=uintptr_t(&boundsCallback);uintptr_t ruleObject=uintptr_t(ruleTable.data());rule=uintptr_t(&ruleObject);at<uintptr_t>(0x10636664)=rule;spawnTable.fill(0);spawnTable[0x128/4]=0x10142f50;
 for(unsigned i=1;i<=length;++i){auto& b=spawnStorage[i-1];b.fill(0);const auto p=objectPointer(i);at<uintptr_t>(p)=uintptr_t(spawnTable.data());at<unsigned>(p+0x1ec)=entries[i-1].team;at<uint8_t>(p+0x3ac)=uint8_t(entries[i-1].disabled);at<unsigned>(p+0x11c)=entries[i-1].dirty?0x800:0;std::memcpy(b.data()+0x280,entries[i-1].origin.data(),12);}
 const auto beforePlayer=playerBytes;auto beforeSpawns=spawnStorage;auto selected=objectPointer(cached);
 selectedSuccess=reinterpret_cast<bool(__thiscall*)(void*,const char*,uintptr_t*)>(0x10315f80)(reinterpret_cast<void*>(player),"info_player_teamspawn",&selected);selectedId=objectId(selected);
 for(unsigned i=0;i<length;++i){const unsigned flags=entries[i].dirty?0x800:0;std::memcpy(beforeSpawns[i].data()+0x11c,&flags,4);}require(beforePlayer==playerBytes&&beforeSpawns==spawnStorage,"composed policy changed unrelated state");
}
#else
unsigned selectedId=0;bool selectedSuccess=false;
struct ComposedHost{
 unsigned next(unsigned id){return nextEntry(id);}
 unsigned playerTeam(){return ::playerTeam;}unsigned spawnTeam(){return entries[current-1].team;}
 bool spawnPredicate(){return true;}bool typedDisabled(){events.insert(events.end(),{8,current});typed=entries[current-1].typed;disabled=entries[current-1].disabled;return typeService();}
 const Bounds& bounds(){return boundsService();}
 Vec origin(unsigned id){auto& e=entries[id-1];if(e.dirty){events.push_back(4);e.dirty=false;}return e.origin;}
 Vec origin(){return origin(current);}
 uint32_t mask(unsigned){return 0x201400b;}
 Trace trace(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned who,unsigned group){require(a==b&&who==1,"owned stationary context");chooseTrace(group);return traceService(a,lo,hi,mask,group);}
 bool strictOccupancy(const Vec& lo,const Vec& hi){return sourceSpawnOccupancyCandidate(*this,1u,lo,hi);}
 Trace relaxedOccupancy(const Vec& p,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){return trace(p,p,lo,hi,mask,1,group);}
 bool eligible(unsigned id,bool pass){current=id;return sourceTeamSpawnEligibilityCandidate(*this,pass);}
};
void composedRun(unsigned cached){ComposedHost host;selectedId=cached;selectedSuccess=sourceTeamSpawnTraversalCandidate(host,selectedId);}
#endif
int main(int argc,char** argv){try{require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x103eb9c7,0x1010f010,0x10019790,0x100bc510},composedBoundary};observer.configure(true);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(length=0;length<=3;++length)for(unsigned cached=0;cached<=length;++cached)for(playerTeam=0;playerTeam<4;++playerTeam)for(pattern=0;pattern<16;++pattern)for(zeroMask=0;zeroMask<(1u<<length);++zeroMask)for(dirtyMask=0;dirtyMask<(1u<<length);++dirtyMask)for(occupancy=0;occupancy<4;++occupancy){
 for(unsigned i=0;i<length;++i)entries[i]={(pattern>>(2*i))&3,!(pattern&8)||i%2==0,(pattern&(1u<<i))!=0,(dirtyMask&(1u<<i))!=0,zeroMask&(1u<<i)?Vec{}:Vec{float(i+1)*64,-3057,-406.178955078125f}};
 events.clear();composedRun(cached);std::vector<uint32_t> row{length,cached,playerTeam,pattern,zeroMask,dirtyMask,occupancy,selectedId,unsigned(selectedSuccess),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(unsigned i=0;i<length;++i)row.push_back(unsigned(entries[i].dirty));out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
