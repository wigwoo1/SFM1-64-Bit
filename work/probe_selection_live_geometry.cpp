#include "selection_policy_services_test_fixture.h"
#include "source_server_hull_ray_candidate.h"
#include <string>
std::string childPath,enginePath,bspPath,permutationPath,outputBase;
unsigned activeFace=0,requestNumber=0;
std::array<Vec,4> latestQuery{};
std::array<uint8_t,80> callerRay{};
std::array<uint8_t,92> latestGeometry{};
uint32_t latestMask=0,latestGroup=0;
std::array<uint8_t,80> wireRay(const SourceServerHullRayCandidate& ray){std::array<uint8_t,80> b{};for(unsigned i=0;i<3;++i){std::memcpy(b.data()+i*4,&ray.center[i],4);std::memcpy(b.data()+16+i*4,&ray.delta[i],4);std::memcpy(b.data()+32+i*4,&ray.offset[i],4);std::memcpy(b.data()+48+i*4,&ray.extents[i],4);}b[68]=uint8_t(ray.isRay);b[69]=uint8_t(ray.swept);return b;}
Trace computeGeometry(){
 const auto ray=wireRay(sourceServerHullRayCandidate(latestQuery[0],latestQuery[1],latestQuery[2],latestQuery[3]));
#ifdef _WIN64
 callerRay=ray;
#endif
 const std::string base=outputBase+".request-"+std::to_string(requestNumber++),input=base+".input",full=base+".caller-ray",output=base+".bin";
 {std::ofstream f(input,std::ios::binary);f.write(reinterpret_cast<const char*>(latestQuery.data()),48);for(auto n:{latestMask,latestGroup,1u})f.write(reinterpret_cast<const char*>(&n),4);f.close();require(bool(f),"selection request write");}
 {std::ofstream f(full,std::ios::binary);f.write(reinterpret_cast<const char*>(callerRay.data()),80);f.close();require(bool(f),"selection ray write");}
 require(SetEnvironmentVariableA("SFM64_SPAWN_QUERIES",input.c_str())&&SetEnvironmentVariableA("SFM64_SPAWN_FULL_RAY",full.c_str()),"child input environment");
 auto quote=[](const std::string& s){require(s.find('"')==std::string::npos,"argument quote");return std::string("\"")+s+"\"";};
 std::string command=quote(childPath)+" "+quote(enginePath)+" "+quote(bspPath)+" "+quote(permutationPath)+" "+quote(output);
 STARTUPINFOA startup{};startup.cb=sizeof(startup);startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;PROCESS_INFORMATION p{};
 require(CreateProcessA(childPath.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&p)!=0,"geometry child launch");CloseHandle(p.hThread);const auto wait=WaitForSingleObject(p.hProcess,120000);DWORD code=UINT32_MAX;const bool exited=wait==WAIT_OBJECT_0&&GetExitCodeProcess(p.hProcess,&code);CloseHandle(p.hProcess);require(exited&&code==0,"geometry child failed/timed out");
#ifdef _WIN64
 const std::string suffix=".owned-physics";
#else
 const std::string suffix=".native-physics";
#endif
 std::ifstream f(output+suffix,std::ios::binary);f.seekg(std::streamoff(activeFace*92));require(bool(f.read(reinterpret_cast<char*>(latestGeometry.data()),92)),"live geometry result");
 std::ifstream rays(output+".rays",std::ios::binary);rays.seekg(std::streamoff(activeFace*80));std::array<uint8_t,80> actual{};require(bool(rays.read(reinterpret_cast<char*>(actual.data()),80))&&actual==ray,"geometry request semantic identity");
 for(size_t i=0;i<92;i+=4){uint32_t n=0;std::memcpy(&n,latestGeometry.data()+i,4);events.push_back(n);}
 float fraction;std::memcpy(&fraction,latestGeometry.data()+44,4);return {fraction,latestGeometry[54],latestGeometry[55]};
}
#ifndef _WIN64
std::array<uintptr_t,6> engineVtable{};uintptr_t engineObject=0;std::array<uint8_t,64> debugCvar{};
void __fastcall liveEngine(void* self,void*,const uint8_t* input,uint32_t mask,void* filter,uint8_t* output){
 require(uintptr_t(self)==uintptr_t(&engineObject)&&mask==latestMask,"engine context");const auto p=uintptr_t(filter);require(at<uintptr_t>(p)==0x104e7390&&at<uintptr_t>(p+4)==player&&at<uint32_t>(p+8)==latestGroup&&at<uintptr_t>(p+12)==0,"native simple filter fields");const auto vtable=*reinterpret_cast<uintptr_t**>(filter);require(reinterpret_cast<unsigned(__thiscall*)(void*)>(vtable[1])(filter)==0,"static geometry trace mode");
 const auto semantic=wireRay(sourceServerHullRayCandidate(latestQuery[0],latestQuery[1],latestQuery[2],latestQuery[3]));std::memcpy(callerRay.data(),input,80);for(size_t i=0;i<80;++i)if((i<64&&i%16<12)||(i>=64&&i<70))require(callerRay[i]==semantic[i],"native wrapper ray semantics");
 (void)computeGeometry();std::memcpy(output,latestGeometry.data(),60);uint64_t name=0,entity=0;std::memcpy(&name,latestGeometry.data()+60,8);std::memcpy(&entity,latestGeometry.data()+80,8);at<uint32_t>(uintptr_t(output)+60)=name==0?UINT32_MAX:name>=0x2222000000000000ull?0x20000000u:uint32_t(name-0x1111000000000000ull)+0x10000000u;std::memcpy(output+64,latestGeometry.data()+68,12);at<uint32_t>(uintptr_t(output)+76)=entity?1u:0u;std::memcpy(output+80,latestGeometry.data()+88,4);
}
void liveBoundary(unsigned slot,CONTEXT& c){
 if(slot!=2){composedBoundary(slot,c);return;}
 for(unsigned i=0;i<4;++i)latestQuery[i]=*reinterpret_cast<Vec*>(at<uintptr_t>(c.Esp+4+4*i));latestMask=at<uint32_t>(c.Esp+20);latestGroup=at<uint32_t>(c.Esp+28);require(at<uintptr_t>(c.Esp+24)==player&&latestMask==0x201400b&&(latestGroup==0||latestGroup==8),"wrapper current request context");
 (void)traceService(latestQuery[0],latestQuery[2],latestQuery[3],latestMask,latestGroup);
 // Resume the intact original entry instruction. RF suppresses retrapping
 // this execution breakpoint once; subsequent calls are observed normally.
 c.EFlags|=0x10000u;
}
#else
struct LiveHost:ComposedHost{
 Trace trace(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned who,unsigned group){require(a==b&&who==1,"owned live trace context");latestQuery={a,b,lo,hi};latestMask=mask;latestGroup=group;(void)traceService(a,lo,hi,mask,group);return computeGeometry();}
 bool strictOccupancy(const Vec& lo,const Vec& hi){return sourceSpawnOccupancyCandidate(*this,1u,lo,hi);}
 Trace relaxedOccupancy(const Vec& p,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){return trace(p,p,lo,hi,mask,1,group);}
 bool eligible(unsigned id,bool pass){current=id;return sourceTeamSpawnEligibilityCandidate(*this,pass);}
};
#endif
int main(int argc,char** argv){try{require(argc==8,"server, spawn inputs, child, engine, bsp, permutation, output required");childPath=argv[3];enginePath=argv[4];bspPath=argv[5];permutationPath=argv[6];outputBase=argv[7];
 std::array<std::array<Vec,4>,4> queries{};std::ifstream input(argv[2],std::ios::binary);require(bool(input.read(reinterpret_cast<char*>(queries.data()),sizeof(queries)))&&input.peek()==std::char_traits<char>::eof(),"spawn input extent");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);engineVtable[5]=uintptr_t(&liveEngine);engineObject=uintptr_t(engineVtable.data());at<uintptr_t>(0x10635ccc)=uintptr_t(&engineObject);at<uintptr_t>(0x1066f8bc)=uintptr_t(debugCvar.data());image.seal();PrivateX86BoundaryObserverFixture observer{{0x103eb9c7,0x1010f010,0x10019790,0x100bc510},liveBoundary};observer.configure(true);
#endif
 std::ofstream out(outputBase,std::ios::binary);require(bool(out),"output");unsigned cases=0;playerTeam=2;occupancy=0;
 for(activeFace=0;activeFace<2;++activeFace)for(unsigned scenario=0;scenario<5;++scenario){length=scenario<4?1:2;for(unsigned i=0;i<length;++i)entries[i]={2,true,false,true,scenario<4?queries[scenario][0]:queries[i][1]};events.clear();
#ifndef _WIN64
 composedRun(0);
#else
 LiveHost host;selectedId=0;selectedSuccess=sourceTeamSpawnTraversalCandidate(host,selectedId);
#endif
 std::vector<uint32_t> row{activeFace,scenario,selectedId,unsigned(selectedSuccess),uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"result write");++cases;}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"result close");std::cout<<"{\"cases\":"<<cases<<",\"requests\":"<<requestNumber<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
