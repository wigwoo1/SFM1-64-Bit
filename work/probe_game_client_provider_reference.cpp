// Genuine normally initialized copied game provider; not full engine bootstrap.
#include "engine_search_provider_reference_fixture.h"
#ifdef _WIN64
#error Original installed provider requires x86 reference process.
#endif
int main(int argc,char** argv){try{
 require(argc==3,"private provider directory/output");auto directory=std::filesystem::canonical(argv[1]);require(directory.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"private disposable providers");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);AddVectoredExceptionHandler(0,localFault);
 Providers foundational(argv[1]);std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output opens");
 {ConnectModule server(directory,"server.dll");int status=-1;auto* client=server.factory("ServerGameClients004",&status);
  require(status==0&&uintptr_t(client)==uintptr_t(server.handle)+0x5b1ca0,"genuine004 static singleton identity");auto* v=methods(client);
  require(uintptr_t(v)==uintptr_t(server.handle)+0x495584&&v[0]==uintptr_t(server.handle)+0x2f4320,"actual vtable/player-limit identity");
  emit(out,uint32_t(16));
  for(unsigned i=0;i<16;++i){std::array<uint32_t,5> cells{{0x11223344u,0x9e3779b9u+i,0x55667788u+i,0xaabbccddu+i,0x88776655u}};const auto before=*static_cast<uintptr_t*>(client);
   reinterpret_cast<void(__thiscall*)(void*,int32_t*,int32_t*,int32_t*)>(v[0])(client,reinterpret_cast<int32_t*>(&cells[1]),reinterpret_cast<int32_t*>(&cells[2]),reinterpret_cast<int32_t*>(&cells[3]));
   require(cells[0]==0x11223344u&&cells[4]==0x88776655u&&cells[1]==2&&cells[2]==32&&cells[3]==24&&*static_cast<uintptr_t*>(client)==before,"actual limit outputs/guards/observed vptr");
   emit(out,cells[1]);emit(out,cells[2]);emit(out,cells[3]);
  }
  server.verify();
 } // Original module normal FreeLibrary occurs before foundational providers.
 foundational.verify();out.close();require(bool(out),"output closes");std::cout<<"PASS genuine004 provider lifetime and player-limit calls\n";return 0;
 }catch(const std::exception& e){std::cerr<<"PROVIDER_FAILED: "<<e.what()<<" OS="<<GetLastError()<<'\n';return 1;}}
