#include "engine_keyvalues_reference_fixture.h"
#include "map_whitelist_composition_test_fixture.h"
#include "source_game_server_storage_candidate.h"
#include "source_map_whitelist_controls_candidate.h"
#include "source_whitelist_trace_control_candidate.h"
#include "source_pure_whitelist_crc_candidate.h"
#include <filesystem>
#include <tuple>
#ifndef _WIN64
#error independent x64 target required
#endif
struct MapMemory {void* allocate(size_t n){return ::allocate(n);}void release(void* p){::release(p);}};
struct MapFiles {
 std::filesystem::path root;std::vector<std::tuple<std::string,std::string,uint32_t>> loads;
 bool read(const std::string& name,const char* id,std::string& result){require(!id||std::string(id)=="game","admitted GAME or null pathID");std::ifstream in(root/std::filesystem::path(name),std::ios::binary);bool found=bool(in);loads.push_back({name,id?id:"",uint32_t(found)});if(!found)return false;result.assign(std::istreambuf_iterator<char>(in),{});require(!in.bad(),"complete owned whitelist read");return true;}
};
struct MapCache {
 SourcePureWhitelistCrcCandidate<MapFiles> value;uint32_t atCache=0;
 explicit MapCache(MapFiles& files):value(files){}
 uint32_t flags()const{return value.flags();}void flags(uint32_t v){value.flags(v);}
 template<class Rules,class Observer>void cache(const Rules& rules,Observer& observer){atCache=flags();value.cache(rules,observer);}
};
struct MapDiagnostics {
 std::vector<std::pair<uint32_t,int32_t>> events;
 void allFiles(){events.push_back({0,0});}void caching(){events.push_back({1,0});}void cached(int32_t n){events.push_back({2,n});}
 void missingBase(){throw std::runtime_error("missing base profile not included in current composition comparison");}
 void ruleWarning(const std::string&){throw std::runtime_error("unexpected controlled rule diagnostic");}
};
int main(int argc,char** argv){try{require(argc==5,"owned root/tracking-profile/real-clock-replay/output");auto root=std::filesystem::canonical(argv[1]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"disposable owned fixture only");const auto profile=std::stoul(argv[2]);require(profile<2,"two actual startup-selected tracking profiles");
 std::ifstream input(argv[3],std::ios::binary);std::ofstream out(argv[4],std::ios::binary);uint32_t count=0;input.read(reinterpret_cast<char*>(&count),4);require(input&&out&&count==mapWhitelistSteps.size(),"complete real-clock replay");
 MapMemory memory;using Storage=SourceGameServerStorageCandidate<MapMemory>;Storage storage(memory);SourceMapWhitelistControlsCandidate<Storage> controls(storage);MapFiles files{root,{}};MapCache cache(files);cache.value.enableTracking(profile==1);
 StudioCvarStartupCandidate startup;StudioShutdownServicesCandidate services;SourceConsoleRegistryCandidate registry;SourceConsoleRegistrationNodeCandidate find;find.name="find";find.owner=registry.allocateModule();registry.add(find);startup.head=&controls.command;SourceWhitelistTraceControlCandidate trace;trace.construct(startup);services.cvar=uintptr_t(&registry);startup.fallbackAccess=uintptr_t(&registry);SourceWhitelistTraceRegistrationOpsCandidate ops(registry,services);studioRegisterCvarServicesCandidate(services,startup,0,0,ops);
 SourceMapWhitelistCandidate<MapMemory,MapFiles,decltype(controls),decltype(trace),MapCache> map(memory,files,controls,trace,cache);emit(out,count);
 for(unsigned i=0;i<count;++i){const auto& s=mapWhitelistSteps[i];double begin=0,end=0;std::array<uint8_t,10> raw{};input.read(reinterpret_cast<char*>(&begin),8);input.read(reinterpret_cast<char*>(&end),8);input.read(reinterpret_cast<char*>(raw.data()),10);require(bool(input),"complete captured timestamp record");
  if(i)controls.setMaxClients(s.clients);auto args=SourceCommandExecutionCandidate::tokenize("sv_pure "+std::to_string(s.mode));require(registry.find(args[0])==&controls.command,"native registered pure node");controls.dispatch(args);controls.events.clear();trace.value.set(std::to_string(s.trace));cache.flags(s.flags);cache.atCache=0;files.loads.clear();MapWhitelistRequestLog requests;MapDiagnostics diagnostics;unsigned clockCalls=0;
  auto clock=[&](){require(clockCalls<2,"bounded supplied clock service");return clockCalls++?end:begin;};auto* previous=map.owner();map.configure(s.map,clock,diagnostics,requests);const bool enabled=s.clients>1&&s.mode!=0;auto* owner=map.owner();require(bool(owner)==enabled&&clockCalls==unsigned(enabled)*2&&(!previous||!live(previous)),"native actual replacement/skip/timed path");
  require(uintptr_t(&map)>UINT32_MAX&&uintptr_t(storage.allocation())>UINT32_MAX&&uintptr_t(&controls)>UINT32_MAX&&uintptr_t(&cache)>UINT32_MAX,"independent full-width owners");if(owner)require(uintptr_t(owner)>UINT32_MAX&&&owner->borrowedFilesystem()==&files,"full-width rule owner borrows sole filesystem context");
  emit(out,i);emit(out,uint32_t(enabled));emit(out,uint32_t(previous!=nullptr));emit(out,cache.flags());emit(out,enabled?cache.atCache:0);emit(out,uint32_t(files.loads.size()));for(const auto& v:files.loads){text(out,std::get<0>(v));text(out,std::get<1>(v));emit(out,std::get<2>(v));}
  std::vector<const decltype(map)::Rules::Rule*> rows;if(owner)for(auto* rule:owner->records())rows.push_back(rule);std::sort(rows.begin(),rows.end(),[](const auto* a,const auto* b){return a->category<b->category||(a->category==b->category&&std::string(a->key)<b->key);});emit(out,owner?uint32_t(owner->nextSequence()):0u);emit(out,owner?uint32_t(owner->allFilesMode()):0u);emit(out,uint32_t(rows.size()));for(auto* rule:rows){require(live(rule)&&live(rule->key)&&uintptr_t(rule)>UINT32_MAX&&uintptr_t(rule->key)>UINT32_MAX,"actual native owned rule/key");emit(out,uint32_t(rule->category));text(out,rule->key);emit(out,uint32_t(rule->sequence));emit(out,uint32_t(rule->disk));emit(out,uint32_t(rule->crc));}
  require(liveCount()==1+(owner?1:0)+rows.size()*2,"complete selected server/rule/key ownership,temporaries retired");
  for(const auto* q:mapWhitelistQueries){uint32_t crc=0x9e3779b9;auto found=cache.value.query("GAME",q,crc);emit(out,uint32_t(found));emit(out,crc);}requests.write(out);emit(out,uint32_t(diagnostics.events.size()));for(auto e:diagnostics.events){emit(out,e.first);emit(out,e.second);}emit(out,begin);emit(out,end);out.write(reinterpret_cast<const char*>(raw.data()),10);guards();
 }
 require(!map.owner()&&input.peek()==std::char_traits<char>::eof(),"final whole native skip retired whitelist and complete replay consumed");studioCvarShutdownCandidate(services,ops);trace.retire();registry.unregisterModule(0);storage.close();cache.value.clear();require(!liveCount()&&registry.head==nullptr&&cache.value.entries().empty(),"native all selected rule/server/registry/cache lifetimes retired");out.close();require(bool(out),"native wire closes");std::cout<<"PASS complete native map-whitelist orchestration\n";return 0;
 }catch(const std::exception& e){std::cerr<<"NATIVE_MAP_FAILED: "<<e.what()<<'\n';return 1;}}
