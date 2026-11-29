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
#include "source_spawn_occupancy_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
using Vec=std::array<float,3>;
struct Trace{float fraction;uint8_t allSolid,startSolid;};
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
uint32_t bits(float v){uint32_t n;std::memcpy(&n,&v,4);return n;}
float value(uint32_t n){float v;std::memcpy(&v,&n,4);return v;}
unsigned mode=0,traceCase=0;std::vector<uint32_t> events;
Trace answer(){const std::array<uint32_t,8> f{0,0x3f000000,0x3f800000,0x3f800001,0x7fc01234,0x80000000,0x7f800000,0xff800000};if(traceCase<8)return {value(f[traceCase]),0,0};const auto flag=traceCase-8;return {1.f,uint8_t(flag==0?1:flag==2?2:flag==4?255:0),uint8_t(flag==1?1:flag==3?2:flag==5?255:0)};}
uint32_t maskService(){events.push_back(1);return mode==1?0:0xfedcba98u;}
Trace traceService(const Vec& start,const Vec& end,const Vec& lo,const Vec& hi,uint32_t mask,bool player,unsigned group){events.push_back(2);for(const auto& v:{start,end,lo,hi})for(float f:v)events.push_back(bits(f));events.insert(events.end(),{mask,unsigned(player),group});return answer();}
bool result=false;
#ifndef _WIN64
uintptr_t actor=0;
template<class T>T& at(uintptr_t p){return *reinterpret_cast<T*>(p);}
uint32_t __fastcall maskCallback(void* self,void*){require(uintptr_t(self)==actor,"mask owner");return maskService();}
void boundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;require(slot==0,"unexpected occupancy service");
 const auto a=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+4)),b=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+8));const auto lo=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+12)),hi=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+16));require(at<uintptr_t>(c.Esp+24)==(mode?actor:0)&&at<uint32_t>(c.Esp+28)==0,"occupancy filter owner/group");
 const auto t=traceService(a,b,lo,hi,at<uint32_t>(c.Esp+20),mode!=0,at<uint32_t>(c.Esp+28));const auto out=at<uintptr_t>(c.Esp+32);std::memset(reinterpret_cast<void*>(out),0,84);at<float>(out+44)=t.fraction;at<uint8_t>(out+54)=t.allSolid;at<uint8_t>(out+55)=t.startSolid;O::returnCdecl(c);
}
void run(const Vec& lo,const Vec& hi){std::array<uintptr_t,180> table{};uintptr_t object=uintptr_t(table.data());actor=uintptr_t(&object);table[0x2b4/4]=mode==3?0x101b9f60:uintptr_t(&maskCallback);const auto a=lo,b=hi;result=reinterpret_cast<bool(__cdecl*)(void*,const Vec&,const Vec&)>(0x10268120)(reinterpret_cast<void*>(mode?actor:0),lo,hi);require(a==lo&&b==hi&&object==uintptr_t(table.data()),"occupancy inputs changed");}
#else
struct Host{uint32_t mask(unsigned){return mode==3?0x201400bu:maskService();}Trace trace(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t m,unsigned who,unsigned group){return traceService(a,b,lo,hi,m,who!=0,group);}};
void run(const Vec& lo,const Vec& hi){Host host;result=sourceSpawnOccupancyCandidate(host,mode,lo,hi);}
#endif
int main(int argc,char** argv){try{require(argc==3,"server or -, output required");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x10019790,0x10002800,0x10002600,0x10002400},boundary};observer.configure(true);
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");uint32_t seed=0x61c205fe;unsigned cases=0;
 for(unsigned box=0;box<264;++box){Vec lo{},hi{};for(unsigned i=0;i<3;++i){seed=1664525u*seed+1013904223u;lo[i]=float(int32_t(seed%200000)-100000)*.03125f;seed=1664525u*seed+1013904223u;hi[i]=lo[i]+float(seed%2048)*.0625f;}
 if(box==0){lo={0.f,-0.f,0.f};hi={-0.f,0.f,0.f};}if(box==1){lo={-24,-24,0};hi={24,24,82};}if(box==2){lo={1e8f,-1e8f,17};hi={1e8f+16,-1e8f+32,17};}if(box==3){lo={-1e8f,-1e8f,-1e8f};hi={1e8f,1e8f,1e8f};}if(box==4){lo={value(1),value(0x80000001),0};hi={value(2),value(1),value(3)};}if(box==5){lo={.03125f,-.0625f,-406.178955078125f};hi=lo;}if(box==6){lo={value(0x00800000),value(0x80800000),-0.f};hi={value(0x00800001),0.f,0.f};}if(box==7){lo={-100000.25f,4096.03125f,-8192.0625f};hi={-99999.75f,4096.0625f,-8192.f};}
 for(mode=0;mode<4;++mode)for(traceCase=0;traceCase<14;++traceCase){events.clear();run(lo,hi);std::vector<uint32_t> row{box,mode,traceCase,unsigned(result),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
