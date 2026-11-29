#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "source_team_spawn_traversal_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif

void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
using Vec=std::array<float,3>;
unsigned count=0,policy=0,zeroMask=0,dirtyMask=0,activeDirty=0;
std::vector<uint32_t> events;
unsigned next(unsigned from){unsigned to=from<count?from+1:0;events.insert(events.end(),{1,from,to});return to;}
bool eligible(unsigned value,bool relaxed){const auto bits=(policy>>(2*(value-1)))&3;const bool result=(bits&(relaxed?2:1))!=0;events.insert(events.end(),{2,value,unsigned(relaxed),unsigned(result)});return result;}
Vec origin(unsigned value){if(activeDirty&(1u<<(value-1))){events.insert(events.end(),{3,value});activeDirty&=~(1u<<(value-1));}return zeroMask&(1u<<(value-1))?Vec{0.f,-0.f,0.f}:Vec{float(value),-2.f,3.f};}
unsigned selected=0;bool success=false;
#ifndef _WIN64
std::array<std::array<uint8_t,0x300>,3> objects{};
uintptr_t actor=0x1234;
uintptr_t ptr(unsigned id){return id?reinterpret_cast<uintptr_t>(objects.at(id-1).data()):0;}
unsigned id(uintptr_t p){for(unsigned i=1;i<=count;++i)if(ptr(i)==p)return i;require(p==0,"foreign spawn");return 0;}
template<class T>T& at(uintptr_t p){return *reinterpret_cast<T*>(p);}
void boundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){require(c.Ecx==0x1060eeb8,"entity list owner");require(std::strcmp(reinterpret_cast<const char*>(at<uintptr_t>(c.Esp+8)),"info_player_teamspawn")==0,"class lookup");const auto result=next(id(at<uintptr_t>(c.Esp+4)));O::returnCdecl(c,uint32_t(ptr(result)));c.Esp+=8;}
 else if(slot==1){require(c.Ecx==0x5678&&at<uintptr_t>(c.Esp+8)==actor,"eligibility context");const auto value=id(at<uintptr_t>(c.Esp+4));const auto relaxed=at<uint32_t>(c.Esp+12)&0xffu;require(relaxed<2&&value,"eligibility fields");O::returnCdecl(c,eligible(value,relaxed!=0));c.Esp+=12;}
 else {require(slot==2,"unexpected boundary");const auto value=id(c.Ecx);require(value&&(dirtyMask&(1u<<(value-1))),"dirty origin owner");events.insert(events.end(),{3,value});at<uint32_t>(c.Ecx+0x11c)&=~0x800u;O::returnCdecl(c);}
}
void run(unsigned cached){for(unsigned i=1;i<=count;++i){auto& b=objects[i-1];b.fill(0);const Vec v=zeroMask&(1u<<(i-1))?Vec{0.f,-0.f,0.f}:Vec{float(i),-2.f,3.f};std::memcpy(b.data()+0x280,v.data(),12);at<uint32_t>(ptr(i)+0x11c)=dirtyMask&(1u<<(i-1))?0x800:0;}
 at<uintptr_t>(0x10636664)=0x5678;auto value=ptr(cached);
 success=reinterpret_cast<bool(__thiscall*)(void*,const char*,uintptr_t*)>(0x10315f80)(reinterpret_cast<void*>(actor),"info_player_teamspawn",&value);selected=id(value);
}
#else
struct Host{unsigned next(unsigned e){return ::next(e);}bool eligible(unsigned e,bool relaxed){return ::eligible(e,relaxed);}Vec origin(unsigned e){return ::origin(e);}};
void run(unsigned cached){Host host;activeDirty=dirtyMask;selected=cached;success=sourceTeamSpawnTraversalCandidate(host,selected);}
#endif
int main(int argc,char** argv){try{require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f010,0x102f9b00,0x100bc510,0x10002800},boundary};observer.configure(true);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");unsigned cases=0;
 for(count=0;count<=3;++count)for(unsigned cached=0;cached<=count;++cached)for(policy=0;policy<(1u<<(2*count));++policy)for(zeroMask=0;zeroMask<(1u<<count);++zeroMask)for(dirtyMask=0;dirtyMask<(1u<<count);++dirtyMask){events.clear();run(cached);std::vector<uint32_t> row{count,cached,policy,zeroMask,dirtyMask,selected,unsigned(success),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
