"""Derive new native/owned contact probes without changing accepted fixtures."""
from pathlib import Path
root=Path(__file__).resolve().parent
probe=(root/'probe_registered_hull_resolved_surfaces.cpp').read_text()
begin=probe.index('  uint32_t random=0x439abc;')
end=probe.index('#ifndef _WIN64\n  observer.configure(false);',begin)
probe=probe[:begin]+r'''
  std::ifstream queries(worldRealEnvironment("SFM64_SPAWN_QUERIES"),std::ios::binary);
  if(!queries)throw std::runtime_error("measured spawn queries missing");
  for(unsigned ordinal=0;ordinal<4;++ordinal){
   std::array<Vec,4> q{};
   if(!queries.read(reinterpret_cast<char*>(q.data()),sizeof(q)))throw std::runtime_error("measured spawn query extent");
   const auto ray=sourceServerHullRayCandidate(q[0],q[1],q[2],q[3]);
   require(ray.swept&&!ray.isRay,"measured spawn swept hull flags");
   const auto expected=owned(world,meshes,tables,properties,ray,0x200400b,true,true);auto result=expected;
#ifndef _WIN64
   result=native(nativeWorld,tables.leafDisplacements,ray,0x200400b,true,true);
   require(result==expected,"measured spawn full trace mismatch");
#endif
   out.write(reinterpret_cast<const char*>(result.data()),result.size());require(bool(out),"spawn record write");
   ++cases;hits+=at<float>(result.data(),0x2c)<1;solid+=result[0x37]!=0;
   offsetCases+=ray.offset!=Vec{};
  }
  require(queries.peek()==std::char_traits<char>::eof(),"measured spawn query trailing data");
''' + probe[end:]
probe=probe.replace('require(hits&&solid&&positionsOff==0&&emptyCases&&offsetCases&&rounded,"engine world compute-enabled coverage");', 'require(cases==8&&positionsOff==0&&offsetCases==8,"measured spawn coverage");')
(root/'probe_measured_spawn_hull_contacts.cpp').write_text(probe)
build=(root/'build_registered_hull_resolved_surfaces.cmd').read_text().replace('probe_registered_hull_resolved_surfaces.cpp','probe_measured_spawn_hull_contacts.cpp').replace('registered_hull_resolved_surfaces_x','measured_spawn_hull_contacts_x')
(root/'build_measured_spawn_hull_contacts.cmd').write_text(build)
