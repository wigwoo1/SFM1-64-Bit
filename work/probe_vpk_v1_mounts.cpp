// Genuine original filesystem VPK operations vs independent native64 owners.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#include <filesystem>
#include <optional>
#ifdef _WIN64
#include "source_vpk_v1_archive_candidate.h"
#endif
std::string vpkName(const std::string& value){auto path=std::filesystem::path(value).lexically_normal();return path.filename().string();}
#ifndef _WIN64
struct VpkOriginal {
 NativeMaterialFileSystemFixture& fs;uintptr_t* secondary;void* sub;void* memory;uintptr_t* allocatorMethods;
 explicit VpkOriginal(NativeMaterialFileSystemFixture& f):fs(f){sub=static_cast<uint8_t*>(fs.object)+4;secondary=*static_cast<uintptr_t**>(sub);const auto base=uintptr_t(fs.module);require(fs.table[110]==base+0x8d40&&fs.table[111]==base+0x5ae0&&fs.table[112]==base+0x8f20,"actual archive add/remove/names methods");memory=**reinterpret_cast<void***>(base+0x46250);require(memory,"actual provider allocator");allocatorMethods=*static_cast<uintptr_t**>(memory);require(rd<uint32_t>(reinterpret_cast<void*>(base+0x54884),0)==uintptr_t(fs.object),"genuine VPK filesystem singleton initialized");}
 void add(const std::string& path,int position){reinterpret_cast<void(__thiscall*)(void*,const char*,int)>(fs.table[110])(fs.object,path.c_str(),position);}
 void remove(const std::string& path){reinterpret_cast<void(__thiscall*)(void*,const char*)>(fs.table[111])(fs.object,path.c_str());}
 void free(void* p){if(p)reinterpret_cast<void(__thiscall*)(void*,void*)>(allocatorMethods[5])(memory,p);}
 std::vector<std::string> names(){std::array<uint32_t,5> vector{};reinterpret_cast<void(__thiscall*)(void*,void*)>(fs.table[112])(fs.object,vector.data());require(vector[3]<=8&&vector[1]>=vector[3]&&vector[4]==vector[0],"genuine bounded output vector");auto* data=reinterpret_cast<uint8_t*>(uintptr_t(vector[0]));std::vector<std::string> result;for(uint32_t i=0;i<vector[3];++i){auto* entry=data+i*16;auto* p=reinterpret_cast<char*>(uintptr_t(rd<uint32_t>(entry,0)));require(p&&rd<int32_t>(entry,8)>=0,"owned returned CUtlString");result.push_back(std::string(p));free(p);}free(data);return result;}
 std::optional<std::string> read(const std::string& path){auto* file=reinterpret_cast<void*(__thiscall*)(void*,const char*,const char*,const char*)>(secondary[2])(sub,path.c_str(),"rb","GAME");if(!file)return std::nullopt;std::string result;std::array<char,7> buffer{};for(;;){const auto n=reinterpret_cast<int(__thiscall*)(void*,void*,int,void*)>(secondary[0])(sub,buffer.data(),int(buffer.size()),file);require(n>=0&&n<=int(buffer.size())&&result.size()<4096,"bounded genuine archive reads");result.append(buffer.data(),size_t(n));if(n<int(buffer.size()))break;}reinterpret_cast<void(__thiscall*)(void*,void*)>(secondary[3])(sub,file);return result;}
};
#else
struct VpkNative {
 SourceVpkV1MountsCandidate mounts;
 void add(const std::string& path,int position){std::ifstream file(path,std::ios::binary);require(bool(file),"actual owned archive file opens");std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});require(!file.bad(),"actual owned archive file read");mounts.add(path,std::move(bytes),position);}
 void remove(const std::string& path){mounts.remove(path);}
 auto names()const{return mounts.names();}auto read(const std::string& path)const{return mounts.read(path);}
};
#endif
template<class Files>void vpkExercise(Files& fs,const std::filesystem::path& root,std::ostream& out){
 const std::array<std::string,3> paths{{(root/"a.vpk").string(),(root/"b.vpk").string(),(root/"empty.vpk").string()}};
 const std::array<std::string,7> queries{{"shared.txt","nested/split.txt","preload.txt","zero.dat","only_a.txt","only_b.txt","missing.txt"}};
 auto capture=[&](unsigned phase){emit(out,uint32_t(phase));const auto names=fs.names();emit(out,uint32_t(names.size()));for(const auto& path:names){require(std::filesystem::equivalent(std::filesystem::path(path).parent_path(),root),"only exact owned archive root mounted,allow original path lowercasing");text(out,vpkName(path));}for(const auto& name:queries){const auto value=fs.read(name);emit(out,uint32_t(bool(value)));if(value)text(out,*value);}};
 auto lower=paths[0];for(char& c:lower)if(c>='A'&&c<='Z')c=char(c+32);
 capture(0);fs.add(paths[0],1);capture(1);fs.add(paths[1],1);capture(2);fs.add(paths[0],0);capture(3);fs.add(lower,1);capture(4);fs.remove(paths[0]);capture(5);fs.remove(paths[0]);capture(6);fs.add(paths[0],0);capture(7);fs.remove((root/"absent.vpk").string());capture(8);fs.add(paths[2],1);capture(9);fs.remove(paths[1]);capture(10);fs.remove(paths[0]);capture(11);fs.remove(paths[0]);capture(12);require(fs.names().empty(),"all actual mounted archive records retired");
}
int main(int argc,char** argv){try{require(argc==4,"providers-or-dash/disposable-root/wire");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);const auto root=std::filesystem::canonical(argv[2]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated owned disposable VPK fixtures");std::ofstream out(argv[3],std::ios::binary);require(bool(out),"VPK observation wire");
#ifndef _WIN64
 Providers providers(argv[1]);NativeMaterialFileSystemFixture filesystem(argv[1]);VpkOriginal fs(filesystem);vpkExercise(fs,root,out);filesystem.verify();providers.verify();require(liveCount()==0,"no selected engine allocations introduced by provider-only archive gate");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-","native owned archive implementation independent of original runtime");VpkNative fs;require(uintptr_t(&fs)>UINT32_MAX,"actual native owner pointer width");vpkExercise(fs,root,out);
 fs.add((root/"a.vpk").string(),1);const auto names=fs.names();const auto value=fs.read("shared.txt");for(unsigned i=0;i<16;++i){bool rejected=false;try{fs.add((root/("bad"+std::to_string(i)+".vpk")).string(),0);}catch(const std::runtime_error&){rejected=true;}require(rejected&&fs.names()==names&&fs.read("shared.txt")==value,"malformed/unsupported archive refusal preserves genuine owned mounted state");}fs.remove((root/"a.vpk").string());require(fs.names().empty(),"native rejected-input fixture owners retired");
#endif
 out.close();require(bool(out),"VPK wire closes");std::cout<<"{\"passed\":true,\"states\":13}\n";return 0;}catch(const std::exception& e){std::cerr<<"VPK_MOUNTS_FAILED: "<<e.what()<<'\n';return 1;}}
