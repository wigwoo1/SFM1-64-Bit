#include "source_map_spawn_selection_candidate.h"
#include "source_server_owner_handle_candidate.h"
#include "outer_spawn_cache_services_test_fixture.h"

unsigned cacheMode=0,worldState=0,present=1,outerSelected=0,typedSelected=99;
std::array<uint32_t,4> caches{},initialCaches{};
unsigned authoredSpawn=0;
uint32_t initialCache(){
 if(cacheMode==0)return UINT32_MAX;
 if(cacheMode==3)return 0x70000u|uint32_t(names.size());
 const auto identity=cacheMode==4?95u:authoredSpawn;
 return ((cacheMode==2?8u:7u)<<16)|(identity-1);
}
uint32_t slotSerial(unsigned index){return cacheMode==5&&index==authoredSpawn-1?0x10007u:7u;}
unsigned outerTypeService(unsigned id){require(id<=names.size(),"outer type identity");const auto result=id&&entries[id-1].typed?id:0;events.insert(events.end(),{12,id,result});return result;}
unsigned worldService(){const auto result=worldState==0?unsigned(names.size()+1):0u;events.insert(events.end(),{10,result});return result;}
void warningServiceOuter(){events.insert(events.end(),{11,unsigned(playerTeam>=2)});}

#ifndef _WIN64
std::array<uintptr_t,6> networkTable{};
uintptr_t networkVptr=0;
std::array<uint8_t,0x20> edict{};
std::array<uint8_t,0x60> worldGlobals{};
uint32_t worldObject=0;
void* __fastcall worldEntityCallback(void* self,void*){require(uintptr_t(self)==uintptr_t(&networkVptr),"world interface owner");return worldService()?&worldObject:nullptr;}
void __cdecl outerWarning(const char*,const char* classname){require(std::strcmp(classname,playerTeam>=2?"info_player_teamspawn":"")==0,"outer warning classname");warningServiceOuter();}
void outerTypeBoundary(CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 const auto id=entityId(at<uintptr_t>(c.Esp+4));
 require(at<uint32_t>(c.Esp+8)==0&&at<uintptr_t>(c.Esp+12)==0x1057c17c&&at<uintptr_t>(c.Esp+16)==0x105eb758&&at<uint32_t>(c.Esp+20)==0,"outer/composed RTTI arguments");
 const auto returning=at<uintptr_t>(c.Esp);
 if(returning==0x102f9b70){require(id!=0,"eligibility cast nonnull");typeEvent(id);O::returnCdecl(c,uint32_t(entries[id-1].typed?entityPointer(id):0));}
 else{require(returning==0x10317e20,"outer cast return site");O::returnCdecl(c,uint32_t(entityPointer(outerTypeService(id))));}
}
void runOuter(){
 prepareOuterFixture();at<uintptr_t>(player+0x17fc)=99;
 for(unsigned index=0;index<=names.size();++index)at<uint32_t>(uintptr_t(list.data())+8+16*index)=slotSerial(index);
 // The extra, unlinked slot has matching serial but no live entity.
 require(at<uintptr_t>(uintptr_t(list.data())+4+16*names.size())==0,"null cache slot");
 std::memcpy(reinterpret_cast<void*>(0x1060eeb8),list.data(),list.size());at<uintptr_t>(0x105a01e0)=uintptr_t(list.data());
 for(unsigned team=0;team<4;++team)at<uint32_t>(0x106d6c88+4*team)=initialCaches[team];
 networkTable.fill(0);networkTable[5]=uintptr_t(&worldEntityCallback);networkVptr=uintptr_t(networkTable.data());edict.fill(0);worldGlobals.fill(0);
 at<uint32_t>(uintptr_t(edict.data()))=worldState==2?2:0;at<uintptr_t>(uintptr_t(edict.data())+12)=worldState==3?0:uintptr_t(&networkVptr);
 at<uintptr_t>(uintptr_t(worldGlobals.data())+0x58)=worldState==1?0:uintptr_t(edict.data());at<uintptr_t>(0x10635ca0)=uintptr_t(worldGlobals.data());at<uintptr_t>(0x1043c234)=uintptr_t(&outerWarning);
 const auto beforeList=list;const auto beforeObjects=objects;auto beforePlayer=playerBytes;const auto beforeEdict=edict;const auto beforeGlobals=worldGlobals;const auto beforeNetwork=networkTable;const auto beforeSpawn=combinedSpawnTable;const auto beforeRules=rulesTable;const auto beforePlayerTable=playerTable;
 const auto result=uintptr_t(reinterpret_cast<void*(__thiscall*)(void*)>(0x10317d70)(reinterpret_cast<void*>(player)));
 outerSelected=result==uintptr_t(&worldObject)?unsigned(names.size()+1):entityId(result);
 const auto typed=at<uintptr_t>(player+0x17fc);typedSelected=typed==99?99u:entityId(typed);
 for(unsigned team=0;team<4;++team){caches[team]=at<uint32_t>(0x106d6c88+4*team);if(team!=playerTeam)require(caches[team]==initialCaches[team],"other team cache changed");}
 std::memcpy(beforePlayer.data()+0x17fc,&typed,sizeof(typed));
 require(playerBytes==beforePlayer&&list==beforeList&&objects==beforeObjects&&edict==beforeEdict&&worldGlobals==beforeGlobals&&networkTable==beforeNetwork&&combinedSpawnTable==beforeSpawn&&rulesTable==beforeRules&&playerTable==beforePlayerTable&&networkVptr==uintptr_t(networkTable.data())&&rulesVptr==uintptr_t(rulesTable.data())&&worldObject==0&&at<uintptr_t>(0x105a01e0)==uintptr_t(list.data())&&at<uintptr_t>(0x10635ca0)==uintptr_t(worldGlobals.data())&&at<uintptr_t>(0x10636664)==rules&&std::memcmp(reinterpret_cast<void*>(0x1060eeb8),beforeList.data(),beforeList.size())==0,"outer changed unrelated fixture state");
}
#else
struct OuterHost {
 ComposedHost inner;
 unsigned team(){return playerTeam;}
 unsigned recentSpawn(){struct Slot{uintptr_t entity;uint32_t serial;};return unsigned(sourceServerOwnerHandleCandidate(caches[playerTeam],[](uint16_t index){require(index<=names.size(),"fixture cache index");return Slot{index==names.size()?0u:uintptr_t(index+1),slotSerial(index)};}));}
 bool chooseTeamSpawn(unsigned& id){return sourceTeamSpawnTraversalCandidate(inner,id);}
 void cacheSpawn(unsigned id){caches[playerTeam]=id?handleService(id):UINT32_MAX;}
 void storeTypedSpawn(unsigned id){typedSelected=outerTypeService(id);}
 unsigned worldEntity(){return worldState==0||worldState==4?worldService():0u;}
 void warnMissingSpawn(bool teamSpawn){require(teamSpawn==(playerTeam>=2),"owned warning context");warningServiceOuter();}
};
void runOuter(){OuterHost host;outerSelected=sourceMapSelectSpawnCandidate(host);}
#endif

int main(int argc,char** argv){try{
 require(argc==4,"server or -, entities, output required");std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n==93,"map count");
 for(unsigned i=0;i<n;++i){uint32_t bytes=0;require(bool(input.read(reinterpret_cast<char*>(&bytes),4))&&bytes<1024,"classname extent");std::string name(bytes,'\0');Vec p{};require(bool(input.read(name.data(),bytes))&&bool(input.read(reinterpret_cast<char*>(p.data()),12)),"map entity record");names.push_back(name);authoredPositions.push_back(p);if(name=="info_player_teamspawn"){require(!authoredSpawn,"single authored spawn fixture");authoredSpawn=i+1;}}
 require(input.peek()==std::char_traits<char>::eof()&&authoredSpawn,"map extent");
 names.insert(names.end(),{"info_player_teamspawn","info_player_teamspawn","info_player_teamspawn","<null>"});authoredPositions.insert(authoredPositions.end(),{Vec{1,2,3},Vec{},Vec{-4,5,6},Vec{}});const auto originalNames=names;
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f010,0x103ef5a3,0x103eb9c7,0x10019790},composedBoundary};observer.configure(true);
#endif
 std::ofstream output(argv[3],std::ios::binary);require(bool(output),"output");unsigned cases=0;
 for(unsigned permutation=0;permutation<3;++permutation)for(playerTeam=0;playerTeam<4;++playerTeam)for(cacheMode=0;cacheMode<6;++cacheMode)for(present=0;present<2;++present)for(worldState=0;worldState<5;++worldState)for(unsigned profile:{1u,2u,4u,5u})for(occupancy=0;occupancy<4;++occupancy)for(zeroMode=0;zeroMode<2;++zeroMode){
  if(playerTeam<2){if(!present||profile!=1||occupancy||zeroMode)continue;}
  else if(present){if(worldState)continue;}else if(profile!=1||occupancy||zeroMode)continue;
  names=originalNames;pattern=profile;configureEntries();if(!present)for(auto& name:names)if(name=="info_player_teamspawn")name="fixture_nonspawn";
  order.clear();for(unsigned id=1;id<=names.size();++id)order.push_back(id);if(permutation==1)std::reverse(order.begin(),order.end());if(permutation==2){order.clear();for(unsigned parity=0;parity<2;++parity)for(unsigned id=1;id<=names.size();++id)if(id%2==parity)order.push_back(id);}nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
  initialCaches={0x11110000,0x22220001,0x33330002,0x44440003};initialCaches[playerTeam]=initialCache();caches=initialCaches;typedSelected=99;outerSelected=0;current=0;events.clear();runOuter();
  std::vector<uint32_t> row{permutation,playerTeam,cacheMode,present,worldState,pattern,occupancy,zeroMode,outerSelected,typedSelected,caches[0],caches[1],caches[2],caches[3],uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(const auto& entry:entries){require(!entry.dirty,"clean state preserved");row.push_back(unsigned(entry.dirty));}output.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(output),"write");++cases;
 }
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 output.close();require(bool(output),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
