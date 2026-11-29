"""Derive isolated real-material placement verification without editing accepted gates."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def replace_once(text, old, new):
    assert text.count(old) == 1, (old, text.count(old))
    return text.replace(old, new, 1)

child = (ROOT/'probe_live_spawn_collision_child.cpp').read_text()
child = replace_once(child, 'using Vec=std::array<float,3>;', '#include "world_hull_effective_material_bindings_fixture.h"\nusing Vec=std::array<float,3>;')
child = replace_once(child, 'return {uint16_t(1000+id),materialFlags[id]};', 'return {worldBoundEntries.at(id).property,worldBoundEntries.at(id).flags};')
child = replace_once(child, 'uint32_t(1000+i)|(uint32_t(materialFlags[i])<<16)', 'uint32_t(worldBoundEntries.at(i).property)|(uint32_t(worldBoundEntries.at(i).flags)<<16)')
child = replace_once(child, 'for(unsigned hdrType=0;hdrType<2;++hdrType){const SourceBspDisplacementCollisionCandidate', 'for(unsigned hdrType=0;hdrType<2;++hdrType){worldBoundInitialize(bsp,int32_t(hdrType));require(worldBoundMapping==materialMapping&&worldBoundEntries.size()==materialFlags.size(),"world material namespace");for(size_t i=0;i<materialFlags.size();++i)require(worldBoundEntries[i].flags==materialFlags[i],"world flag union");const SourceBspDisplacementCollisionCandidate')
child = replace_once(child, 'properties.push_back({uint16_t(100+i),uint16_t(500+i)});', 'properties.push_back(worldBoundPairs.at(i));')
(ROOT/'probe_real_material_spawn_collision_child.cpp').write_text(child, encoding='utf-8')
build = (ROOT/'build_live_spawn_placement_composition.cmd').read_text().replace('probe_live_spawn_collision_child.cpp', 'probe_real_material_spawn_collision_child.cpp')
(ROOT/'build_real_material_spawn_placement.cmd').write_text(build, encoding='utf-8')

verifier = (ROOT/'verify_live_spawn_placement_composition.py').read_text()
verifier = verifier.replace('"""Live original placement/wrapper -> child geometry versus owned x64."""', '"""Real file-derived surface properties in live original/owned spawn placement."""')
verifier = replace_once(verifier, "import argparse, hashlib, json, os, re, shutil, struct, subprocess, tempfile", "import argparse, ast, hashlib, json, os, re, shutil, struct, subprocess, tempfile")
verifier = replace_once(verifier, "for n in ['verify_live_spawn_placement_composition.py'", "for n in ['verify_real_material_spawn_placement.py','derive_real_material_spawn_placement.py','probe_real_material_spawn_collision_child.cpp','build_real_material_spawn_placement.cmd','verify_live_spawn_placement_composition.py'")
verifier = replace_once(verifier, "str(ROOT/'build_live_spawn_placement_composition.cmd')", "str(ROOT/'build_real_material_spawn_placement.cmd')")
anchor = "    env=os.environ.copy();env.update("
at = verifier.index(anchor)
verifier = verifier[:at] + '''    material_receipt=TEST/'20261128-real-material-trace-wiring/combined-trace/verify-ts4ewkw5/results.json'
    assert sha(material_receipt)==MATERIAL_RECEIPT_SHA
    materials=load(material_receipt);guards[str(material_receipt)]=MATERIAL_RECEIPT_SHA
    for key in ('material_source_sha256','frozen_policy_and_trace_source_sha256'):
        for name,h in materials[key].items():assert sha(ROOT/name)==h,name;guards[str(ROOT/name)]=h
    for path,h in materials['surface_script_sources'].items():assert sha(path)==h,path;guards[path]=h
    assert sha(materials['material_receipt'])==materials['material_receipt_sha256']
    guards[materials['material_receipt']]=materials['material_receipt_sha256']
    material_source=load(materials['material_receipt'])
    for path,h in material_source['original_sha256'].items():assert sha(path)==h,path;guards[path]=h
    for item in materials['profiles']:
        for path_key,hash_key in [('owned_input','owned_input_sha256'),('native_table','native_table_sha256'),('original_fields_path','original_fields_sha256'),('owned_fields_path','owned_fields_sha256')]:
            assert sha(item[path_key])==item[hash_key];guards[item[path_key]]=item[hash_key]
    placement_receipt=TEST/'20261128-spawn-placement-composition/verify-nx_ryalm/results.json'
    assert sha(placement_receipt)=='a66f0d6920093ba51e6d1bde222b2c42aae64f03e4e2f2f121a071e608c68d32'
    guards[str(placement_receipt)]=sha(placement_receipt)
    placement_prior=load(placement_receipt)
    for b in placement_prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    for old_run in placement_prior['runs']:assert sha(old_run['output'])==old_run['sha256'];guards[old_run['output']]=old_run['sha256']
    def same_geometry(a,b):
        return len(a)==len(b)==92 and a[:68]==b[:68] and a[70:]==b[70:]
''' + verifier[at:]
start = verifier.index("    for arch in ['x86','x64']:")
end = verifier.index('    assert closure()==frozen', start)
block = verifier[start:end]
block = block.replace("output=run/f'{arch}-{repeat}.bin'", "output=run/f\"{material['name']}-{arch}-{repeat}.bin\"")
block = replace_once(block, "assert trace==expected,('placement trace differs',arch,repeat,case)", "assert same_geometry(trace,expected),('placement geometry differs',arch,repeat,case)")
block = replace_once(block, "assert actual==expected,(kind,case)", "assert (all(same_geometry(actual[i:i+92],expected[i:i+92]) for i in range(0,len(actual),92)) and len(actual)==len(expected)) if kind=='physics' else actual==expected,(kind,case)")
block = replace_once(block, "per_run.append(dict(case=case", "\n                for hdr in (0,1):\n                    table=Path(str(childBase)+'.world-table-'+str(hdr));assert sha(table)==material['native_table_sha256'];guards[str(table)]=sha(table)\n                per_run.append(dict(surface_property=struct.unpack_from('<H',trace,68)[0],case=case")
block = replace_once(block, "runs.append(dict(architecture=arch", "runs.append(dict(material_profile=material['name'],architecture=arch")
block = replace_once(block, "if reference is None:reference=raw;placements=per_run", "if reference is None:reference=raw;placements.extend(dict(material_profile=material['name'],**row) for row in per_run)")
block = replace_once(block, "raw=output.read_bytes();at=0;per_run=[]", "raw=output.read_bytes();at=0;per_run=[]\n            prior_run=next(x for x in placement_prior['runs'] if x['architecture']==arch and x['repeat']==repeat)\n            old_raw=Path(prior_run['output']).read_bytes();assert len(raw)==len(old_raw)\n            old_normalized=bytearray(raw)")
block = replace_once(block, "expected=references['physics'][case*92:(case+1)*92];", "old_normalized[at-92+68:at-92+70]=old_raw[at-92+68:at-92+70]\n                expected=references['physics'][case*92:(case+1)*92];")
block = replace_once(block, "assert at==len(raw)", "assert at==len(raw) and bytes(old_normalized)==old_raw, 'placement setters or geometry changed'")
verifier = verifier[:start] + "    for material in materials['profiles']:\n        reference=None\n        env.update(SFM64_WORLD_MATERIAL_INPUT=material['owned_input'],SFM64_NATIVE_WORLD_MATERIAL_TABLE=material['native_table'])\n" + ''.join('    '+line+'\n' for line in block.splitlines()) + verifier[end:]
verifier = verifier.replace("status='VERIFIED BOUNDED LIVE SPAWN PLACEMENT COMPOSITION'", "status='VERIFIED REAL MATERIAL LIVE SPAWN PLACEMENT COMPOSITION'")
verifier = verifier.replace('live_child_queries=32,child_geometry_evaluations=64', "material_receipt=str(material_receipt),material_receipt_sha256=MATERIAL_RECEIPT_SHA,material_profiles=2,live_child_queries=64,child_geometry_evaluations=128")
verifier = verifier.replace("live_queries=32", "live_queries=64")
verifier = replace_once(verifier, "    result=dict(status=", "    for name in ['tier0.dll','vphysics.dll']:\n        assert sha(libs/name)==prior['original_sha256'][str(GAME/'bin'/name)]\n    artifact_sha256={str(p.relative_to(run)):sha(p) for p in run.rglob('*') if p.is_file()}\n    result=dict(artifact_sha256=artifact_sha256,status=")
verifier = verifier.replace("Native prop surfaces use pinned prior parser IDs; owned resolver reads configured loose files.", "Native prop surfaces use pinned prior parser IDs; owned resolver reads configured loose files. World collision properties use authenticated prior original file/parameter/surface-policy output and separately owned field inputs; these material stages were not rerun here. No full native material startup claim.")
receipt=Path('D:/SFM64-development-tests/20261128-real-material-trace-wiring/combined-trace/verify-ts4ewkw5/results.json')
import hashlib
verifier=verifier.replace("GAME=Path(", "MATERIAL_RECEIPT_SHA="+repr(hashlib.sha256(receipt.read_bytes()).hexdigest())+"\nGAME=Path(",1)
(ROOT/'verify_real_material_spawn_placement.py').write_text(verifier, encoding='utf-8')
