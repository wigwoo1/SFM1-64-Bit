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
Trace traceService(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){
 require(current&&a==b&&mask==0x201400b&&(group==0||group==8),"trace context");
 const bool clear=(occupancy&(group==0?1:2))!=0;
 const Trace t{clear?1.f:0.f,0,0};
 events.insert(events.end(),{6,current,group,mask});
 for(const auto& v:{a,b,lo,hi})for(float f:v)events.push_back(bits(f));
 events.insert(events.end(),{bits(t.fraction),t.allSolid,t.startSolid});return t;
}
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
void composedBoundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){require(c.Ecx==0x1060eeb8&&std::strcmp(reinterpret_cast<const char*>(at<uintptr_t>(c.Esp+8)),"info_player_teamspawn")==0,"real lookup context");lookupEvent(entityId(at<uintptr_t>(c.Esp+4)));c.EFlags|=0x10000u;}
 else if(slot==1)O::returnCdecl(c,uint32_t(fold(at<int>(c.Esp+4))));
 else if(slot==2){
  const auto id=entityId(at<uintptr_t>(c.Esp+4));
  require(id&&at<uint32_t>(c.Esp+8)==0&&at<uintptr_t>(c.Esp+12)==0x1057c17c&&at<uintptr_t>(c.Esp+16)==0x105eb758&&at<uint32_t>(c.Esp+20)==0,"type arguments");
  typeEvent(id);O::returnCdecl(c,uint32_t(entries[id-1].typed?entityPointer(id):0));
 }else{
  require(slot==3&&at<uintptr_t>(c.Esp+24)==player,"trace actor");
  const auto a=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+4)),b=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+8));
  const auto lo=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+12)),hi=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+16));
  const auto t=traceService(a,b,lo,hi,at<uint32_t>(c.Esp+20),at<uint32_t>(c.Esp+28));
  const auto out=at<uintptr_t>(c.Esp+32);std::memset(reinterpret_cast<void*>(out),0,84);at<float>(out+44)=t.fraction;at<uint8_t>(out+54)=t.allSolid;at<uint8_t>(out+55)=t.startSolid;O::returnCdecl(c);
 }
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
int main(int argc,char** argv){try{
 require(argc==4,"server or -, input, output required");std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n>0&&n<1024,"map input count");
 for(unsigned i=0;i<n;++i){uint32_t size=0;require(bool(input.read(reinterpret_cast<char*>(&size),4))&&size<1024,"classname extent");std::string name(size,'\0');Vec p{};require(bool(input.read(name.data(),size))&&bool(input.read(reinterpret_cast<char*>(p.data()),12)),"entity record");names.push_back(name);authoredPositions.push_back(p);}require(input.peek()==std::char_traits<char>::eof(),"input trailing");
 names.insert(names.end(),{"info_player_teamspawn","info_player_teamspawn","info_player_teamspawn","<null>"});authoredPositions.insert(authoredPositions.end(),{Vec{1,2,3},Vec{},Vec{-4,5,6},Vec{}});
 std::vector<unsigned> hints{0,n,n+1,n+2,n+3,n+4};for(unsigned id=1;id<=n;++id)if(names[id-1]=="info_player_teamspawn")hints.push_back(id);std::sort(hints.begin(),hints.end());hints.erase(std::unique(hints.begin(),hints.end()),hints.end());
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f010,0x103ef5a3,0x103eb9c7,0x10019790},composedBoundary};observer.configure(true);
#endif
 std::ofstream output(argv[3],std::ios::binary);require(bool(output),"output");unsigned cases=0;
 for(unsigned permutation=0;permutation<3;++permutation){order.clear();for(unsigned id=1;id<=names.size();++id)order.push_back(id);if(permutation==1)std::reverse(order.begin(),order.end());if(permutation==2){order.clear();for(unsigned parity=0;parity<2;++parity)for(unsigned id=1;id<=names.size();++id)if(id%2==parity)order.push_back(id);}nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
 for(unsigned hint:hints)for(serialMode=0;serialMode<3;++serialMode)for(playerTeam=0;playerTeam<4;++playerTeam)for(pattern=0;pattern<8;++pattern)for(occupancy=0;occupancy<4;++occupancy)for(zeroMode=0;zeroMode<2;++zeroMode){
  previousId=hint;configureEntries();events.clear();current=0;composedRun();require(std::none_of(entries.begin(),entries.end(),[](const Entry& e){return e.dirty;}),"owned clean state");
  std::vector<uint32_t> row{permutation,previousId,serialMode,playerTeam,pattern,occupancy,zeroMode,selected,unsigned(selectedSuccess),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(const auto& e:entries)row.push_back(unsigned(e.dirty));output.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(output),"write");++cases;
 }}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 output.close();require(bool(output),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
