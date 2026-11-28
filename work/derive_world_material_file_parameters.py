from pathlib import Path
root=Path(__file__).resolve().parent
probe=(root/'probe_material_file_parameters.cpp').read_text()
probe=probe.replace('#include "material_file_parameters_candidate.h"','#include "material_file_parameters_candidate.h"\n#include "source_world_collision_material_parameters_candidate.h"')
probe=probe.replace('require(materialFileParametersCandidate(result,name,provider,env,settings,hardware,bool(prefix)),"Owned file parameter refusal");', 'if(!materialFileParametersCandidate(result,name,provider,env,settings,hardware,bool(prefix)))throw std::runtime_error("Owned world file parameter refusal case="+std::to_string(i)+" material="+name);')
probe=probe.replace('    const auto n=word(in);', '    std::ofstream collision(std::string(argv[3])+".collision-fields",std::ios::binary);require(bool(collision),"Collision field output");\n    const auto n=word(in);',1)
probe=probe.replace('        rawDocument(raw,result.source);', '''        const auto fields=sourceWorldCollisionMaterialParametersCandidate(name,result.material);
        put(collision,(fields.primary?1u:0u)|(fields.secondary?2u:0u));
        if(fields.primary)putText(collision,*fields.primary);if(fields.secondary)putText(collision,*fields.secondary);
        rawDocument(raw,result.source);''',1)
probe=probe.replace('    require(in.peek()==', '    collision.flush();require(bool(collision),"Collision fields flush");\n    require(in.peek()==',1)
(root/'probe_world_material_file_parameters.cpp').write_text(probe)
native=(root/'probe_material_parameter_orchestration.cpp').read_text()
native=native.replace('#include "material_parameter_orchestration_native_fixture.h"','#include "world_material_file_parameters_native_fixture.h"')
native=native.replace('MaterialParameterOrchestrationNativeFixture native(argv[1],argv[2]);','WorldMaterialFileParametersNativeFixture native(argv[1],argv[2]);')
native=native.replace('    auto oldMxcsr=', '    std::ofstream collision(std::string(argv[4])+".collision-fields",std::ios::binary);need(bool(collision),"Original collision field output");\n    auto oldMxcsr=',1)
native=native.replace('        native.cleanupResult();', '''        std::array<std::optional<std::string>,2> fields;
        for(unsigned i=0;i<native.material[0x22];++i){auto* variable=static_cast<uint8_t*>(reinterpret_cast<void**>(array)[i]);
            using Name=const char*(__thiscall*)(void*);const std::string name=reinterpret_cast<Name>(0x10017b80)(variable);
            const int slot=name=="$surfaceprop"?0:name=="$surfaceprop2"?1:-1;
            if(slot<0)continue;need(!fields[size_t(slot)],"Duplicate original collision field");
            using GetString=const char*(__thiscall*)(void*);const char* value=reinterpret_cast<GetString>(0x10017de0)(variable);
            need(value!=nullptr,"Original field GetString");fields[size_t(slot)]=value;
        }
        const uint32_t flags=(fields[0]?1u:0u)|(fields[1]?2u:0u);collision.write(reinterpret_cast<const char*>(&flags),4);
        for(const auto& field:fields)if(field){const auto length=uint32_t(field->size());collision.write(reinterpret_cast<const char*>(&length),4);collision.write(field->data(),length);}
        native.cleanupResult();''',1)
native=native.replace('    out.flush();need(cases', '    collision.flush();need(bool(collision),"Original collision fields flush");\n    out.flush();need(cases',1)
(root/'probe_world_material_parameters_native.cpp').write_text(native)
build=(root/'build_material_file_parameters.cmd').read_text().replace('set "OUT=%CD%\\outputs\\material-file-parameters-20261026"','set "OUT=%~1"\nif not defined OUT exit /b 2').replace('work\\probe_material_file_parameters.cpp','work\\probe_world_material_file_parameters.cpp')
build=build.replace('work\\probe_material_parameter_orchestration.cpp','work\\probe_world_material_parameters_native.cpp')
(root/'build_world_material_file_parameters.cmd').write_text(build)
