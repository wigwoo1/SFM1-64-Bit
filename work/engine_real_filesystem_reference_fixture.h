#pragma once
// Authored real filesystem adapter promoted unchanged from the accepted
// material file probe. The engine parser remains separate.
#ifndef _WIN64
struct NativeMaterialFileSystemFixture {
 HMODULE module=nullptr;void*object=nullptr;uintptr_t*table=nullptr;std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>>code;
 explicit NativeMaterialFileSystemFixture(const std::string&dir){module=LoadLibraryExA((dir+"\\filesystem_stdio.dll").c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);if(!module)throw std::runtime_error("normal filesystem load");using Factory=void*(__cdecl*)(const char*,int*);auto factory=reinterpret_cast<Factory>(GetProcAddress(module,"CreateInterface"));if(!factory)throw std::runtime_error("filesystem factory");int status=-1;object=factory("VFileSystem017",&status);if(!object||status)throw std::runtime_error("filesystem interface");table=*reinterpret_cast<uintptr_t**>(object);if(table[10]-uintptr_t(module)!=0xea40||table[12]-uintptr_t(module)!=0xb190||table[16]-uintptr_t(module)!=0xb6a0)throw std::runtime_error("filesystem path ABI changed");auto base=reinterpret_cast<const uint8_t*>(module);auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);auto nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+dos->e_lfanew);for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto&s=IMAGE_FIRST_SECTION(nt)[i];if(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)code.push_back({base+s.VirtualAddress,std::vector<uint8_t>(base+s.VirtualAddress,base+s.VirtualAddress+s.Misc.VirtualSize)});}}
 void add(const std::string&path,const std::string&id,int position){using Add=void(__thiscall*)(void*,const char*,const char*,int);reinterpret_cast<Add>(table[10])(object,path.c_str(),id.c_str(),position);}
 void verify()const{for(const auto&s:code)if(std::memcmp(s.first,s.second.data(),s.second.size()))throw std::runtime_error("original filesystem code changed");}
 ~NativeMaterialFileSystemFixture(){if(object){using Remove=void(__thiscall*)(void*);reinterpret_cast<Remove>(table[12])(object);}if(module)FreeLibrary(module);}
};
#endif
