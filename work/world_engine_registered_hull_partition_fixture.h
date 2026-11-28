#pragma once
#ifndef _WIN64
// Test-only normal imports + actual original partition constructor, insertion,
// query and destruction. Box inputs come from original physics GetAABB.
alignas(16) inline std::array<uint8_t,0x268>worldScenePartitionStorage{};
inline void*worldScenePartition=nullptr;
inline std::array<uint8_t,64>worldScenePartitionCvar{};
inline void worldSceneNativeBindImports(uint8_t* engine){
    const auto file=worldRealRead(__argv[1]);const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(file.data()+dos->e_lfanew);
    const auto descriptors=reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(engine+nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    const auto tier=GetModuleHandleA("tier0.dll");if(!tier)throw std::runtime_error("scene normally loaded tier0 missing");
    for(auto*d=descriptors;d->Name;++d){const char*name=reinterpret_cast<const char*>(engine+d->Name);HMODULE module=nullptr;if(!_stricmp(name,"tier0.dll"))module=tier;else if(!_stricmp(name,"KERNEL32.dll"))module=GetModuleHandleA("KERNEL32.dll");else continue;
        auto*lookup=reinterpret_cast<const IMAGE_THUNK_DATA32*>(engine+d->OriginalFirstThunk);auto*target=reinterpret_cast<IMAGE_THUNK_DATA32*>(engine+d->FirstThunk);
        for(;lookup->u1.AddressOfData;++lookup,++target){if(IMAGE_SNAP_BY_ORDINAL32(lookup->u1.Ordinal))throw std::runtime_error("scene ordinal import");const char*symbol=reinterpret_cast<const char*>(engine+lookup->u1.AddressOfData+2);const auto address=GetProcAddress(module,symbol);if(!address)throw std::runtime_error("scene import missing");target->u1.Function=uint32_t(address);}
    }
    supportWriteNative(engine,0x668684,uintptr_t(worldScenePartitionCvar.data()));
}
inline void worldSceneNativeStart(uint8_t* engine){
    worldScenePartitionStorage.fill(0xa7);worldScenePartition=worldScenePartitionStorage.data()+16;std::memset(worldScenePartition,0,0x248);
    using Construct=void*(__thiscall*)(void*);reinterpret_cast<Construct>(engine+0x1c37d0)(worldScenePartition);
    const auto table=*reinterpret_cast<uintptr_t**>(worldScenePartition);const std::array<float,3>lo{-16384,-16384,-16384},hi{16384,16384,16384};using Initialize=void(__thiscall*)(void*,const float*,const float*);reinterpret_cast<Initialize>(table[32])(worldScenePartition,lo.data(),hi.data());
    using Bounds=void(__thiscall*)(void*,float*,float*,void*,const float*,const float*);using Create=uint16_t(__thiscall*)(void*,void*,int,const float*,const float*);
    std::ofstream states(std::string(__argv[__argc-1])+".native-registration",std::ios::binary);unsigned inserted=0;
    for(size_t i=0;i<worldProps->records().size();++i){const auto&r=worldProps->records()[i];if(r.solidType==0)continue;if(r.solidType!=6)throw std::runtime_error("scene native solid unsupported");auto&a=*worldSceneNativeAssets.at(r.model);if(!a.loaded)continue;
        std::array<float,6>box{};const auto shape=supportReadNative<void**>(a.cache.data(),12)[0];reinterpret_cast<Bounds>(worldRealLibrary->table[23])(worldRealLibrary->object,box.data(),box.data()+3,shape,r.origin.data(),r.angles.data());
        const auto handle=reinterpret_cast<Create>(table[0])(worldScenePartition,worldMixedEntities[i].data(),0x65,box.data(),box.data()+3);if(handle!=inserted++)throw std::runtime_error("scene native partition handle");supportPut(states,uint32_t(i));supportPut(states,uint32_t(handle));supportPut(states,box);
        const auto record=supportReadNative<const uint8_t*>(static_cast<const uint8_t*>(worldScenePartition),0x10)+size_t(handle)*52;states.write(reinterpret_cast<const char*>(record),24);supportPut(states,uint32_t(supportReadNative<uint16_t>(record,0x1c)));supportPut(states,uint32_t(record[0x1e]));
    }
    states.flush();if(inserted!=145||!states)throw std::runtime_error("scene native registration inventory/output");
}
inline void worldSceneNativeEnumerate(uint32_t mask,const uint8_t* ray,void* collector){
    const auto table=*reinterpret_cast<uintptr_t**>(worldScenePartition);using Query=void(__thiscall*)(void*,int,const void*,bool,void*);std::array<uint8_t,80>before;std::memcpy(before.data(),ray,80);reinterpret_cast<Query>(table[14])(worldScenePartition,int(mask),ray,false,collector);if(std::memcmp(before.data(),ray,80))throw std::runtime_error("scene native partition changed ray");
}
inline void worldSceneNativeStop(){using Destroy=void(__thiscall*)(void*);reinterpret_cast<Destroy>(0x101c3e60)(worldScenePartition);for(unsigned i=0;i<16;++i)if(worldScenePartitionStorage[i]!=0xa7||worldScenePartitionStorage[0x258+i]!=0xa7)throw std::runtime_error("scene native partition canary");}
#endif
