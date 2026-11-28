"""Derive an isolated combined-trace harness using real file-pipeline outputs."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def replace_once(source, old, new):
    if source.count(old) != 1:
        raise RuntimeError(f"expected one derivation anchor: {old[:80]!r}")
    return source.replace(old, new, 1)

def main():
    (ROOT/'world_hull_actual_material_geometry_fixture.h').write_bytes(
        (ROOT/'world_registered_hull_resolved_geometry_fixture.h').read_bytes())
    for arch in ('x86','x64'):
        name=f'world_hull_actual_material_{arch}_fixture.h'
        source=(ROOT/f'world_registered_hull_resolved_{arch}_fixture.h').read_text()
        source=replace_once(source, 'world_registered_hull_resolved_geometry_fixture.h',
                            'world_hull_actual_material_geometry_fixture.h')
        (ROOT/name).write_text(source,encoding='utf-8',newline='')
    source=(ROOT/'world_hull_effective_material_bindings_fixture.h').read_text()
    (ROOT/'world_hull_actual_material_bindings_fixture.h').write_text(source,encoding='utf-8',newline='')
    source=(ROOT/'probe_world_hull_effective_materials.cpp').read_text()
    source=replace_once(source,'world_registered_hull_resolved_x64_fixture.h','world_hull_actual_material_x64_fixture.h')
    source=replace_once(source,'world_registered_hull_resolved_x86_fixture.h','world_hull_actual_material_x86_fixture.h')
    source=replace_once(source,'world_hull_effective_material_bindings_fixture.h','world_hull_actual_material_bindings_fixture.h')
    (ROOT/'probe_world_hull_actual_material_trace.cpp').write_text(source,encoding='utf-8',newline='')
    source=(ROOT/'build_world_hull_effective_materials.cmd').read_text()
    if 'probe_world_hull_effective_materials.cpp' not in source: raise RuntimeError('missing probe build input')
    source=source.replace('probe_world_hull_effective_materials.cpp','probe_world_hull_actual_material_trace.cpp')
    source=source.replace('world_hull_effective_materials_x','world_hull_actual_material_trace_x')
    (ROOT/'build_world_hull_actual_material_trace.cmd').write_text(source,encoding='utf-8',newline='')

if __name__=='__main__': main()
