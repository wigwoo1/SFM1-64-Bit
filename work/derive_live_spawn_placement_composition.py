"""New isolated test composition; no accepted fixture is modified."""
from pathlib import Path
root=Path(__file__).resolve().parent
child=(root/'probe_measured_spawn_hull_contacts.cpp').read_text()
child=child.replace('ordinal<4','ordinal<1').replace('cases==8&&positionsOff==0&&offsetCases==8','cases==2&&positionsOff==0&&offsetCases==2')
child=child.replace('alignas(16)auto input=rayBytes(ray);const auto inputBefore=input;', '''alignas(16)auto input=rayBytes(ray);const auto semantic=input;
 std::ifstream incoming(worldRealEnvironment("SFM64_SPAWN_FULL_RAY"),std::ios::binary);
 require(bool(incoming.read(reinterpret_cast<char*>(input.data()),80))&&incoming.peek()==std::char_traits<char>::eof(),"incoming full ray extent");
 for(size_t i=0;i<80;++i)if(i%16<12&&i<64||i>=64&&i<70)require(input[i]==semantic[i],"incoming ray semantic fields");
 const auto inputBefore=input;''',1)
(root/'probe_live_spawn_collision_child.cpp').write_text(child)
parent=(root/'probe_map_spawn_placement.cpp').read_text()
parent=parent.replace('#define WIN32_LEAN_AND_MEAN','#define NOMINMAX\n#define WIN32_LEAN_AND_MEAN',1)
parent=parent.replace('#include "source_map_spawn_placement_candidate.h"','#include "source_map_spawn_placement_candidate.h"\n#include "source_server_hull_ray_candidate.h"\n#include <filesystem>\n#include <string>')
parent=parent.replace('Vec spawnOrigin{},spawnAngles{},traceEnd{}', 'Vec spawnOrigin{},spawnAngles{},traceEnd{}')
start=parent.index('Vec trace(const Vec& start,')
end=parent.index('\n#ifndef _WIN64',start)
service=r'''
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
'''
parent=parent[:start]+service+parent[end:]
parent=parent.replace('events.push_back(2); return &hull;', 'events.push_back(2); const auto result=reinterpret_cast<const Bounds*(__thiscall*)(void*)>(0x102f6b50)(self);require(std::memcmp(result,&hull,sizeof(hull))==0,"installed bounds");return result;')
begin=parent.index('    if(slot==0 && c.Eip==0x10019790) {')
end=parent.index('    require(c.Ecx==actor,"spawn transform owner");',begin)
parent=parent[:begin]+parent[end:]
# The trace wrapper and its constructor execute; only the engine interface is
# represented by a callback which invokes the live collision child.
needle='void run() {\n    alignas(4)'
wrapper=r'''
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
    alignas(4)'''
assert needle in parent
parent=parent.replace(needle,wrapper,1)
parent=parent.replace('require(argc==2,"expected installed server or -"); (void)argv;', '''require(argc==8,"server input child engine bsp permutation output required");
        childExe=argv[3];enginePath=argv[4];bspPath=argv[5];permutationPath=argv[6];outputBase=argv[7];
        std::ifstream input(argv[2],std::ios::binary);std::array<std::array<Vec,4>,4> queries{};
        require(bool(input.read(reinterpret_cast<char*>(queries.data()),sizeof(queries)))&&input.peek()==std::char_traits<char>::eof(),"spawn input extent");
        hull.view={0,0,72};hull.minimum=queries[0][2];hull.maximum=queries[0][3];
        semanticOutput.open(outputBase,std::ios::binary);require(bool(semanticOutput),"placement output");''')
parent=parent.replace('observer{{0x10019790,0x100c3040,0x100c0670,0x100c31b0}', 'observer{{0x101b9950,0x100c3040,0x100c0670,0x100c31b0}')
start=parent.index('        for(int originCase=0;')
end=parent.index('            events.clear();',start)
parent=parent[:start]+'''        for(activeFace=0;activeFace<2;++activeFace)for(unsigned ordinal=0;ordinal<4;++ordinal){
            spawnOrigin=queries[ordinal][0];spawnAngles={};const unsigned flags=ordinal;
            vectorA=flags&1?Vec{1,2,3}:Vec{};vectorB=flags&2?Vec{4,5,6}:Vec{};
'''+parent[end:]
parent=parent.replace('observer.entries={0x10019790,','observer.entries={0x101b9950,')
parent=parent.replace('"spawn placement policy mismatch"); ++cases;', '''"spawn placement policy mismatch");
            semanticOutput.write(reinterpret_cast<const char*>(latestTrace.data()),latestTrace.size());
            for(const auto&v:{position,localAngles,eyeAngles,vectorA,vectorB})semanticOutput.write(reinterpret_cast<const char*>(v.data()),12);
            const uint32_t n=uint32_t(events.size());semanticOutput.write(reinterpret_cast<const char*>(&n),4);
            for(unsigned event:events)semanticOutput.write(reinterpret_cast<const char*>(&event),4);
            require(bool(semanticOutput),"placement semantic write");++cases;''')
parent=parent.replace('        std::cout<<', '        semanticOutput.flush();require(bool(semanticOutput)&&requestNumber==8,"live requests complete");\n        std::cout<<',1)
(root/'probe_live_spawn_placement_composition.cpp').write_text(parent)
build=(root/'build_measured_spawn_hull_contacts.cmd').read_text().replace('probe_measured_spawn_hull_contacts.cpp','probe_live_spawn_collision_child.cpp').replace('measured_spawn_hull_contacts_x','live_spawn_collision_child_x')
build=build.replace('call "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat"', '''cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 work\\probe_live_spawn_placement_composition.cpp /Fo"%OUT%\\placement_x86.obj" /Fe"%OUT%\\placement_x86.exe" /link /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" > "%OUT%\\placement-x86-build.log" 2>&1
if errorlevel 1 exit /b 1
call "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat"''')
build=build.replace('exit /b %ERRORLEVEL%', '''if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 work\\probe_live_spawn_placement_composition.cpp /Fo"%OUT%\\placement_x64.obj" /Fe"%OUT%\\placement_x64.exe" /link /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" > "%OUT%\\placement-x64-build.log" 2>&1
exit /b %ERRORLEVEL%''')
(root/'build_live_spawn_placement_composition.cmd').write_text(build)
