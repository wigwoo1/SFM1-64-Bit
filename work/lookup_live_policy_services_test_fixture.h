// Derived accepted clean-state composition; trace is a live service.
// Test-only composition. Original routines execute in the disposable x86 probe;
// x64 composes owned policies. No runtime creation order or team state inferred.
#include "classname_lookup_services_test_fixture.h"
#include "source_team_spawn_traversal_candidate.h"
#include "source_team_spawn_eligibility_candidate.h"
#include "source_spawn_occupancy_candidate.h"
using Vec=std::array<float,3>;
struct Entry { unsigned team=0; bool typed=true,disabled=false,dirty=false; Vec origin{}; };
struct Bounds { Vec view,minimum,maximum; };
struct Trace { float fraction; uint8_t allSolid,startSolid; };
const Bounds standing{{0,0,72},{-24,-24,0},{24,24,82}};
std::vector<Entry> entries;
std::vector<Vec> authoredPositions;
unsigned playerTeam=0,pattern=0,occupancy=0,zeroMode=0,current=0;
bool selectedSuccess=false;
uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
void lookupEvent(unsigned previous){events.insert(events.end(),{9,previous});}
void typeEvent(unsigned id){require(id&&id<=entries.size(),"type identity");current=id;events.insert(events.end(),{8,id,unsigned(entries[id-1].typed)});}
const Bounds& boundsService(){events.push_back(5);return standing;}
Trace traceService(const Vec&,const Vec&,const Vec&,const Vec&,uint32_t,unsigned);
Vec origin(unsigned id){require(id&&id<=entries.size()&&!entries[id-1].dirty,"clean transforms only");return entries[id-1].origin;}
void configureEntries(){entries.assign(names.size(),{});for(unsigned id=1;id<=names.size();++id){
 auto& e=entries[id-1];e.origin=authoredPositions[id-1];
 if(pattern==0)e.team=0;
 else if(pattern==1)e.team=2;
 else if(pattern==2)e.team=3;
 else if(pattern==3)e.team=id%4;
 else if(pattern==4){e.team=2;e.disabled=true;}
 else if(pattern==5){e.team=2;e.typed=false;e.disabled=true;}
 else if(pattern==6){e.team=2;e.typed=id%2==0;e.disabled=id%3==0;}
 else{e.team=(id%2)?2u:3u;e.disabled=id%2==0;}
 if(zeroMode&&names[id-1]=="info_player_teamspawn")e.origin={};
 }require(std::none_of(entries.begin(),entries.end(),[](const Entry& e){return e.dirty;}),"dirty input rejected");}
#ifndef _WIN64
std::array<uintptr_t,128> combinedSpawnTable{},rulesTable{};
std::array<uintptr_t,180> playerTable{};
std::array<uint8_t,0x400> playerBytes{};
uintptr_t player=0,rules=0,rulesVptr=0;
const Bounds* __fastcall boundsCallback(void* self,void*){require(uintptr_t(self)==rules,"rules bounds owner");return &boundsService();}
void liveTraceBoundary(CONTEXT&);
void composedBoundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){require(c.Ecx==0x1060eeb8&&std::strcmp(reinterpret_cast<const char*>(at<uintptr_t>(c.Esp+8)),"info_player_teamspawn")==0,"real lookup context");lookupEvent(entityId(at<uintptr_t>(c.Esp+4)));c.EFlags|=0x10000u;}
 else if(slot==1)O::returnCdecl(c,uint32_t(fold(at<int>(c.Esp+4))));
 else if(slot==2){
  const auto id=entityId(at<uintptr_t>(c.Esp+4));
  require(id&&at<uint32_t>(c.Esp+8)==0&&at<uintptr_t>(c.Esp+12)==0x1057c17c&&at<uintptr_t>(c.Esp+16)==0x105eb758&&at<uint32_t>(c.Esp+20)==0,"type arguments");
  typeEvent(id);O::returnCdecl(c,uint32_t(entries[id-1].typed?entityPointer(id):0));
 }else{require(slot==3,"live trace observer slot");liveTraceBoundary(c);}

}
void composedRun(){
 require(hole==0,"no missing slots in clean composition");prepare("info_player_teamspawn",0);
 combinedSpawnTable.fill(0);combinedSpawnTable[2]=uintptr_t(&getHandle);combinedSpawnTable[0x128/4]=0x10142f50;
 for(unsigned id=1;id<=names.size();++id){const auto p=entityPointer(id);const auto& e=entries[id-1];
  require(!e.dirty,"dirty native input rejected");at<uintptr_t>(p)=uintptr_t(combinedSpawnTable.data());at<uint32_t>(p+0x1ec)=e.team;at<uint8_t>(p+0x3ac)=uint8_t(e.disabled);std::memcpy(reinterpret_cast<void*>(p+0x280),e.origin.data(),12);require(at<uint32_t>(p+0x11c)==0,"native clean flag");
 }
 playerBytes.fill(0);player=uintptr_t(playerBytes.data());playerTable.fill(0);playerTable[0x2b4/4]=0x101b9f60;at<uintptr_t>(player)=uintptr_t(playerTable.data());at<uint32_t>(player+0x1ec)=playerTeam;
 rulesTable.fill(0);rulesTable[0x78/4]=uintptr_t(&boundsCallback);rulesVptr=uintptr_t(rulesTable.data());rules=uintptr_t(&rulesVptr);at<uintptr_t>(0x10636664)=rules;
 std::memcpy(reinterpret_cast<void*>(0x1060eeb8),list.data(),list.size());
 const auto beforeList=list;const auto beforeObjects=objects;const auto beforePlayer=playerBytes;const auto beforeSpawnTable=combinedSpawnTable;const auto beforeRulesTable=rulesTable;const auto beforePlayerTable=playerTable;
 auto hint=entityPointer(previousId);selectedSuccess=reinterpret_cast<bool(__thiscall*)(void*,const char*,uintptr_t*)>(0x10315f80)(reinterpret_cast<void*>(player),"info_player_teamspawn",&hint);selected=entityId(hint);
 require(list==beforeList&&objects==beforeObjects&&playerBytes==beforePlayer&&combinedSpawnTable==beforeSpawnTable&&rulesTable==beforeRulesTable&&playerTable==beforePlayerTable&&rulesVptr==uintptr_t(rulesTable.data())&&at<uintptr_t>(0x10636664)==rules&&std::memcmp(reinterpret_cast<void*>(0x1060eeb8),beforeList.data(),beforeList.size())==0,"composed native state mutation");
}
#else
struct QuietLookupHost:Host {void visited(unsigned){}void warnMissing(unsigned){throw std::runtime_error("missing slot excluded");}};
struct ComposedHost {
 QuietLookupHost lookup;
 unsigned next(unsigned id){lookupEvent(id);return sourceEntityClassnameLookupCandidate(lookup,id,"info_player_teamspawn");}
 unsigned playerTeam(){return ::playerTeam;}unsigned spawnTeam(){return entries[current-1].team;}
 bool spawnPredicate(){return true;}bool typedDisabled(){typeEvent(current);return entries[current-1].typed&&entries[current-1].disabled;}
 const Bounds& bounds(){return boundsService();}Vec origin(unsigned id){return ::origin(id);}Vec origin(){return origin(current);}
 uint32_t mask(unsigned id){require(id==1,"owned actor");return 0x201400b;}
 Trace trace(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned actor,unsigned group){require(actor==1,"owned trace actor");return traceService(a,b,lo,hi,mask,group);}
 bool strictOccupancy(const Vec& lo,const Vec& hi){return sourceSpawnOccupancyCandidate(*this,1u,lo,hi);}
 Trace relaxedOccupancy(const Vec& p,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){return trace(p,p,lo,hi,mask,1,group);}
 bool eligible(unsigned id,bool relaxed){current=id;return sourceTeamSpawnEligibilityCandidate(*this,relaxed);}
};
void composedRun(){ComposedHost host;selected=previousId;selectedSuccess=sourceTeamSpawnTraversalCandidate(host,selected);}
#endif
