#pragma once
#include "material_parameter_orchestration_native_fixture.h"
// Compose the previously verified LightmappedParametersNativeFixture service
// bindings with the isolated complete-loop fixture. No executable code edits.
struct WorldMaterialFileParametersNativeFixture:MaterialParameterOrchestrationNativeFixture {
    std::array<uint32_t,32> lightFog{},lightwarp{},fancyBlend{};
    std::array<uintptr_t,7> lightInitMethods{};
    uintptr_t lightInitObject=0;
    static WorldMaterialFileParametersNativeFixture& self(){return *static_cast<WorldMaterialFileParametersNativeFixture*>(active);}
    static uint32_t __fastcall init5(void*,void*){return 0;}
    static uint32_t __fastcall init6(void*,void*){return 0;}
    static void __cdecl lightWarning(const char* format,...){
        auto& f=self();if(format==reinterpret_cast<const char*>(f.stdBase+0x94000)){++f.shaderWarnings;return;}
        VertexLitConcreteNativeFixture::stdWarning(format);
    }
    WorldMaterialFileParametersNativeFixture(const char* material,const char* directory)
        :MaterialParameterOrchestrationNativeFixture(material,directory){
        stdWord(0xc4394,reinterpret_cast<uintptr_t>(lightFog.data()));
        stdWord(0xc43ec,reinterpret_cast<uintptr_t>(lightwarp.data()));
        stdWord(0xc449c,reinterpret_cast<uintptr_t>(fancyBlend.data()));
        lightInitMethods.fill(reinterpret_cast<uintptr_t>(&unexpected));
        lightInitMethods[5]=reinterpret_cast<uintptr_t>(&init5);lightInitMethods[6]=reinterpret_cast<uintptr_t>(&init6);
        lightInitObject=reinterpret_cast<uintptr_t>(lightInitMethods.data());stdWord(0xdb9e0,reinterpret_cast<uintptr_t>(&lightInitObject));
        import(0x890f8,reinterpret_cast<uintptr_t>(&lightWarning));
    }
};
