#pragma once
// x86 TEST ONLY. Windows maps/relocates a second private module with imports
// unresolved and no DllMain. Independently predict every image byte first.
// No original file write, code patch or production loader/runtime dependency.
#ifndef _WIN64
#include <set>
struct RelocatedPrivateServerTestFixture {
 HMODULE module=nullptr;uint8_t* base=nullptr;size_t size=0;
 uint32_t delta=0,relocations=0;std::vector<uint8_t> expected;
 std::vector<std::pair<size_t,std::vector<uint8_t>>> code;
 explicit RelocatedPrivateServerTestFixture(const char* path){
  require(!GetModuleHandleA("server.dll"),"no existing original server module");
  std::ifstream f(path,std::ios::binary);require(bool(f),"read-only server PE");std::vector<uint8_t> file(std::istreambuf_iterator<char>(f),{});
  require(file.size()>=sizeof(IMAGE_DOS_HEADER),"server DOS bounds");auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
  require(dos->e_magic==IMAGE_DOS_SIGNATURE&&dos->e_lfanew>=0&&size_t(dos->e_lfanew)+sizeof(IMAGE_NT_HEADERS32)<=file.size(),"server NT bounds");
  auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(file.data()+dos->e_lfanew);
  require(nt->Signature==IMAGE_NT_SIGNATURE&&nt->FileHeader.Machine==IMAGE_FILE_MACHINE_I386&&nt->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR32_MAGIC&&nt->OptionalHeader.ImageBase==0x10000000,"server PE32 identity");
  size=nt->OptionalHeader.SizeOfImage;require(size>=0x723670&&size<=0x2000000,"server image bounds");
  require(nt->OptionalHeader.SizeOfHeaders<=file.size()&&nt->OptionalHeader.SizeOfHeaders<=size,"server header extent");
  const auto* sections=IMAGE_FIRST_SECTION(nt);require(reinterpret_cast<const uint8_t*>(sections+nt->FileHeader.NumberOfSections)<=file.data()+file.size(),"server section table bounds");
  std::vector<std::pair<size_t,size_t>> executable;
  expected.assign(size,0);std::memcpy(expected.data(),file.data(),nt->OptionalHeader.SizeOfHeaders);
  for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& s=sections[i];require(s.VirtualAddress<=size&&s.SizeOfRawData<=size-s.VirtualAddress&&s.PointerToRawData<=file.size()&&s.SizeOfRawData<=file.size()-s.PointerToRawData,"server raw section bounds");std::memcpy(expected.data()+s.VirtualAddress,file.data()+s.PointerToRawData,s.SizeOfRawData);if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)executable.push_back({s.VirtualAddress,s.SizeOfRawData});}
  const auto directory=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];require(directory.Size&&directory.VirtualAddress<size&&directory.Size<=size-directory.VirtualAddress,"server relocation directory");
  std::vector<uint32_t> targets;std::set<uint32_t> unique;
  for(size_t at=directory.VirtualAddress;at<directory.VirtualAddress+directory.Size;){
   require(directory.VirtualAddress+directory.Size-at>=8,"relocation block header");auto page=rd<uint32_t>(expected.data(),at),bytes=rd<uint32_t>(expected.data(),at+4);require(bytes>=8&&bytes%2==0&&bytes<=directory.VirtualAddress+directory.Size-at,"relocation block size");
   for(size_t p=at+8;p<at+bytes;p+=2){auto entry=rd<uint16_t>(expected.data(),p);const auto type=entry>>12;if(!type)continue;require(type==IMAGE_REL_BASED_HIGHLOW,"only authenticated HIGHLOW relocations");auto rva=page+(entry&0xfff);require(rva<=size-4&&unique.insert(rva).second,"unique in-range relocation target");targets.push_back(rva);}
   at+=bytes;
  }
  module=LoadLibraryExA(path,nullptr,DONT_RESOLVE_DLL_REFERENCES);require(module!=nullptr,"private rebased server mapping");base=reinterpret_cast<uint8_t*>(module);require(uintptr_t(base)!=0x10000000,"engine occupies preferred base; server rebased");
  delta=uint32_t(uintptr_t(base))-0x10000000u;
  for(auto target:targets)wr<uint32_t>(expected.data(),target,rd<uint32_t>(expected.data(),target)+delta);relocations=uint32_t(targets.size());
  // Windows updates this header field when it relocates an image.
  const auto imageBaseOffset=size_t(dos->e_lfanew)+offsetof(IMAGE_NT_HEADERS32,OptionalHeader)+offsetof(IMAGE_OPTIONAL_HEADER32,ImageBase);
  wr<uint32_t>(expected.data(),imageBaseOffset,uint32_t(uintptr_t(base)));
  if(std::memcmp(base,expected.data(),size)!=0){size_t at=0;while(at<size&&base[at]==expected[at])++at;throw std::runtime_error("independent relocated image mismatch at RVA "+std::to_string(at));}
  for(const auto& r:executable){code.push_back({r.first,{base+r.first,base+r.first+r.second}});for(size_t at=r.first;at<r.first+r.second;){MEMORY_BASIC_INFORMATION info{};require(VirtualQuery(base+at,&info,sizeof(info))==sizeof(info)&&info.Protect==PAGE_EXECUTE_READ,"mapped server original code RX throughout section");auto next=uintptr_t(info.BaseAddress)+info.RegionSize;require(next>uintptr_t(base+at),"code protection query progress");at=size_t(next-uintptr_t(base));}}
  require(!GetModuleHandleA("datacache.dll")&&!GetModuleHandleA("steam_api.dll"),"unresolved server imports did not load extra engine providers");
 }
 void* at(uint32_t preferred)const{require(preferred>=0x10000000&&preferred-0x10000000<size,"server preferred address bounds");return base+preferred-0x10000000;}
 void verify()const{for(const auto& r:code)require(std::memcmp(base+r.first,r.second.data(),r.second.size())==0,"rebased original executable bytes changed");}
 ~RelocatedPrivateServerTestFixture(){if(module)FreeLibrary(module);}
};
#endif
