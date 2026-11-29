#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>
#include "source_team_spawn_eligibility_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
using Vec=std::array<float,3>;
struct Bounds{Vec view,minimum,maximum;} standing{{0,0,72},{-24,-24,0},{24,24,82}};
struct Trace{float fraction;uint8_t allSolid,startSolid;};
unsigned playerTeam=0,spawnTeam=0,predicate=0,typed=0,disabled=0,dirty=0,relaxed=0,clear=0,traceCase=0;
bool activeDirty=false;std::vector<uint32_t> events;
const Vec position{1024.03125f,-3057.125f,-406.178955078125f};
uint32_t bits(float v){uint32_t n;std::memcpy(&n,&v,4);return n;}
float floating(uint32_t n){float v;std::memcpy(&v,&n,4);return v;}
Trace result(){const std::array<uint32_t,8> f{0,0x3f000000,0x3f800000,0x3f800001,0x7fc01234,0x80000000,0x7f800000,0xff800000};if(traceCase<8)return {floating(f[traceCase]),0,0};const auto flag=traceCase-8;return {1.f,uint8_t(flag==0?1:flag==2?2:flag==4?255:0),uint8_t(flag==1?1:flag==3?2:flag==5?255:0)};}
void vectors(unsigned event,const Vec& a,const Vec& b){events.push_back(event);for(float v:a)events.push_back(bits(v));for(float v:b)events.push_back(bits(v));}
bool predicateService(){events.push_back(1);return predicate!=0;}
bool typeService(){events.insert(events.end(),{2,typed});return typed&&disabled;}
const Bounds& boundsService(){events.push_back(3);return standing;}
void dirtyService(){events.push_back(4);activeDirty=false;}
bool strictService(const Vec& a,const Vec& b){vectors(5,a,b);return clear!=0;}
Trace traceService(const Vec& p,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){vectors(6,p,p);vectors(7,lo,hi);events.insert(events.end(),{mask,group});return result();}
bool eligible=false;
#ifndef _WIN64
alignas(4)std::array<uint8_t,0x400> spawnBytes{},playerBytes{};
std::array<uintptr_t,128> spawnTable{},ruleTable{};
uintptr_t spawn=0,player=0,rule=0;
template<class T>T& at(uintptr_t p){return *reinterpret_cast<T*>(p);}
bool __fastcall predicateCallback(void* self,void*,void* who){require(uintptr_t(self)==spawn&&uintptr_t(who)==player,"predicate owners");return predicateService();}
const Bounds* __fastcall boundsCallback(void* self,void*){require(uintptr_t(self)==rule,"bounds owner");return &boundsService();}
void boundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){require(at<uintptr_t>(c.Esp+4)==spawn&&at<uint32_t>(c.Esp+8)==0&&at<uintptr_t>(c.Esp+12)==0x1057c17c&&at<uintptr_t>(c.Esp+16)==0x105eb758&&at<uint32_t>(c.Esp+20)==0,"type cast args");(void)typeService();O::returnCdecl(c,uint32_t(typed?spawn:0));}
 else if(slot==1){require(at<uintptr_t>(c.Esp+4)==player,"strict actor");const auto a=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+8)),b=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+12));O::returnCdecl(c,strictService(a,b));}
 else if(slot==2){const auto p=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+4)),end=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+8));require(p==end&&at<uintptr_t>(c.Esp+24)==player,"relaxed actor/end");const auto lo=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+12)),hi=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+16));const auto t=traceService(p,lo,hi,at<uint32_t>(c.Esp+20),at<uint32_t>(c.Esp+28));require(at<uint32_t>(c.Esp+20)==0x201400b&&at<uint32_t>(c.Esp+28)==8,"trace mask/group");const auto out=at<uintptr_t>(c.Esp+32);std::memset(reinterpret_cast<void*>(out),0,84);at<float>(out+44)=t.fraction;at<uint8_t>(out+54)=t.allSolid;at<uint8_t>(out+55)=t.startSolid;O::returnCdecl(c);}
 else {require(slot==3&&c.Ecx==spawn&&activeDirty,"dirty owner");dirtyService();at<uint32_t>(spawn+0x11c)&=~0x800u;O::returnCdecl(c);}
}
void run(){spawnBytes.fill(0);playerBytes.fill(0);spawn=uintptr_t(spawnBytes.data());player=uintptr_t(playerBytes.data());uintptr_t ruleObject=uintptr_t(ruleTable.data());rule=uintptr_t(&ruleObject);spawnTable.fill(0);ruleTable.fill(0);
 spawnTable[0x128/4]=predicate==2?0x10142f50:uintptr_t(&predicateCallback);ruleTable[0x78/4]=uintptr_t(&boundsCallback);
 at<uintptr_t>(spawn)=uintptr_t(spawnTable.data());at<uint32_t>(spawn+0x1ec)=spawnTeam;at<uint32_t>(player+0x1ec)=playerTeam;at<uint8_t>(spawn+0x3ac)=uint8_t(disabled);at<uint32_t>(spawn+0x11c)=dirty?0x800:0;std::memcpy(spawnBytes.data()+0x280,position.data(),12);
 const auto playerBefore=playerBytes;auto spawnExpected=spawnBytes;
 eligible=reinterpret_cast<bool(__thiscall*)(void*,void*,void*,bool)>(0x102f9b00)(reinterpret_cast<void*>(rule),reinterpret_cast<void*>(spawn),reinterpret_cast<void*>(player),relaxed!=0);
 if(!activeDirty){uint32_t flags=0;std::memcpy(spawnExpected.data()+0x11c,&flags,4);}
 require(playerBytes==playerBefore&&spawnBytes==spawnExpected,"eligibility changed unrelated object bytes");
 // The actual teamspawn predicate has no service event; record only supplied predicates.
}
#else
struct Host{
 unsigned playerTeam(){return ::playerTeam;}unsigned spawnTeam(){return ::spawnTeam;}
 bool spawnPredicate(){return predicate==2?true:predicateService();}bool typedDisabled(){return typeService();}
 const Bounds& bounds(){return boundsService();}Vec origin(){if(activeDirty)dirtyService();return position;}
 bool strictOccupancy(const Vec& a,const Vec& b){return strictService(a,b);}
 Trace relaxedOccupancy(const Vec& p,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){return traceService(p,lo,hi,mask,group);}
};
void run(){Host host;eligible=sourceTeamSpawnEligibilityCandidate(host,relaxed!=0);}
#endif
int main(int argc,char** argv){try{require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x103eb9c7,0x10268120,0x10019790,0x100bc510},boundary};observer.configure(true);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(playerTeam=0;playerTeam<4;++playerTeam)for(spawnTeam=0;spawnTeam<4;++spawnTeam)for(predicate=0;predicate<3;++predicate)for(typed=0;typed<2;++typed)for(disabled=0;disabled<2;++disabled)for(dirty=0;dirty<2;++dirty)for(relaxed=0;relaxed<2;++relaxed)for(clear=0;clear<2;++clear)for(traceCase=0;traceCase<14;++traceCase){activeDirty=dirty!=0;events.clear();run();std::vector<uint32_t> row{playerTeam,spawnTeam,predicate,typed,disabled,dirty,relaxed,clear,traceCase,unsigned(eligible),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
