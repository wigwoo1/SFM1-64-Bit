#pragma once
// x86 TEST ONLY: normal Windows relocation without engine startup/import loads.
// DONT_RESOLVE_DLL_REFERENCES is a legacy loader option, not a production loading
// strategy. Only authenticated leaf accessor/index bodies (no import calls on
// valid inputs) execute. No original file is copied, changed or published.
#ifdef _WIN64
#error x86 reference fixture only
#endif
struct RelocatedEngineAccessorTestFixture {
    HMODULE module=nullptr;uint8_t* base=nullptr;size_t size=0;
    std::vector<uint8_t> before;
    std::vector<std::pair<const uint8_t*,std::vector<uint8_t>>> code;
    explicit RelocatedEngineAccessorTestFixture(const char* path){
        require(!GetModuleHandleA("engine.dll")&&!GetModuleHandleA("tier0.dll")&&!GetModuleHandleA("vstdlib.dll"),"private process without original engine dependencies");
        module=LoadLibraryExA(path,nullptr,DONT_RESOLVE_DLL_REFERENCES);require(module!=nullptr,"private uninitialized engine mapping");base=reinterpret_cast<uint8_t*>(module);
        const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+dos->e_lfanew);
        require(nt->FileHeader.Machine==IMAGE_FILE_MACHINE_I386&&nt->OptionalHeader.ImageBase==uintptr_t(base)&&base!=reinterpret_cast<uint8_t*>(0x10000000),"engine relocated separately from server; mapped header tracks actual base");size=nt->OptionalHeader.SizeOfImage;
        require(!GetModuleHandleA("tier0.dll")&&!GetModuleHandleA("vstdlib.dll"),"original dependencies not loaded");
        for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){const auto& section=IMAGE_FIRST_SECTION(nt)[i];if(section.Characteristics&IMAGE_SCN_MEM_EXECUTE){const auto* p=base+section.VirtualAddress;code.push_back({p,{p,p+section.Misc.VirtualSize}});}}
        auto* object=reinterpret_cast<void*>(base+0x402a1c);const auto engineMethods=*reinterpret_cast<uintptr_t**>(object);
        require(engineMethods[0x180/4]==uintptr_t(base+0x12ada0),"relocated actual VEngineServer022 accessor method");
        require(reinterpret_cast<void*(__cdecl*)()>(base+0x12a190)()==object,"actual engine interface factory identity");
    }
    void bind(void* records,void* accessors,uint32_t count){
        *reinterpret_cast<uint32_t*>(base+0x60d700)=count;*reinterpret_cast<uint32_t*>(base+0x60d704)=uint32_t(uintptr_t(records));*reinterpret_cast<uint32_t*>(base+0x60d708)=uint32_t(uintptr_t(accessors));
        before.assign(base,base+size);
    }
    void verify()const{require(before.size()==size&&std::memcmp(base,before.data(),size)==0,"engine getter changed image data");for(const auto& range:code)require(std::memcmp(range.first,range.second.data(),range.second.size())==0,"engine relocated executable sections changed");}
    ~RelocatedEngineAccessorTestFixture(){if(module)FreeLibrary(module);}
};
