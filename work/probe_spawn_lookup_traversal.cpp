#include "classname_lookup_services_test_fixture.h"
#include "source_team_spawn_traversal_candidate.h"
using Vec=std::array<float,3>;
std::vector<Vec> positions;std::vector<uint8_t> dirtyFlags;
unsigned eligibilityProfile=0,zeroMode=0,dirtyMode=0;bool success=false;
bool suppliedEligibility(unsigned id,bool pass){const bool result=eligibilityProfile==1||(eligibilityProfile==2&&pass)||(eligibilityProfile==3&&((id+unsigned(pass))%2==0));events.insert(events.end(),{5,id,unsigned(pass),unsigned(result)});return result;}
Vec queryOrigin(unsigned id){if(dirtyFlags[id-1]){events.insert(events.end(),{6,id});dirtyFlags[id-1]=0;}return positions[id-1];}
#ifndef _WIN64
void combinedBoundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot<2){boundary(slot,c);return;}
 if(slot==2){require(c.Ecx==0x5678&&at<uintptr_t>(c.Esp+8)==0x1234,"chooser eligibility owners");const auto id=entityId(at<uintptr_t>(c.Esp+4));const auto pass=at<uint32_t>(c.Esp+12)&255u;require(id&&pass<2,"eligibility args");O::returnCdecl(c,suppliedEligibility(id,pass!=0));c.Esp+=12;}
 else{require(slot==3,"unexpected chooser service");const auto id=entityId(c.Ecx);require(id&&dirtyFlags[id-1],"dirty owner");(void)queryOrigin(id);at<uint32_t>(c.Ecx+0x11c)&=~0x800u;O::returnCdecl(c);}
}
void combinedRun(){prepare("info_player_teamspawn",0);for(unsigned id=1;id<=names.size();++id){std::memcpy(objects[id-1].data()+0x280,positions[id-1].data(),12);at<uint32_t>(entityPointer(id)+0x11c)=dirtyFlags[id-1]?0x800:0;}
 // Populate the original global-list host with the same stable node links.
 std::memcpy(reinterpret_cast<void*>(0x1060eeb8),list.data(),list.size());at<uintptr_t>(0x10636664)=0x5678;const auto listBefore=list;auto objectBefore=objects;
 auto selectedPointer=entityPointer(previousId);success=reinterpret_cast<bool(__thiscall*)(void*,const char*,uintptr_t*)>(0x10315f80)(reinterpret_cast<void*>(0x1234),"info_player_teamspawn",&selectedPointer);selected=entityId(selectedPointer);
 for(unsigned i=0;i<names.size();++i){const uint32_t flags=dirtyFlags[i]?0x800:0;std::memcpy(objectBefore[i].data()+0x11c,&flags,4);}require(objects==objectBefore&&list==listBefore&&std::memcmp(reinterpret_cast<void*>(0x1060eeb8),listBefore.data(),listBefore.size())==0,"combined lookup changed unrelated state");
}
#else
struct ChooserHost{Host lookup;unsigned next(unsigned id){return sourceEntityClassnameLookupCandidate(lookup,id,"info_player_teamspawn");}bool eligible(unsigned id,bool pass){return suppliedEligibility(id,pass);}Vec origin(unsigned id){return queryOrigin(id);}};
void combinedRun(){ChooserHost host;selected=previousId;success=sourceTeamSpawnTraversalCandidate(host,selected);}
#endif
int main(int argc,char** argv){try{require(argc==4,"server or -, input, output required");std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n>0&&n<1024,"map input count");for(unsigned i=0;i<n;++i){uint32_t bytes;require(bool(input.read(reinterpret_cast<char*>(&bytes),4))&&bytes<1024,"name extent");std::string s(bytes,'\0');Vec p{};require(bool(input.read(s.data(),bytes))&&bool(input.read(reinterpret_cast<char*>(p.data()),12)),"entity fields");names.push_back(s);positions.push_back(p);}require(input.peek()==std::char_traits<char>::eof(),"input trailing");
 names.insert(names.end(),{"info_player_teamspawn","info_player_teamspawn","info_player_teamspawn","<null>"});positions.insert(positions.end(),{Vec{1,2,3},Vec{0,0,0},Vec{-4,5,6},Vec{}});const auto originalPositions=positions;
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f054,0x103ef5a3,0x102f9b00,0x100bc510},combinedBoundary};observer.configure(true);
#endif
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(unsigned permutation=0;permutation<3;++permutation){order.clear();for(unsigned i=1;i<=names.size();++i)order.push_back(i);if(permutation==1)std::reverse(order.begin(),order.end());if(permutation==2){order.clear();for(unsigned parity=0;parity<2;++parity)for(unsigned i=1;i<=names.size();++i)if(i%2==parity)order.push_back(i);}nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
 for(unsigned holes:{0u,3u,7u})for(previousId=0;previousId<=names.size();++previousId)for(serialMode=0;serialMode<3;++serialMode)for(eligibilityProfile=0;eligibilityProfile<4;++eligibilityProfile)for(zeroMode=0;zeroMode<2;++zeroMode)for(dirtyMode=0;dirtyMode<2;++dirtyMode){hole=holes;positions=originalPositions;dirtyFlags.assign(names.size(),uint8_t(dirtyMode));if(zeroMode)for(unsigned i=0;i<positions.size();++i)if(i%2==0)positions[i]={};events.clear();combinedRun();std::vector<uint32_t> row{permutation,hole,previousId,serialMode,eligibilityProfile,zeroMode,dirtyMode,selected,unsigned(success),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());for(auto d:dirtyFlags)row.push_back(d);out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
