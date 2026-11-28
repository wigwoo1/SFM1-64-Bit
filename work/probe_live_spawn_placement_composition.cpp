#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include "source_map_spawn_placement_candidate.h"
#include "source_server_hull_ray_candidate.h"
#include <filesystem>
#include <string>

void require(bool v,const char* s) { if(!v) throw std::runtime_error(s); }
using Vec=std::array<float,3>;
struct Bounds { Vec view,minimum,maximum; } hull{{0,0,64},{-24,-24,0},{24,24,82}};
Vec spawnOrigin{},spawnAngles{},traceEnd{},position{},localAngles{},eyeAngles{},vectorA{},vectorB{};
std::vector<unsigned> events;
uintptr_t actor=0,selected=0,rules=0;

std::string childExe,enginePath,bspPath,permutationPath,outputBase;
unsigned activeFace=0,requestNumber=0;
std::array<uint8_t,92> latestTrace{};
std::array<uint8_t,80> latestCallerRay{};
std::ofstream semanticOutput;
std::array<uint8_t,80> rayBytes(const SourceServerHullRayCandidate& ray){
 std::array<uint8_t,80> out{};std::memcpy(out.data(),ray.center.data(),12);std::memcpy(out.data()+16,ray.delta.data(),12);
 std::memcpy(out.data()+32,ray.offset.data(),12);std::memcpy(out.data()+48,ray.extents.data(),12);out[68]=uint8_t(ray.isRay);out[69]=uint8_t(ray.swept);return out;
}
void child(const std::string& query,const std::string& output){
 require(SetEnvironmentVariableA("SFM64_SPAWN_QUERIES",query.c_str())!=0,"child query environment");
 auto quote=[](const std::string& value){require(value.find('"')==std::string::npos,"child argument quote");return std::string("\"")+value+"\"";};
 std::string command=quote(childExe)+" "+quote(enginePath)+" "+quote(bspPath)+" "+quote(permutationPath)+" "+quote(output);
 STARTUPINFOA startup{};startup.cb=sizeof(startup);PROCESS_INFORMATION process{};
 startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;
 require(CreateProcessA(childExe.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process)!=0,"collision child launch");
 CloseHandle(process.hThread);const auto wait=WaitForSingleObject(process.hProcess,120000);DWORD code=UINT32_MAX;
 const bool exited=wait==WAIT_OBJECT_0&&GetExitCodeProcess(process.hProcess,&code)!=0;CloseHandle(process.hProcess);
 require(exited&&code==0,"collision child failed or timed out");
}
Vec trace(const Vec& start,const Vec& end,const Vec& minimum,const Vec& maximum){
 auto expected=spawnOrigin;expected[2]-=500.f;
 require(start==spawnOrigin&&end==expected&&minimum==hull.minimum&&maximum==hull.maximum,"spawn live trace geometry");
 events.push_back(3);const auto ray=rayBytes(sourceServerHullRayCandidate(start,end,minimum,maximum));
 const std::string base=outputBase+".request-"+std::to_string(requestNumber++);
 const std::string query=base+".input";std::ofstream out(query,std::ios::binary);
 for(const auto&v:{start,end,minimum,maximum})out.write(reinterpret_cast<const char*>(v.data()),12);
 out.close();require(bool(out),"live request write");
#ifdef _WIN64
 latestCallerRay=ray;
#endif
 const std::string fullRay=base+".caller-ray";std::ofstream rawRay(fullRay,std::ios::binary);rawRay.write(reinterpret_cast<const char*>(latestCallerRay.data()),80);rawRay.close();require(bool(rawRay),"full caller ray write");
 require(SetEnvironmentVariableA("SFM64_SPAWN_FULL_RAY",fullRay.c_str())!=0,"full ray child environment");
 child(query,base+".bin");
#ifdef _WIN64
 const std::string suffix=".owned-physics";
#else
 const std::string suffix=".native-physics";
#endif
 std::ifstream result(base+".bin"+suffix,std::ios::binary);result.seekg(std::streamoff(activeFace*92));
 require(bool(result.read(reinterpret_cast<char*>(latestTrace.data()),92)),"live child semantic trace");
 std::ifstream rays(base+".bin.rays",std::ios::binary);rays.seekg(std::streamoff(activeFace*80));std::array<uint8_t,80>actual{};
 require(bool(rays.read(reinterpret_cast<char*>(actual.data()),80))&&actual==ray,"child request ray identity");
 std::memcpy(traceEnd.data(),latestTrace.data()+12,12);return traceEnd;
}

#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
template<class T> T& at(uintptr_t p) { return *reinterpret_cast<T*>(p); }
PrivateX86BoundaryObserverFixture* activeObserver=nullptr;
void* __fastcall selectSpawn(void* self,void*) { require(reinterpret_cast<uintptr_t>(self)==actor,"spawn selector owner"); events.push_back(1); return reinterpret_cast<void*>(selected); }
const Bounds* __fastcall bounds(void* self,void*) { require(reinterpret_cast<uintptr_t>(self)==rules,"spawn bounds owner"); events.push_back(2); const auto result=reinterpret_cast<const Bounds*(__thiscall*)(void*)>(0x102f6b50)(self);require(std::memcmp(result,&hull,sizeof(hull))==0,"installed bounds");return result; }
void __fastcall changed(void* self,void*,void* field) {
    require(reinterpret_cast<uintptr_t>(self)==actor+0x938,"reset vector owner");
    const auto address=reinterpret_cast<uintptr_t>(field);
    require(address==actor+0x9a8 || address==actor+0x9b4,"reset vector field"); events.push_back(address==actor+0x9a8?7:8);
}
Vec readVector(uintptr_t address) { Vec result; std::memcpy(result.data(),reinterpret_cast<const void*>(address),12); return result; }
void boundary(unsigned slot,CONTEXT& c) {
    using O=PrivateX86BoundaryObserverFixture;
    require(c.Ecx==actor,"spawn transform owner");
    const auto value=readVector(at<uintptr_t>(c.Esp+4));
    if(slot==1) { position=value; events.push_back(4); }
    else if(slot==2) { require(value==Vec{},"spawn velocity request"); events.push_back(5); }
    else if(slot==3) { localAngles=value; events.push_back(6); }
    else { require(c.Eip==0x101b9950,"spawn final view boundary"); eyeAngles=value; events.push_back(9); }
    O::returnCdecl(c); c.Esp+=4;
}

std::array<uintptr_t,6> engineTable{};uintptr_t engineObject=0;
std::array<uint8_t,64> debugCvar{};
void __fastcall engineTrace(void* self,void*,const uint8_t* input,uint32_t mask,void* filter,uint8_t* output){
 require(uintptr_t(self)==uintptr_t(&engineObject)&&mask==0x200400b,"native wrapper engine arguments");
 require(at<uintptr_t>(uintptr_t(filter))==0x104e7390&&at<uintptr_t>(uintptr_t(filter)+4)==actor&&at<int32_t>(uintptr_t(filter)+8)==0&&at<uintptr_t>(uintptr_t(filter)+12)==0,"native simple filter fields");
 const auto table=*reinterpret_cast<uintptr_t**>(filter);
 require(reinterpret_cast<unsigned(__thiscall*)(void*)>(table[1])(filter)==0,"native filter trace mode");
 auto end=spawnOrigin;end[2]-=500.f;const auto expected=rayBytes(sourceServerHullRayCandidate(spawnOrigin,end,hull.minimum,hull.maximum));
 std::memcpy(latestCallerRay.data(),input,80);
 for(size_t i=0;i<80;++i)if((i<64&&i%16<12)||(i>=64&&i<70))require(input[i]==expected[i],"native wrapper ray semantic fields");
 (void)trace(spawnOrigin,end,hull.minimum,hull.maximum);
 std::memcpy(output,latestTrace.data(),60);
 uint64_t name=0,entity=0;std::memcpy(&name,latestTrace.data()+60,8);std::memcpy(&entity,latestTrace.data()+80,8);
 at<uint32_t>(uintptr_t(output)+60)=name==0?UINT32_MAX:name>=0x2222000000000000ull?0x20000000u:uint32_t(name-0x1111000000000000ull)+0x10000000u;
 std::memcpy(output+64,latestTrace.data()+68,12);at<uint32_t>(uintptr_t(output)+76)=entity?1u:0u;std::memcpy(output+80,latestTrace.data()+88,4);
}
void run() {
    engineTable[5]=uintptr_t(&engineTrace);engineObject=uintptr_t(engineTable.data());
    at<uintptr_t>(0x10635ccc)=uintptr_t(&engineObject);at<uintptr_t>(0x1066f8bc)=uintptr_t(debugCvar.data());
    alignas(4) std::array<uint8_t,0x1100> bytes{};
    alignas(4) std::array<uint8_t,0x360> spawn{};
    std::array<uintptr_t,0x690/4> table{};
    std::array<uintptr_t,0x7c/4> ruleTable{};
    const uintptr_t changedTable[]={reinterpret_cast<uintptr_t>(changed)};
    uintptr_t ruleObject=reinterpret_cast<uintptr_t>(ruleTable.data());
    actor=reinterpret_cast<uintptr_t>(bytes.data()); selected=reinterpret_cast<uintptr_t>(spawn.data()); rules=reinterpret_cast<uintptr_t>(&ruleObject);
    table[0x68c/4]=reinterpret_cast<uintptr_t>(selectSpawn); ruleTable[0x78/4]=reinterpret_cast<uintptr_t>(bounds);
    at<uintptr_t>(actor)=reinterpret_cast<uintptr_t>(table.data()); at<uintptr_t>(actor+0x938)=reinterpret_cast<uintptr_t>(changedTable);
    std::memcpy(spawn.data()+0x280,spawnOrigin.data(),12); std::memcpy(spawn.data()+0x348,spawnAngles.data(),12);
    std::memcpy(bytes.data()+0x9a8,vectorA.data(),12); std::memcpy(bytes.data()+0x9b4,vectorB.data(),12);
    at<uintptr_t>(0x10636664)=rules;
    std::memset(reinterpret_cast<void*>(0x106de6ac),0,24);
    const auto before=bytes;
    const auto beforeSpawn=spawn;
    const auto returned=reinterpret_cast<void* (__thiscall*)(void*,void*)>(0x102fb050)(reinterpret_cast<void*>(rules),bytes.data());
    require(reinterpret_cast<uintptr_t>(returned)==selected,"placement result entity");
    vectorA=readVector(actor+0x9a8); vectorB=readVector(actor+0x9b4);
    auto expected=before; std::memset(expected.data()+0x9a8,0,24);
    require(bytes==expected && spawn==beforeSpawn,"placement changed unrelated player/selected entity storage");
}
#else
struct Host {
    uintptr_t selectSpawn() { events.push_back(1); return 1; }
    const Bounds& bounds() { events.push_back(2); return hull; }
    Vec spawnOrigin(uintptr_t) { return ::spawnOrigin; }
    Vec spawnAngles(uintptr_t) { return ::spawnAngles; }
    Vec trace(const Vec& a,const Vec& b,const Vec& c,const Vec& d,unsigned mask,int group) {
        require(mask==0x200400b && group==0,"owned trace mask/group"); return ::trace(a,b,c,d);
    }
    void setLocalOrigin(const Vec& value) { position=value; events.push_back(4); }
    void zeroVelocity() { events.push_back(5); }
    void setLocalAngles(const Vec& value) { localAngles=value; events.push_back(6); }
    void resetVectorA() { if(vectorA!=Vec{}) events.push_back(7); vectorA={}; }
    void resetVectorB() { if(vectorB!=Vec{}) events.push_back(8); vectorB={}; }
    void snapEyeAngles(const Vec& value) { eyeAngles=value; events.push_back(9); }
};
void run() { Host host; require(sourceMapPlaceSpawnCandidate(host)==1,"owned selected entity"); }
#endif

int main(int argc,char** argv) {
    try {
        require(argc==8,"server input child engine bsp permutation output required");
        childExe=argv[3];enginePath=argv[4];bspPath=argv[5];permutationPath=argv[6];outputBase=argv[7];
        std::ifstream input(argv[2],std::ios::binary);std::array<std::array<Vec,4>,4> queries{};
        require(bool(input.read(reinterpret_cast<char*>(queries.data()),sizeof(queries)))&&input.peek()==std::char_traits<char>::eof(),"spawn input extent");
        hull.view={0,0,72};hull.minimum=queries[0][2];hull.maximum=queries[0][3];
        semanticOutput.open(outputBase,std::ios::binary);require(bool(semanticOutput),"placement output");
#ifndef _WIN64
        NativePrivateWorldImageFixture image(argv[1],0x6de6c4); image.seal();
        PrivateX86BoundaryObserverFixture observer{{0x101b9950,0x100c3040,0x100c0670,0x100c31b0},boundary}; activeObserver=&observer;
#endif
        unsigned cases=0;
        for(activeFace=0;activeFace<2;++activeFace)for(unsigned ordinal=0;ordinal<4;++ordinal){
            spawnOrigin=queries[ordinal][0];spawnAngles={};const unsigned flags=ordinal;
            vectorA=flags&1?Vec{1,2,3}:Vec{};vectorB=flags&2?Vec{4,5,6}:Vec{};
            events.clear();
#ifndef _WIN64
            observer.entries={0x101b9950,0x100c3040,0x100c0670,0x100c31b0}; observer.configure(true);
#endif
            run();
#ifndef _WIN64
            observer.configure(false);
#endif
            auto expectedPosition=traceEnd; expectedPosition[2]+=1.f;
            std::vector<unsigned> sequence={1,2,2,3,4,5,6}; if(flags&1) sequence.push_back(7); if(flags&2) sequence.push_back(8); sequence.push_back(9);
            require(position==expectedPosition && localAngles==spawnAngles && eyeAngles==spawnAngles && vectorA==Vec{} && vectorB==Vec{} && events==sequence,"spawn placement policy mismatch");
            semanticOutput.write(reinterpret_cast<const char*>(latestTrace.data()),latestTrace.size());
            for(const auto&v:{position,localAngles,eyeAngles,vectorA,vectorB})semanticOutput.write(reinterpret_cast<const char*>(v.data()),12);
            const uint32_t n=uint32_t(events.size());semanticOutput.write(reinterpret_cast<const char*>(&n),4);
            for(unsigned event:events)semanticOutput.write(reinterpret_cast<const char*>(&event),4);
            require(bool(semanticOutput),"placement semantic write");++cases;
        }
#ifndef _WIN64
        image.verify();
#endif
        semanticOutput.flush();require(bool(semanticOutput)&&requestNumber==8,"live requests complete");
        std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
