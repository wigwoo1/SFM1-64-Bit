#pragma once
// Test-only effective material inputs. Native policy output is an independent
// pinned earlier reference, never used to construct the owned x64 table.
#include "source_bsp_collision_surface_table_candidate.h"
inline std::vector<SourceBspCollisionSurfaceEntryCandidate> worldBoundEntries;
inline std::vector<std::array<uint16_t,2>> worldBoundPairs;
inline std::vector<uint32_t> worldBoundMapping;
template<class T>T worldBoundRead(std::istream& in){T v{};if(!in.read(reinterpret_cast<char*>(&v),sizeof(v)))throw std::runtime_error("world material fixture truncated");return v;}
inline std::string worldBoundString(std::istream& in){const auto n=worldBoundRead<uint32_t>(in);if(n>1u<<24)throw std::runtime_error("world material string extent");std::string s(n,'\0');if(!in.read(s.data(),n))throw std::runtime_error("world material string read");return s;}
inline void worldBoundInitialize(const std::vector<uint8_t>& bsp,int32_t hdr){
#ifdef _WIN64
 std::ifstream in(worldRealEnvironment("SFM64_WORLD_MATERIAL_INPUT"),std::ios::binary);
 auto count=worldBoundRead<uint32_t>(in);if(count>4096)throw std::runtime_error("world material scripts count");
 std::vector<SourceSurfaceScriptCandidate> scripts;
 for(uint32_t i=0;i<count;++i){auto name=worldBoundString(in),text=worldBoundString(in);scripts.push_back({std::move(name),std::move(text)});}
 count=worldBoundRead<uint32_t>(in);if(count>2048)throw std::runtime_error("world material count");
 std::vector<SourceBspCollisionMaterialParametersCandidate> parameters;
 for(uint32_t i=0;i<count;++i){SourceBspCollisionMaterialParametersCandidate m;m.name=worldBoundString(in);const auto flags=worldBoundRead<uint32_t>(in);if(flags>15)throw std::runtime_error("world material flags");m.available=(flags&1)!=0;m.error=(flags&2)!=0;if(flags&4)m.primary=worldBoundString(in);if(flags&8)m.secondary=worldBoundString(in);parameters.push_back(std::move(m));}
 if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("world material input trailing bytes");
 const SourceSurfaceNameTableCandidate properties(scripts);
 if(properties.size()!=worldResolvedAssets->surfaceNames().size()||properties.lookup("metal")!=worldResolvedAssets->surfaceNames().lookup("metal")||properties.lookup("wood")!=worldResolvedAssets->surfaceNames().lookup("wood"))throw std::runtime_error("world/prop property namespace mismatch");
 const SourceBspCollisionSurfaceTableCandidate table(bsp,parameters,properties,hdr);
 worldBoundEntries=table.entries();worldBoundPairs=table.displacementProperties();worldBoundMapping=table.textureToSurface();
#else
 (void)bsp;(void)hdr;
 std::ifstream in(worldRealEnvironment("SFM64_NATIVE_WORLD_MATERIAL_TABLE"),std::ios::binary);
 const auto count=worldBoundRead<uint32_t>(in);if(count>2048)throw std::runtime_error("native world material count");
 worldBoundEntries.clear();worldBoundPairs.clear();worldBoundMapping.clear();
 for(uint32_t i=0;i<count;++i){auto name=worldBoundString(in);const auto property=worldBoundRead<uint16_t>(in),flags=worldBoundRead<uint16_t>(in);worldBoundEntries.push_back({std::move(name),property,flags});}
 const auto mappings=worldBoundRead<uint32_t>(in);if(mappings>65535)throw std::runtime_error("native world mapping count");for(uint32_t i=0;i<mappings;++i)worldBoundMapping.push_back(worldBoundRead<uint32_t>(in));
 const auto pairs=worldBoundRead<uint32_t>(in);if(pairs>65535)throw std::runtime_error("native world pairs count");for(uint32_t i=0;i<pairs;++i){const auto a=worldBoundRead<uint16_t>(in),b=worldBoundRead<uint16_t>(in);worldBoundPairs.push_back({a,b});}
 if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("native world table trailing bytes");
#endif
 std::ofstream out(std::string(__argv[__argc-1])+".world-table-"+std::to_string(hdr),std::ios::binary);
 supportPut(out,uint32_t(worldBoundEntries.size()));for(const auto&e:worldBoundEntries){supportPut(out,uint32_t(e.name.size()));out.write(e.name.data(),std::streamsize(e.name.size()));supportPut(out,e.property);supportPut(out,e.flags);}
 supportPut(out,uint32_t(worldBoundMapping.size()));for(auto v:worldBoundMapping)supportPut(out,v);
 supportPut(out,uint32_t(worldBoundPairs.size()));for(const auto&v:worldBoundPairs)supportPut(out,v);
 out.flush();if(!out)throw std::runtime_error("world material table output");
}
