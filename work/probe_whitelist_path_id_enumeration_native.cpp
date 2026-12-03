#include "engine_keyvalues_reference_fixture.h"
#include "source_whitelist_path_id_enumeration_candidate.h"
#include "source_pure_whitelist_files_candidate.h"
#include "source_pure_whitelist_policy_candidate.h"
#include "source_pure_whitelist_rules_candidate.h"
#include <filesystem>
#ifndef _WIN64
#error native x64 enumeration target required
#endif
template<class T>T readScalar(std::istream& in){T value{};in.read(reinterpret_cast<char*>(&value),sizeof(value));require(bool(in),"complete input scalar");return value;}
std::string readText(std::istream& in){const auto n=readScalar<uint32_t>(in);require(n<4096,"bounded input text");std::string value(n,'\0');in.read(value.data(),n);require(bool(in),"complete input text");return value;}
#include "whitelist_mounted_directory_test_fixture.h"
using PathIdFiles=WhitelistMountedDirectoryTestContext;
struct EnumerationMemory {void* allocate(size_t n){return ::allocate(n);}void release(void* p){::release(p);}};
struct EnumerationLog {
 std::ostream& out;unsigned step=0;
 void worker(unsigned depth,const std::string& name,uint32_t mode,const std::vector<std::string>& ids){emit(out,uint32_t(0));emit(out,step);emit(out,depth);text(out,name);emit(out,mode);emit(out,uint32_t(ids.size()));for(const auto& id:ids)text(out,id);}
 void find(unsigned depth,const std::string& pattern,const std::string& id){emit(out,uint32_t(1));emit(out,step);emit(out,depth);text(out,pattern);text(out,id);}
 void candidate(unsigned depth,const std::string& name,const std::string& id,bool result){emit(out,uint32_t(2));emit(out,step);emit(out,depth);text(out,name);text(out,id);emit(out,uint32_t(result));}
 void accepted(const std::string&,const std::string&,const PathIdFiles::Entry&){} // Enumeration test;no checksum implementation claimed.
};
int main(int argc,char** argv){try{require(argc==4,"owned root/prepared path-ID plan/output");PathIdFiles files;files.root=std::filesystem::canonical(argv[1]);require(files.root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"disposable file roots only");std::ifstream input(argv[2],std::ios::binary);const auto count=readScalar<uint32_t>(input);require(count&&count<32,"bounded configured path IDs");for(unsigned i=0;i<count;++i){auto id=readText(input);const auto n=readScalar<uint32_t>(input);require(n&&n<16&&!files.paths.count(id),"unique nonempty ID plan");for(unsigned j=0;j<n;++j){auto path=std::filesystem::absolute(readText(input)).lexically_normal();require(path.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"only disposable mount roots");files.paths[id].push_back(path);}}require(input.peek()==std::char_traits<char>::eof(),"exact mount plan input");
 std::ofstream out(argv[3],std::ios::binary);require(bool(out),"enumeration output");EnumerationLog log{out};EnumerationMemory memory;using Rules=SourcePureWhitelistRulesCandidate<EnumerationMemory,PathIdFiles>;
 const std::array<std::pair<int,const char*>,6> steps{{{1,"bench"},{1,"second"},{2,"bench"},{1,"missing"},{1,"bench.bsp"},{1,"bench"}}};
 for(const auto& step:steps){++log.step;Rules owner(memory,files);if(step.first==2)owner.clearForAllFiles();else{SourceMaterialPatchNodeCandidate root;auto diagnostics=[](const std::string&){throw std::runtime_error("unexpected authored modifier diagnostic");};require(sourcePureWhitelistReadFileCandidate(files,"pure_server_whitelist.txt","game",root),"populated base fixture");owner.parse(root,diagnostics);sourcePureWhitelistClearFileInputCandidate(root);if(sourcePureWhitelistReadFileCandidate(files,std::string("maps\\")+step.second+"_whitelist.txt",nullptr,root))owner.parse(root,diagnostics);}
  SourcePureWhitelistDirectoryPathsCandidate<PathIdFiles> paths(files);SourcePureWhitelistPolicyCandidate<Rules,decltype(paths)> policy(owner,paths);auto callback=[&](const std::string& name){return policy.crcRequired(name);};auto rules=owner.records();std::sort(rules.begin(),rules.end(),[](const auto* a,const auto* b){const auto order=[](unsigned c){return c==0?0:c==2?1:2;};auto x=order(a->category),y=order(b->category);return x<y||(x==y&&std::string(a->key)<b->key);});SourceWhitelistPathIdEnumerationCandidate<PathIdFiles> enumeration(files);for(auto* rule:rules)if(rule->crc)enumeration.enumerate(rule->key,rule->category==0?0u:rule->category==2?1u:2u,callback,log);
  require(uintptr_t(&files)>UINT32_MAX&&uintptr_t(&owner)>UINT32_MAX,"native full-width borrowed context/rules");guards();
 }
 require(liveCount()==0,"all selected rule/key allocations retired");out.close();require(bool(out),"enumeration output closes");std::cout<<"PASS native path-ID enumeration\n";return 0;}catch(const std::exception& e){std::cerr<<"PATH_ID_ENUMERATION_FAILED: "<<e.what()<<'\n';return 1;}}
