from pathlib import Path
root=Path(__file__).resolve().parent
text=(root/'verify_world_engine_registered_hull.py').read_text()
text=text.replace('verify_world_engine_registered_hull.py','verify_registered_hull_resolved_surfaces.py').replace('probe_world_engine_registered_hull.cpp','probe_registered_hull_resolved_surfaces.cpp').replace('build_world_engine_registered_hull.cmd','build_registered_hull_resolved_surfaces.cmd').replace('world_engine_registered_hull_'+"'+arch+'",'registered_hull_resolved_surfaces_'+"'+arch+'")
text=text.replace("'x64_fsin_cos.asm','pe_image.py'", "'x64_fsin_cos.asm','pe_image.py','derive_registered_hull_resolved_surfaces.py','derive_verify_registered_hull_resolved_surfaces.py'")
needle="    libs=run/'libraries';libs.mkdir()"
setup='''    extraction=TEST/'20261128-registered-hull-trace-services/verify-xpac2_eq/results.json'
    assert sha(extraction)=='5d59d2eb77a9ea3d89869434ac1a677de67b101257339a2d84eb2ff46e4056cc'
    refs[str(extraction)]=sha(extraction)
    for n,h in load(extraction)['source_sha256'].items():
        assert sha(ROOT/n)==h,n
        guards[str(ROOT/n)]=h
    surface=ROOT.parent/'outputs/studio-surface-properties-20261016/verification-gcz0eqku/results.json'
    surfaceReceipt=load(surface);refs[str(surface)]=sha(surface)
    # User intentionally changed gameinfo.txt and ifm.dll earlier. This test
    # uses explicit mounts and never loads ifm or restores either file.
    intentionalConfig={p:sha(p) for p in surfaceReceipt['original_hashes'] if Path(p).name.lower() in ('gameinfo.txt','ifm.dll')}
    surfaceOriginals={p:h for p,h in surfaceReceipt['original_hashes'].items() if p not in intentionalConfig}
    for p,h in surfaceOriginals.items():assert sha(p)==h,p
    guards.update(intentionalConfig)
    record=next(r for r in surfaceReceipt['records'] if r['name']=='configured-manifest')
    fixture=Path(record['path'])/'fixture.bin'
    assert sha(fixture)==record['input_sha256']
    nativeSurface=Path(record['path'])/'native.bin'
    # Locate the unchanged original reference output by its authenticated hash.
    candidates=[p for p in Path(record['path']).iterdir() if p.is_file() and sha(p)==record['result_sha256']]
    assert candidates,'pinned original surface output unavailable'
    nativeSurface=candidates[0];raw=nativeSurface.read_bytes()
    n=struct.unpack_from('<I',raw)[0];at=4+n*4+4;q=struct.unpack_from('<I',raw,at)[0];at+=4+q*4
    count=struct.unpack_from('<I',raw,at)[0];at+=4;nativeProperties=[];nativeModelRows=[]
    for _ in range(count):
        begin=at
        index,bones=struct.unpack_from('<iI',raw,at);at+=8+bones*4;nativeProperties.append(index&65535)
        nativeModelRows.append(raw[begin:at])
    assert at==len(raw) and count==81
    nativePropertyFile=run/'native-surface-properties.local.bin'
    nativePropertyFile.write_bytes(struct.pack('<79H',*nativeProperties[:79]))
    guards[str(nativeSurface)]=record['result_sha256'];guards[str(fixture)]=record['input_sha256']
    oldMounts=ROOT.parent/'outputs/static-prop-point-spatial-20261016/verification-lt9fea6j/mounts.txt'
    mounts=run/'mounts.local.txt';shutil.copyfile(oldMounts,mounts);guards[str(oldMounts)]=sha(oldMounts)
'''
assert needle in text
text=text.replace(needle,setup+needle,1)
text=text.replace('SFM64_MIXED_ENTITY_PROFILE=str(profile))','SFM64_MIXED_ENTITY_PROFILE=str(profile),SFM64_SURFACE_MOUNTS=str(mounts),SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile))')
text=text.replace("                counts=json.loads(p.stdout);", "                if arch=='x64':assert Path(str(output)+'.resolved-model-surfaces').read_bytes()==b''.join(nativeModelRows[:79]),'resolved model/bone cache mismatch'\n                counts=json.loads(p.stdout);")
text=text.replace("    result=dict(status=", "    assert all(sha(p)==h for p,h in surfaceOriginals.items())\n    result=dict(surface_reference=str(nativeSurface),surface_reference_sha256=sha(nativeSurface),native_surface_properties=nativeProperties[:79],surface_originals_unchanged=len(surfaceOriginals),status=",1)
text=text.replace('VERIFIED PREPARED WORLD WITH REGISTERED HULLS AND NATIVE PARTITION','VERIFIED REGISTERED HULL TRACE WITH CONFIGURED SURFACE NAMES')
text=text.replace('Completed model cache states and distinguishing surface/world bindings are fixtures; whole original engine startup/resource discovery is not executed.', 'Completed model cache states and world/brush bindings are fixtures; prop surface IDs come from checked configured scripts and MDL names. Native prop surface IDs are supplied from pinned prior original datacache/parser results. Whole engine startup/resource discovery is not executed.')
text=text.replace('production material binding, spawn and editor acceptance remain incomplete.', 'archive/live resource binding, spawn and editor acceptance remain incomplete.')
(root/'verify_registered_hull_resolved_surfaces.py').write_text(text)
