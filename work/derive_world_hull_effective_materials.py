from pathlib import Path
root=Path(__file__).resolve().parent
probe=(root/'probe_registered_hull_resolved_surfaces.cpp').read_text()
probe=probe.replace('using Vec=std::array<float,3>;', '#include "world_hull_effective_material_bindings_fixture.h"\nusing Vec=std::array<float,3>;',1)
probe=probe.replace('return {uint16_t(1000+id),materialFlags[id]};', 'return {worldBoundEntries.at(id).property,worldBoundEntries.at(id).flags};',1)
probe=probe.replace('uint32_t(1000+i)|(uint32_t(materialFlags[i])<<16)', 'uint32_t(worldBoundEntries.at(i).property)|(uint32_t(worldBoundEntries.at(i).flags)<<16)',1)
probe=probe.replace('for(unsigned hdrType=0;hdrType<2;++hdrType){const SourceBspDisplacementCollisionCandidate', 'for(unsigned hdrType=0;hdrType<2;++hdrType){worldBoundInitialize(bsp,int32_t(hdrType));require(worldBoundMapping==materialMapping&&worldBoundEntries.size()==materialFlags.size(),"world material namespace");for(size_t i=0;i<materialFlags.size();++i)require(worldBoundEntries[i].flags==materialFlags[i],"world flag union");const SourceBspDisplacementCollisionCandidate',1)
probe=probe.replace('properties.push_back({uint16_t(100+i),uint16_t(500+i)});', 'properties.push_back(worldBoundPairs.at(i));',1)
(root/'probe_world_hull_effective_materials.cpp').write_text(probe)
build=(root/'build_registered_hull_resolved_surfaces.cmd').read_text().replace('probe_registered_hull_resolved_surfaces.cpp','probe_world_hull_effective_materials.cpp').replace('registered_hull_resolved_surfaces_x','world_hull_effective_materials_x')
(root/'build_world_hull_effective_materials.cmd').write_text(build)
