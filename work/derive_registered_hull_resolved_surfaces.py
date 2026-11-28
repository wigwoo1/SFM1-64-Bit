"""Derive isolated paired hull fixtures; accepted inputs remain unchanged."""
from pathlib import Path

root = Path(__file__).resolve().parent
geometry = (root / 'world_engine_registered_hull_geometry_fixture.h').read_text()
geometry = geometry.replace('inline void worldRealInitialize(){', '''
#include "source_loose_collision_scene_assets_candidate.h"
inline std::vector<uint16_t> worldResolvedNativeProperties;
inline std::unique_ptr<SourceLooseCollisionSceneAssetsCandidate> worldResolvedAssets;
inline void worldResolvedInitialize(){
#ifdef _WIN64
 std::ifstream in(worldRealEnvironment("SFM64_SURFACE_MOUNTS"));
 if(!in)throw std::runtime_error("resolved surface mounts read");
 std::vector<std::filesystem::path> mounts;std::string line;
 while(std::getline(in,line)){if(!line.empty()&&line.back()=='\\r')line.pop_back();if(!line.empty())mounts.emplace_back(line);}
 std::vector<uint64_t> ids;for(size_t i=0;i<worldProps->models().size();++i)ids.push_back((uint64_t(i+1)<<32)|0x12345678u);
 worldResolvedAssets=std::make_unique<SourceLooseCollisionSceneAssetsCandidate>(*worldProps,mounts,ids);
 std::ofstream out(std::string(__argv[__argc-1])+".resolved-model-surfaces",std::ios::binary);
 for(const auto&surface:worldResolvedAssets->modelSurfaces()){
  supportPut(out,surface.model);supportPut(out,uint32_t(surface.bones.size()));
  for(int32_t bone:surface.bones)supportPut(out,bone);
 }
 out.flush();if(!out)throw std::runtime_error("resolved model surface output");
#else
 std::ifstream in(worldRealEnvironment("SFM64_NATIVE_SURFACE_PROPERTIES"),std::ios::binary);
 worldResolvedNativeProperties.resize(worldProps->models().size());
 if(!in.read(reinterpret_cast<char*>(worldResolvedNativeProperties.data()),std::streamsize(worldResolvedNativeProperties.size()*2))||in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("pinned native surface table extent");
#endif
}
inline void worldRealInitialize(){''', 1)
geometry = geometry.replace('worldProps=std::make_unique<SourceBspStaticPropsCandidate>(worldRealRead(__argv[2]));', 'worldProps=std::make_unique<SourceBspStaticPropsCandidate>(worldRealRead(__argv[2]));worldResolvedInitialize();', 1)
geometry = geometry.replace('inline uint16_t worldRealSurface(unsigned id){return uint16_t(0x7100u+id);}', '''inline uint16_t worldRealSurface(unsigned id){
 const auto model=worldProps->records().at(id-1).model;
#ifdef _WIN64
 return worldResolvedAssets->modelSurfaces().at(model).traceSurfaceProperty();
#else
 return worldResolvedNativeProperties.at(model);
#endif
}''', 1)
(root / 'world_registered_hull_resolved_geometry_fixture.h').write_text(geometry)
for arch, source in [('x86','world_engine_registered_hull_fixture.h'), ('x64','world_registered_hull_trace_services_fixture.h')]:
    text = (root / source).read_text().replace('"world_engine_registered_hull_geometry_fixture.h"', '"world_registered_hull_resolved_geometry_fixture.h"')
    (root / f'world_registered_hull_resolved_{arch}_fixture.h').write_text(text)
probe=(root/'probe_world_engine_registered_hull.cpp').read_text().replace('#include "world_engine_registered_hull_fixture.h"', '#ifdef _WIN64\n#include "world_registered_hull_resolved_x64_fixture.h"\n#else\n#include "world_registered_hull_resolved_x86_fixture.h"\n#endif')
(root/'probe_registered_hull_resolved_surfaces.cpp').write_text(probe)
build=(root/'build_world_engine_registered_hull.cmd').read_text().replace('probe_world_engine_registered_hull.cpp','probe_registered_hull_resolved_surfaces.cpp').replace('world_engine_registered_hull_x86','registered_hull_resolved_surfaces_x86').replace('world_engine_registered_hull_x64','registered_hull_resolved_surfaces_x64')
(root/'build_registered_hull_resolved_surfaces.cmd').write_text(build)
