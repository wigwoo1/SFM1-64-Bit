#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "source_whitelist_elapsed_candidate.h"
#ifndef _WIN64
int32_t originalElapsed(double begin,double finalTime){const float stored=static_cast<float>(begin);int32_t result=0;__asm{
 fld finalTime
 fsub stored
 mov eax,0x102ded50
 call eax
 mov result,eax
 }return result;}
#endif
int main(int argc,char** argv){try{require(argc==5,"engine/providers/query/wire or dash/dash/query/wire");std::ifstream input(argv[3],std::ios::binary);std::ofstream out(argv[4],std::ios::binary);uint32_t count=0;input.read(reinterpret_cast<char*>(&count),4);require(input&&out&&count&&count<20000,"bounded owned clock samples");
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);EngineCRTReferenceFixture runtime(image);auto clock=reinterpret_cast<double(__cdecl*)()>(GetProcAddress(providers.tier,"Plat_FloatTime"));require(clock,"genuine private timer export");emit(out,count+16);
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-","native reporting arithmetic independent of original runtime");emit(out,count);
#endif
 auto row=[&](double begin,double end){const auto native=sourceWhitelistElapsedCandidate(begin,end);
#ifndef _WIN64
 const auto actual=originalElapsed(begin,end);require(actual==native,"real original conversion versus owned arithmetic");
#else
 const auto actual=native;
#endif
 emit(out,begin);emit(out,end);emit(out,actual);};
 for(unsigned i=0;i<count;++i){double values[2]{};input.read(reinterpret_cast<char*>(values),sizeof(values));require(bool(input),"complete timestamp pair");row(values[0],values[1]);}require(input.peek()==std::char_traits<char>::eof(),"query extent");
#ifndef _WIN64
 for(unsigned i=0;i<16;++i){const auto begin=clock(),end=clock();row(begin,end);}auto expected=runtime.stop();require(std::memcmp(image.base,expected.data(),image.size)==0,"whole engine unchanged beyond genuine CRT lifetime");providers.verify();image.verify();require(VirtualFree(image.base,0,MEM_RELEASE),"retire private image");
#endif
 out.close();require(bool(out),"wire closes");std::cout<<"PASS elapsed reporting arithmetic\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
