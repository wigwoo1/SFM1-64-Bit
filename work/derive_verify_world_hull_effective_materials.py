from pathlib import Path
root=Path(__file__).resolve().parent
text=(root/'verify_registered_hull_resolved_surfaces.py').read_text()
text=text.replace('verify_registered_hull_resolved_surfaces.py','verify_world_hull_effective_materials.py').replace('probe_registered_hull_resolved_surfaces.cpp','probe_world_hull_effective_materials.cpp').replace('build_registered_hull_resolved_surfaces.cmd','build_world_hull_effective_materials.cmd').replace('registered_hull_resolved_surfaces_'+"'+arch+'",'world_hull_effective_materials_'+"'+arch+'")
text=text.replace("'pe_image.py',", "'pe_image.py','derive_world_hull_effective_materials.py','derive_verify_world_hull_effective_materials.py',")
needle="    p=subprocess.run(['cmd','/c',str(ROOT/'build_world_hull_effective_materials.cmd')"
setup='''    tableReceipt=ROOT.parent/'outputs/world-surface-table-20261017/verification-pa0f0say/results.json'
    assert sha(tableReceipt)=='96ab87ece51676504d50165b1c780d1b83b6393ad42249d3016edac38e36dcc2'
    tableEvidence=load(tableReceipt);refs[str(tableReceipt)]=sha(tableReceipt)
    for n in ['source_bsp_collision_surface_table_candidate.h','source_surface_name_table_candidate.h']:
        p=ROOT/n;assert sha(p)==tableEvidence['sources'][str(p)];guards[str(p)]=sha(p)
    cases=[]
    for record in tableEvidence['scenarios']:
        if not record['name'].startswith('mixed-'):continue
        case=run/record['name'];case.mkdir();old=Path(record['path']);source=old/'input.bin';native=old/'native.bin';owned=old/'owned.bin'
        assert sha(source)==record['fixture_sha256'] and sha(native)==record['output_sha256'] and native.read_bytes()==owned.read_bytes()
        guards[str(source)]=sha(source);guards[str(native)]=sha(native);guards[str(owned)]=sha(owned)
        input=case/'effective-materials.local.bin';expected=case/'native-world-table.local.bin';shutil.copyfile(source,input);shutil.copyfile(native,expected)
        cases.append(dict(name=record['name'],input=input,expected=expected))
    assert len(cases)==8
    numericPrior=TEST/'20261128-registered-hull-resolved-surfaces/verify-_mdsghzo/results.json'
    assert sha(numericPrior)=='c6f243e103e30a8c481c854672a17434fc35eec08690d2b4ee615862e757ddb3';refs[str(numericPrior)]=sha(numericPrior)
    numericReferences={}
    for profile in [0,1]:
        record=next(r for r in load(numericPrior)['runs'] if r['profile']==profile and r['architecture']=='x86' and r['repeat']==1)
        source=Path(record['output']+'.native-physics');assert sha(source)==record['streams']['physics'];guards[str(source)]=sha(source);numericReferences[profile]=source.read_bytes()
'''
assert needle in text;text=text.replace(needle,setup+needle,1)
begin=text.index('    for profile in [0,1]:',text.index('    totals=Counter();runs=[]'))
end=text.index("    assert totals['prop_winners']",begin)
body=text[begin:end]
body=body.replace("output=run/f'profile{profile}-{arch}-{repeat}.bin'", "output=run/f\"{materialCase['name']}-profile{profile}-{arch}-{repeat}.bin\"")
body=body.replace('SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile))', 'SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile),SFM64_WORLD_MATERIAL_INPUT=str(materialCase["input"]),SFM64_NATIVE_WORLD_MATERIAL_TABLE=str(materialCase["expected"]))')
body=body.replace('                counts=json.loads(p.stdout);', '''                for face in [0,1]:assert Path(str(output)+'.world-table-'+str(face)).read_bytes()==materialCase['expected'].read_bytes(),('world table policy mismatch',materialCase['name'],arch,face)
                counts=json.loads(p.stdout);''')
body=body.replace('runs.append(dict(profile=profile,', 'runs.append(dict(scenario=materialCase["name"],profile=profile,')
body=body.replace("assert len(streams['physics'])==9632*92", "assert len(streams['physics'])==9632*92\n                old=numericReferences[profile];new=streams['physics']\n                for at in range(0,len(new),92):assert new[at:at+68]==old[at:at+68] and new[at+70:at+92]==old[at+70:at+92],('unrelated geometry changed',at//92)")
text=text[:begin]+"    for materialCase in cases:\n"+''.join('    '+line+'\n' for line in body.splitlines())+text[end:]
text=text.replace('VERIFIED REGISTERED HULL TRACE WITH CONFIGURED SURFACE NAMES','VERIFIED EFFECTIVE WORLD MATERIAL TABLE AND COMBINED HULL TRACES')
text=text.replace('profiles=2,repeats_per_architecture=2', 'scenarios=8,profiles=2,repeats_per_architecture=2')
text=text.replace('Completed model cache states and world/brush bindings are fixtures; prop surface IDs come from checked configured scripts and MDL names.', 'Effective world material parameters are supplied controlled inputs; owned table composition replaces fixed numeric brush/displacement properties. Native geometry uses pinned earlier original surface policy output. Completed model cache states and world identity remain fixtures; prop surface IDs come from checked configured scripts and MDL names.')
text=text.replace('archive/live resource binding, spawn and editor acceptance remain incomplete.', 'effective material file/shader/archive resolution, live resource binding and editor acceptance remain incomplete.')
(root/'verify_world_hull_effective_materials.py').write_text(text)
