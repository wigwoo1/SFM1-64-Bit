"""Prepared world + registered actual BSP hulls + native spatial/outer trace."""
import argparse,hashlib,json,os,re,shutil,struct,subprocess,tempfile
from collections import Counter
from pathlib import Path
from pe_image import Image
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
SPATIAL=TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/results.json'
CLIP=TEST/'20261128-registered-static-prop-hull-clip/verify-t76dgu9n/results.json'
SCOPE=ROOT.parent/'outputs/studio-vcollide-read-20261016/verification-gr1jjsch/results.json'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PERM_SHA='35e914e111dddaa8e76930d29c4c2f46156130b7f2d00ff7734274cb947adbe6'
RAY_SHA='264b7c180bcf0d5c49a920eab837a6026b6de260a40ae73863893a5c89a0325f'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(p.read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text(encoding='utf-8-sig')
        for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/name)
    for n in ['verify_world_hull_actual_material_trace.py','verify_world_hull_effective_materials.py','probe_world_hull_actual_material_trace.cpp','world_hull_actual_material_bindings_fixture.h','world_hull_actual_material_x86_fixture.h','world_hull_actual_material_x64_fixture.h','world_hull_actual_material_geometry_fixture.h','build_world_hull_actual_material_trace.cmd','x64_fsin_cos.asm','pe_image.py','derive_world_hull_effective_materials.py','derive_verify_world_hull_effective_materials.py','derive_registered_hull_resolved_surfaces.py','derive_verify_world_hull_effective_materials.py']:visit(ROOT/n)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2)+'\n')
    refs={str(p):sha(p) for p in [SPATIAL,CLIP,SCOPE]};spatial,clip,scope=map(load,[SPATIAL,CLIP,SCOPE]);guards={}
    for receipt in [spatial,clip]:
        for n,h in receipt['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
        for b in receipt['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    originals=spatial['original_sha256'];assert all(sha(p)==h for p,h in originals.items())
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    extraction=TEST/'20261128-registered-hull-trace-services/verify-xpac2_eq/results.json'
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
    libs=run/'libraries';libs.mkdir()
    for lib in scope['libraries']:
        if Path(lib['source']).name.lower() not in ['tier0.dll','vphysics.dll']:continue
        assert sha(lib['source'])==lib['sha256'];shutil.copyfile(lib['source'],libs/Path(lib['source']).name)
    manifest=SPATIAL.parent/'models.local.txt';expected=[]
    for m in scope['records']:expected.extend([m['model'],m['mdl'],m['phy'] or '-',str(1 if m['phy'] else 2)])
    assert manifest.read_text()=='\n'.join(expected)+'\n'
    engine=GAME/'bin/engine.dll';image=Image(engine);raw=engine.read_bytes();at=image.offset(0x104129b0);permutation=run/'private-permutation.local.bin';permutation.write_bytes(raw[at:at+1024]);assert sha(permutation)==PERM_SHA
    tableReceipt=ROOT.parent/'outputs/world-surface-table-20261017/verification-pa0f0say/results.json'
    assert sha(tableReceipt)=='96ab87ece51676504d50165b1c780d1b83b6393ad42249d3016edac38e36dcc2'
    tableEvidence=load(tableReceipt);refs[str(tableReceipt)]=sha(tableReceipt)
    for n in ['source_bsp_collision_surface_table_candidate.h','source_surface_name_table_candidate.h']:
        p=ROOT/n;assert sha(p)==tableEvidence['sources'][str(p)];guards[str(p)]=sha(p)
    cases=[]
    actualReceipt=Path(r"D:\SFM64-development-tests\20261128-real-material-trace-wiring\material-source\verify-3nma9njl\results.json")
    assert sha(actualReceipt)=="5848b936e6846d36b55a2613ec03284d9dc95dbd5f66a515f816a6d3a4122bab"
    actualEvidence=load(actualReceipt);actualRuns=actualEvidence['runs']
    for profileName in ['dx100-hdr','dx100-ldr']:
        item=next(x for x in [{'name': 'dx100-hdr', 'original_fields_sha256': '91799354cc399b2f85e636875ad21cf5a5346c0ef65705041b78d99260377a73', 'owned_fields_sha256': '91799354cc399b2f85e636875ad21cf5a5346c0ef65705041b78d99260377a73', 'input_sha256': 'f20185c19433a67e6a185a0e3b67cfdef708d380498342bf40ad47c1d536dc59', 'owned_input_sha256': 'f20185c19433a67e6a185a0e3b67cfdef708d380498342bf40ad47c1d536dc59', 'native_table': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\combined-trace\\verify-ts4ewkw5\\dx100-hdr-fresh-native-world-table.local.bin', 'native_table_sha256': '05b11b715fed2c0ddffaca572aa2df84bb765d602df9609b1862f2a76a461182', 'policy_log': 'native material requests=130 findvars=173 stringgets=80\nPASS surface table materials=87 texinfo=2478 displacements=43\n', 'material_count': 87, 'control_rows_parsed_discarded': 3, 'owned_input': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\combined-trace\\verify-ts4ewkw5\\dx100-hdr-owned-world-input.local.bin', 'original_fields_path': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\material-source\\verify-3nma9njl\\dx100-hdr-1\\native-parameters.local.bin.collision-fields', 'owned_fields_path': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\material-source\\verify-3nma9njl\\dx100-hdr-1\\owned-parameters.local.bin.collision-fields'}, {'name': 'dx100-ldr', 'original_fields_sha256': '91799354cc399b2f85e636875ad21cf5a5346c0ef65705041b78d99260377a73', 'owned_fields_sha256': '91799354cc399b2f85e636875ad21cf5a5346c0ef65705041b78d99260377a73', 'input_sha256': 'f20185c19433a67e6a185a0e3b67cfdef708d380498342bf40ad47c1d536dc59', 'owned_input_sha256': 'f20185c19433a67e6a185a0e3b67cfdef708d380498342bf40ad47c1d536dc59', 'native_table': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\combined-trace\\verify-ts4ewkw5\\dx100-ldr-fresh-native-world-table.local.bin', 'native_table_sha256': '05b11b715fed2c0ddffaca572aa2df84bb765d602df9609b1862f2a76a461182', 'policy_log': 'native material requests=130 findvars=173 stringgets=80\nPASS surface table materials=87 texinfo=2478 displacements=43\n', 'material_count': 87, 'control_rows_parsed_discarded': 3, 'owned_input': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\combined-trace\\verify-ts4ewkw5\\dx100-ldr-owned-world-input.local.bin', 'original_fields_path': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\material-source\\verify-3nma9njl\\dx100-ldr-1\\native-parameters.local.bin.collision-fields', 'owned_fields_path': 'D:\\SFM64-development-tests\\20261128-real-material-trace-wiring\\material-source\\verify-3nma9njl\\dx100-ldr-1\\owned-parameters.local.bin.collision-fields'}] if x['name']==profileName)
        case=run/profileName;case.mkdir()
        input=case/'owned-world-material-input.local.bin';expected=case/'fresh-native-world-table.local.bin'
        shutil.copyfile(item['owned_input'],input);shutil.copyfile(item['native_table'],expected)
        guards[str(input)]=sha(input);guards[str(expected)]=sha(expected)
        guards[item['original_fields_path']]=item['original_fields_sha256'];guards[item['owned_fields_path']]=item['owned_fields_sha256']
        cases.append(dict(name=profileName,input=input,expected=expected))
    assert len(cases)==2
    numericPrior=TEST/'20261128-registered-hull-resolved-surfaces/verify-_mdsghzo/results.json'
    assert sha(numericPrior)=='c6f243e103e30a8c481c854672a17434fc35eec08690d2b4ee615862e757ddb3';refs[str(numericPrior)]=sha(numericPrior)
    numericReferences={}
    for profile in [0,1]:
        record=next(r for r in load(numericPrior)['runs'] if r['profile']==profile and r['architecture']=='x86' and r['repeat']==1)
        source=Path(record['output']+'.native-physics');assert sha(source)==record['streams']['physics'];guards[str(source)]=sha(source);numericReferences[profile]=source.read_bytes()
    p=subprocess.run(['cmd','/c',str(ROOT/'build_world_hull_actual_material_trace.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        text=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',text,re.I),text
        exe=run/('world_hull_actual_material_trace_'+arch+'.exe');raw=exe.read_bytes();at=struct.unpack_from('<I',raw,60)[0];assert raw[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',raw,at+4)[0]==machine and struct.unpack_from('<H',raw,at+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    totals=Counter();runs=[]
    for materialCase in cases:
        for profile in [0,1]:
            reference=None
            for arch in ['x86','x64']:
                for repeat in [1,2]:
                    output=run/f"{materialCase['name']}-profile{profile}-{arch}-{repeat}.bin";env=os.environ.copy();env.update(SFM64_SCENE_MANIFEST=str(manifest),SFM64_STATIC_LIBRARY=str(libs),SFM64_MIXED_ENTITY_PROFILE=str(profile),SFM64_SURFACE_MOUNTS=str(mounts),SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile),SFM64_WORLD_MATERIAL_INPUT=str(materialCase["input"]),SFM64_NATIVE_WORLD_MATERIAL_TABLE=str(materialCase["expected"]))
                    p=subprocess.run([builds[arch]['executable'],str(engine) if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(permutation),str(output)],capture_output=True,text=True,env=env,timeout=300)
                    Path(str(output)+'.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout,p.stderr,str(output))
                    if arch=='x64':assert Path(str(output)+'.resolved-model-surfaces').read_bytes()==b''.join(nativeModelRows[:79]),'resolved model/bone cache mismatch'
                    for face in [0,1]:assert Path(str(output)+'.world-table-'+str(face)).read_bytes()==materialCase['expected'].read_bytes(),('world table policy mismatch',materialCase['name'],arch,face)
                    counts=json.loads(p.stdout);assert counts['cases']==9632 and counts['finish_cases']==36
                    assert sha(str(output)+'.rays')==RAY_SHA
                    streams={suffix:Path(str(output)+'.owned-'+suffix).read_bytes() for suffix in ['physics','events','enumerated-rays','leaves','registration']}
                    if arch=='x86':
                        for suffix,value in streams.items():assert Path(str(output)+'.native-'+suffix).read_bytes()==value,('native/owned full stream',suffix,str(output))
                        if reference is None:reference=streams
                    assert streams==reference,('cross-architecture full streams',profile,arch,repeat)
                    assert len(streams['physics'])==9632*92 and len(streams['enumerated-rays'])==9632*80 and len(streams['registration'])==145*64 and len(streams['leaves'])>0 and len(streams['leaves'])%212==0
                    old=numericReferences[profile];new=streams['physics']
                    for at in range(0,len(new),92):assert new[at:at+68]==old[at:at+68] and new[at+70:at+92]==old[at+70:at+92],('unrelated geometry changed',at//92) and len(streams['registration'])==145*64
                    runs.append(dict(scenario=materialCase["name"],profile=profile,trace_mode=(3 if profile==1 else 0),architecture=arch,repeat=repeat,output=str(output),streams={key:hashlib.sha256(value).hexdigest() for key,value in streams.items()}))
                    print('PASS profile='+str(profile)+' '+arch+' repeat='+str(repeat),flush=True)
            traces=reference['physics'];leaves=reference['leaves'];assert len(leaves)%212==0
            for at in range(0,len(traces),92):
                trace=traces[at:at+92];entity=struct.unpack_from('<Q',trace,80)[0];box=struct.unpack_from('<I',trace,88)[0];totals['queries']+=1;totals['prop_winners']+=bool(box);totals['world_winners']+=bool(entity and not box);totals['misses']+=not entity;totals['startsolid']+=bool(trace[55]);totals['allsolid']+=bool(trace[54]);
            for at in range(0,len(leaves),212):
                row=leaves[at:at+212];case,id=struct.unpack_from('<2I',row);assert case<9632 and 1<=id<=485
                trace=row[116:208];dispatch=struct.unpack_from('<I',row,208)[0];totals['prop_clips']+=1;totals['physics_dispatches']+=dispatch;totals['leaf_hits']+=bool(struct.unpack_from('<f',trace,44)[0]<1 or trace[54] or trace[55])
                if struct.unpack_from('<f',trace,44)[0]<1 or trace[54] or trace[55]:assert struct.unpack_from('<I',trace,88)[0]==id
            events=reference['events'];at=0;event_counts=Counter()
            for _ in range(9632):
                n=struct.unpack_from('<I',events,at)[0];at+=4
                for i in range(n):kind,id=struct.unpack_from('<2I',events,at);at+=8;assert 1<=id<=485;event_counts[kind]+=1
            assert at==len(events) and event_counts[1]>0 and event_counts[3]>0
            if profile==1:assert event_counts[4]>0
            else:assert event_counts[4]==0
            totals['predicate_calls']+=event_counts[4]
    assert totals['prop_winners']>0 and totals['world_winners']>0 and totals['misses']>0 and totals['leaf_hits']>0
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in refs.items()) and all(sha(p)==h for p,h in originals.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for lib in scope['libraries']:
        if (libs/Path(lib['source']).name).exists():assert sha(libs/Path(lib['source']).name)==lib['sha256']
    assert all(sha(p)==h for p,h in surfaceOriginals.items())
    result=dict(surface_reference=str(nativeSurface),surface_reference_sha256=sha(nativeSurface),native_surface_properties=nativeProperties[:79],surface_originals_unchanged=len(surfaceOriginals),status='VERIFIED EFFECTIVE WORLD MATERIAL TABLE AND COMBINED HULL TRACES',coverage=dict(totals),scenarios=2,profiles=2,trace_profiles=[0,3],repeats_per_architecture=2,builds=builds,runs=runs,source_sha256=frozen,guards=guards,accepted_receipts=refs,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Actual benchmark poses and retained one-solid hull assets, fixed insertion native partition, mode0/3 axis-aligned swept nonray hulls.','Original native world/outer/studio/PHY and spatial routines execute unchanged with explicit imports/cache/work-pool/material services.','Fresh original initialized collision strings feed the original RX surface-policy probe; owned initialized strings independently feed the owned table. The policy probe uses accepted RX fragments with appended returns and explicit IMaterial services; it is not full native material-system startup. The fresh native policy output is compared with the independent owned table. Completed model cache states and world identity remain fixtures; prop surface IDs come from checked configured scripts and MDL names. Native prop surface IDs are supplied from pinned prior original datacache/parser results. Whole engine startup/resource discovery is not executed.','Dynamic geometry, live archive/cache policy, effective material file/shader/archive resolution, live resource binding and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),coverage=dict(totals))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
