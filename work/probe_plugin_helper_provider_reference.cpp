// Original reference only. Actual private server factory and admitted leaf ABI.
#include "engine_search_provider_reference_fixture.h"
#ifdef _WIN64
#error Installed reference provider requires the isolated x86 test process.
#endif

int main(int argc, char** argv) {
 try {
  require(argc==3,"private provider directory and output required");
  const auto directory=std::filesystem::canonical(argv[1]);
  require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private copied provider directory");
  const auto serverPath=(directory/"server.dll").wstring();
  SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
  AddVectoredExceptionHandler(0,localFault);
  require(!GetModuleHandleW(serverPath.c_str()),"server initially absent in reference child");
  std::ofstream out(argv[2],std::ios::binary);require(bool(out),"reference output opens");
  {
   Providers foundational(argv[1]);
   {
    ConnectModule server(directory,"server.dll");
    emit(out,uint32_t(16));
    for(unsigned i=0;i<16;++i){
     int status=-1;auto* helper=server.factory("PluginHelpersCheck001",&status);
     require(status==0&&uintptr_t(helper)==uintptr_t(server.handle)+0x5c9754,"actual helper singleton identity/status");
     const auto* helperMethods=methods(helper);
     require(uintptr_t(helperMethods)==uintptr_t(server.handle)+0x4bec00&&helperMethods[0]==uintptr_t(server.handle)+0x23de60,"actual helper vtable and leaf identity");
     const auto beforeObject=rd<uint32_t>(helper,0);
     std::array<std::array<uint32_t,7>,4> cells{};
     for(unsigned bank=0;bank<4;++bank)for(unsigned j=0;j<7;++j)cells[bank][j]=0x73640000u+i*64u+bank*8u+j;
     const auto before=cells;std::array<uintptr_t,4> arguments{};
     for(unsigned bank=0;bank<4;++bank)arguments[bank]=(i&(1u<<bank))?uintptr_t(&cells[bank][3]):0;
     // Entire authenticated leaf ignores this and all four stack words, returns
     // true in AL and ret16. These are opaque ABI inputs, not semantic entities.
     const bool result=reinterpret_cast<bool(__thiscall*)(void*,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(helperMethods[0])(
       helper,arguments[0],arguments[1],arguments[2],arguments[3]);
     require(result&&cells==before&&rd<uint32_t>(helper,0)==beforeObject,"actual helper result and observed storage preserved");
     emit(out,i);emit(out,uint32_t(status));emit(out,uint32_t(result));emit(out,uint32_t(cells==before));
    }
    server.verify();
   }
   require(!GetModuleHandleW(serverPath.c_str()),"server actually absent after owner FreeLibrary");
   foundational.verify();
  }
  emit(out,uint32_t(1)); // Verified private server module retirement.
  out.close();require(bool(out),"complete reference output closes");
  std::cout<<"PASS actual helper factory/leaf and private module lifetime\n";return 0;
 }catch(const std::exception& error){std::cerr<<"HELPER_REFERENCE_FAILED: "<<error.what()<<" OS="<<GetLastError()<<'\n';return 1;}
}
