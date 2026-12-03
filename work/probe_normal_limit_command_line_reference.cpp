// ORIGINAL service observation only. No fake CommandLine or numeric answers.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN64
#error Genuine installed provider is x86; this is not native implementation.
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
template<class T>T read(std::istream& in){T v{};in.read(reinterpret_cast<char*>(&v),sizeof(v));require(bool(in),"complete input");return v;}
int main(int argc,char** argv){try{
 require(argc==4,"private provider/input/output");auto path=std::filesystem::canonical(argv[1]);require(path.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"isolated private provider");
 auto module=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);require(module,"private tier0 initialization");
 auto base=uintptr_t(module);auto get=GetProcAddress(module,"CommandLine");require(uintptr_t(get)==base+0x1b50,"actual exported getter");auto* object=reinterpret_cast<void*(__cdecl*)()>(get)();auto* table=*static_cast<uintptr_t**>(object);
 require(uintptr_t(object)==base+0x3a050&&uintptr_t(table)==base+0x2f434&&table[0]==base+0x1c90&&table[7]==base+0x2000,"actual singleton/vtable/create/integer identities");
 std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;auto* b=reinterpret_cast<const uint8_t*>(module);auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(b+reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
 for(unsigned j=0;j<nt->FileHeader.NumberOfSections;++j){auto& s=IMAGE_FIRST_SECTION(nt)[j];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({b+s.VirtualAddress,std::vector<uint8_t>(b+s.VirtualAddress,b+s.VirtualAddress+s.Misc.VirtualSize)});}
 std::ifstream in(argv[2],std::ios::binary);std::ofstream out(argv[3],std::ios::binary);require(in&&out,"test streams");auto count=read<uint32_t>(in);require(count>0&&count<10000,"bounded corpus");out.write(reinterpret_cast<char*>(&count),4);
 for(unsigned row=0;row<count;++row){auto n=read<uint32_t>(in);require(n>0&&n<16,"bounded argc");std::vector<std::string> args;
  for(unsigned j=0;j<n;++j){auto size=read<uint32_t>(in);require(size<128,"bounded token");std::string token(size,'\0');in.read(token.data(),size);require(in&&token.find(char(0))==std::string::npos,"ordinary input token");args.push_back(std::move(token));}
  const auto beforeArgs=args;std::vector<const char*> pointers;for(const auto& a:args)pointers.push_back(a.c_str());auto beforePointers=pointers;
  reinterpret_cast<void(__thiscall*)(void*,int,const char*const*)>(table[0])(object,int(n),pointers.data());
  require(args==beforeArgs&&pointers==beforePointers,"create preserves supplied tokens/pointers");
  std::array<uint8_t,0x810> before{};std::memcpy(before.data(),object,before.size());
  int32_t value=0;for(unsigned repeat=0;repeat<2;++repeat){auto result=reinterpret_cast<int32_t(__thiscall*)(void*,const char*,int32_t)>(table[7])(object,"-maxplayers",-1);if(repeat)require(result==value,"repeat query stable");value=result;require(std::memcmp(before.data(),object,before.size())==0&&args==beforeArgs&&pointers==beforePointers,"query preserves observed singleton window and input storage");}
  out.write(reinterpret_cast<char*>(&value),4);
 }
 require(in.peek()==std::char_traits<char>::eof(),"complete corpus consumed");for(const auto& p:code)require(std::memcmp(p.first,p.second.data(),p.second.size())==0,"all private provider executable sections unchanged");
 const char* finish[]={"owned-reference-finished"};reinterpret_cast<void(__thiscall*)(void*,int,const char*const*)>(table[0])(object,1,finish);out.close();require(bool(out),"complete result");require(FreeLibrary(module)!=0,"provider reference released");std::cout<<"PASS genuine command-line integer lookup\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
