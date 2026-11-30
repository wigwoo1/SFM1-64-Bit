// Private reference test. Only authored config files under the disposable D mount.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
#include "engine_real_filesystem_reference_fixture.h"
#include <filesystem>
std::string activeFilename;void* activeFilesystem=nullptr;
unsigned opens=0,reads=0,closes=0;
void observeConfigRead(unsigned slot,CONTEXT& c){
 require(slot<3,"file observation slot");
 if(slot==0){auto* stack=reinterpret_cast<void*>(c.Esp);require(c.Ecx==uintptr_t(activeFilesystem)+4,"actual secondary filesystem open receiver");
  require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,0))))==activeFilename,"only selected relative authored config opened");
  require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))))=="rb"&&rd<uint32_t>(stack,8)==0,"actual read-only binary open and null path ID");++opens;
 }else if(slot==1)++reads;else ++closes;
 c.EFlags|=0x10000;
}
int main(int argc,char** argv){try{
 require(argc==4,"engine/private providers/disposable mount");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 const auto root=std::filesystem::canonical(argv[3]);require(root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated canonical D mount");
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);NativeMaterialFileSystemFixture filesystem(argv[2]);
 reinterpret_cast<void(__thiscall*)(void*)>(filesystem.table[12])(filesystem.object);filesystem.add(root.string(),"GAME",0);
 std::array<char,2048> search{};reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(filesystem.table[16])(filesystem.object,"GAME",false,search.data(),int(search.size()));
 auto paths=std::string(search.data());require(!paths.empty(),"nonempty mounted search path");if(paths.back()==';')paths.pop_back();
 require(paths.find(';')==std::string::npos,"one search path only");
 require(std::filesystem::equivalent(std::filesystem::path(paths),root),"only mounted search path is disposable root");
 activeFilesystem=filesystem.object;wr<uint32_t>(image.base,0x643f20,uint32_t(uintptr_t(filesystem.object)));EngineCRTReferenceFixture runtime(image);
 unsigned cases=0,owned=0,borrowed=0;
 for(int size:{0,17,16383,16384,20000,-1}){
  activeFilename=size<0?"cfg/missing.cfg":"cfg/owned-"+std::to_string(size)+".cfg";
  std::string expected;for(int i=0;i<size;++i)expected.push_back(char('a'+i%23));
  std::array<uint8_t,16416> buffer;buffer.fill(0xa5);const auto beforeOwners=liveCount();int length=-1;
  const auto oldOpens=opens,oldReads=reads,oldCloses=closes;
  char* result=nullptr;
  {PrivateX86BoundaryObserverFixture observer{{0x10152578,0x10152677,0x10152689,0},observeConfigRead};observer.configure(true);
   result=reinterpret_cast<char*(__cdecl*)(const char*,void*,int,int*)>(0x101526c0)(activeFilename.c_str(),buffer.data()+16,16384,&length);observer.configure(false);}
  require(opens==oldOpens+1,"one original read-only open attempt");
  if(size<0){require(!result&&length==0&&reads==oldReads&&closes==oldCloses,"missing file safely returns null without read/close");}
  else{require(result&&length==size&&reads==oldReads+1&&closes==oldCloses+1,"one actual read and close per file");
   require(std::memcmp(result,expected.data(),expected.size())==0&&result[size]==0,"exact complete bytes and appended terminator");
   if(size<16384){require(result==reinterpret_cast<char*>(buffer.data()+16)&&liveCount()==beforeOwners,"small file borrows caller buffer");++borrowed;}
   else{require(result!=reinterpret_cast<char*>(buffer.data()+16)&&live(result)&&block(result).size==size_t(size)+1&&liveCount()==beforeOwners+1,"large file owns exact size plus terminator");++owned;reinterpret_cast<void(__cdecl*)(void*)>(0x1019d6e0)(result);require(!live(result),"actual engine free retires owned result");}
  }
  const auto used=size>=0&&size<16384?size_t(size)+1:0;
  for(size_t i=0;i<buffer.size();++i)if(i<16||i>=16+used)require(buffer[i]==0xa5,"all buffer redzones and unused bytes unchanged");
  require(liveCount()==beforeOwners,"each operation balances guarded ownership");++cases;guards();image.verify();providers.verify();filesystem.verify();
 }
 runtime.stop();require(liveCount()==0,"all CRT and file-reader owners retired");guards();image.verify();providers.verify();filesystem.verify();
 std::cout<<"{\"passed\":true,\"cases\":"<<cases<<",\"opens\":"<<opens<<",\"reads\":"<<reads<<",\"closes\":"<<closes<<",\"borrowed\":"<<borrowed<<",\"owned\":"<<owned<<"}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
