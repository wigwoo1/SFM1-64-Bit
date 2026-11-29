// Accepted live child services; interface logs the complete live answer.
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
 (void)traceService(latestQuery[0],latestQuery[1],latestQuery[2],latestQuery[3],latestMask,latestGroup);std::memcpy(output,latestGeometry.data(),60);uint64_t name=0,entity=0;std::memcpy(&name,latestGeometry.data()+60,8);std::memcpy(&entity,latestGeometry.data()+80,8);at<uint32_t>(uintptr_t(output)+60)=name==0?UINT32_MAX:name>=0x2222000000000000ull?0x20000000u:uint32_t(name-0x1111000000000000ull)+0x10000000u;std::memcpy(output+64,latestGeometry.data()+68,12);at<uint32_t>(uintptr_t(output)+76)=entity?1u:0u;std::memcpy(output+80,latestGeometry.data()+88,4);
}
#endif
