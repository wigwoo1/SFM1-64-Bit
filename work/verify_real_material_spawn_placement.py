"""Real file-derived surface properties in live original/owned spawn placement."""
import argparse, ast, hashlib, json, os, re, shutil, struct, subprocess, tempfile
from pathlib import Path

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261128-measured-spawn-hull-contacts/verify-n50vd9lp/results.json'
PRIOR_SHA='ca22ad25349b4efb441d35312fa9029d828cc678b0467852254f0b92ac38a677'
MATERIAL_RECEIPT_SHA='d04aa54c9442280de3ec075a1777ffdc7ba71528d1cfdd4a0f1a285f1694d962'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(Path(p).read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p)
        for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(encoding='utf-8-sig'),re.M):visit(p.parent/name)
    for n in ['verify_real_material_spawn_placement.py','derive_real_material_spawn_placement.py','probe_real_material_spawn_collision_child.cpp','build_real_material_spawn_placement.cmd','verify_live_spawn_placement_composition.py','derive_live_spawn_placement_composition.py','probe_live_spawn_collision_child.cpp','probe_live_spawn_placement_composition.cpp','build_live_spawn_placement_composition.cmd','x64_fsin_cos.asm']:visit(ROOT/n)
    return files
def event_rows(raw):
    at=0;rows=[]
    while at<len(raw):
        begin=at;n=struct.unpack_from('<I',raw,at)[0];at+=4+n*8;assert at<=len(raw);rows.append(raw[begin:at])
    return rows
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(exist_ok=True,parents=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)==PRIOR_SHA;prior=load(PRIOR);guards={str(PRIOR):PRIOR_SHA}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for p,h in prior['original_sha256'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT.parent/p)==h,p
    original=next(r for r in prior['runs'] if r['architecture']=='x86' and r['repeat']==1)
    base=Path(original['output']);references={}
    for k,h in original['streams'].items():
        p=Path(str(base)+'.native-'+k);assert sha(p)==h;guards[str(p)]=h;references[k]=p.read_bytes()
    rays=Path(str(base)+'.rays');assert sha(rays)==prior['ray_sha256'];guards[str(rays)]=prior['ray_sha256']
    events=event_rows(references['events']);assert len(events)==8
    query=PRIOR.parent/'spawn-queries.local.bin';assert sha(query)==prior['query_sha256'];guards[str(query)]=prior['query_sha256']
    perm=PRIOR.parent/'private-permutation.local.bin';assert sha(perm)=='35e914e111dddaa8e76930d29c4c2f46156130b7f2d00ff7734274cb947adbe6';guards[str(perm)]=sha(perm)
    mounts=PRIOR.parent/'mounts.local.txt';guards[str(mounts)]=sha(mounts)
    nativeProps=run/'native-surface-properties.local.bin';nativeProps.write_bytes(struct.pack('<79H',*prior['native_surface_properties']))
    libs=run/'libraries';libs.mkdir()
    for name in ['tier0.dll','vphysics.dll']:
        source=GAME/'bin'/name;assert sha(source)==prior['original_sha256'][str(source)];shutil.copyfile(source,libs/name)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_real_material_spawn_placement.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build-wrapper.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for name in ['x86','x64','placement-x86','placement-x64','asm']:
        log=(run/(name+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        for name in ['placement','live_spawn_collision_child']:
            exe=run/(name+'_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
            assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
            builds[name+'_'+arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    material_receipt=TEST/'20261128-real-material-trace-wiring/combined-trace/verify-ts4ewkw5/results.json'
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
    env=os.environ.copy();env.update(SFM64_SCENE_MANIFEST=str(TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/models.local.txt'),SFM64_SURFACE_MOUNTS=str(mounts),SFM64_NATIVE_SURFACE_PROPERTIES=str(nativeProps),SFM64_STATIC_LIBRARY=str(libs),SFM64_MIXED_ENTITY_PROFILE='0')
    runs=[];reference=None;placements=[]
    for material in materials['profiles']:
        reference=None
        env.update(SFM64_WORLD_MATERIAL_INPUT=material['owned_input'],SFM64_NATIVE_WORLD_MATERIAL_TABLE=material['native_table'])
        for arch in ['x86','x64']:
            for repeat in [1,2]:
                output=run/f"{material['name']}-{arch}-{repeat}.bin";exe=builds['placement_'+arch]['executable'];child=builds['live_spawn_collision_child_'+arch]['executable']
                proc=subprocess.run([exe,str(GAME/'tf/bin/server.dll') if arch=='x86' else '-',str(query),child,str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(perm),str(output)],env=env,capture_output=True,text=True,timeout=240)
                Path(str(output)+'.local.log').write_text(proc.stdout+proc.stderr);assert proc.returncode==0,(arch,repeat,proc.returncode,proc.stdout,proc.stderr)
                # Child stdout also appears here, followed by the placement summary.
                rows=[json.loads(line) for line in proc.stdout.splitlines() if line.startswith('{')];assert rows[-1]==dict(cases=8,passed=True)
                raw=output.read_bytes();at=0;per_run=[]
                prior_run=next(x for x in placement_prior['runs'] if x['architecture']==arch and x['repeat']==repeat)
                old_raw=Path(prior_run['output']).read_bytes();assert len(raw)==len(old_raw)
                old_normalized=bytearray(raw)
                for case in range(8):
                    face=case//4;ordinal=case%4;trace=raw[at:at+92];at+=92
                    old_normalized[at-92+68:at-92+70]=old_raw[at-92+68:at-92+70]
                    expected=references['physics'][case*92:(case+1)*92];assert same_geometry(trace,expected),('placement geometry differs',arch,repeat,case)
                    vectors=struct.unpack_from('<15f',raw,at);at+=60
                    endpoint=struct.unpack_from('<3f',trace,12);assert vectors[:3]==(*endpoint[:2],struct.unpack('<f',struct.pack('<f',endpoint[2]+1))[0])
                    assert vectors[3:]==(0.,)*12
                    n=struct.unpack_from('<I',raw,at)[0];at+=4;sequence=struct.unpack_from('<'+'I'*n,raw,at);at+=n*4
                    flags=ordinal;wanted=[1,2,2,3,4,5,6]+([7] if flags&1 else [])+([8] if flags&2 else [])+[9];assert list(sequence)==wanted
                    childBase=Path(str(output)+f'.request-{case}.bin')
                    assert Path(str(output)+f'.request-{case}.input').read_bytes()==query.read_bytes()[ordinal*48:(ordinal+1)*48]
                    for kind,stride in [('physics',92),('enumerated-rays',80)]:
                        expected=b''.join(references[kind][(h*4+ordinal)*stride:(h*4+ordinal+1)*stride] for h in range(2))
                        actual=Path(str(childBase)+'.owned-'+kind).read_bytes();assert (all(same_geometry(actual[i:i+92],expected[i:i+92]) for i in range(0,len(actual),92)) and len(actual)==len(expected)) if kind=='physics' else actual==expected,(kind,case)
                        if arch=='x86':
                            nativeRaw=Path(str(childBase)+'.native-'+kind).read_bytes()
                            if kind=='physics':assert nativeRaw==actual
                            else:
                                caller=Path(str(output)+f'.request-{case}.caller-ray').read_bytes();assert len(caller)==80
                                normalized=bytearray(nativeRaw)
                                # Full native Ray_t storage is forwarded intact.
                                # Padding is undefined, so only the semantic wire
                                # representation normalizes it for x64 comparison.
                                for h in range(2):
                                    for i in range(80):
                                        if (i<64 and i%16>=12) or i>=70:
                                            assert nativeRaw[h*80+i]==caller[i],('caller padding changed',case,h,i)
                                            normalized[h*80+i]=0
                                assert bytes(normalized)==actual
                    assert Path(str(childBase)+'.owned-events').read_bytes()==events[ordinal]+events[4+ordinal]
                    assert Path(str(childBase)+'.owned-leaves').read_bytes()==b''
                    assert Path(str(childBase)+'.owned-registration').read_bytes()==references['registration']
                    assert Path(str(childBase)+'.rays').read_bytes()==b''.join(rays.read_bytes()[(h*4+ordinal)*80:(h*4+ordinal+1)*80] for h in range(2))
                    
                    for hdr in (0,1):
                        table=Path(str(childBase)+'.world-table-'+str(hdr));assert sha(table)==material['native_table_sha256'];guards[str(table)]=sha(table)
                    per_run.append(dict(surface_property=struct.unpack_from('<H',trace,68)[0],case=case,face=face,map_entity=prior['spawns'][ordinal]['ordinal'],trace_sha256=hashlib.sha256(trace).hexdigest(),position=list(vectors[:3]),events=list(sequence)))
                assert at==len(raw) and bytes(old_normalized)==old_raw, 'placement setters or geometry changed'
                if reference is None:reference=raw;placements.extend(dict(material_profile=material['name'],**row) for row in per_run)
                else:assert raw==reference,('architecture/repeat placement mismatch',arch,repeat)
                runs.append(dict(material_profile=material['name'],architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),live_queries=8))
                print('PASS live placement '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items())
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for name in ['tier0.dll','vphysics.dll']:
        assert sha(libs/name)==prior['original_sha256'][str(GAME/'bin'/name)]
    artifact_sha256={str(p.relative_to(run)):sha(p) for p in run.rglob('*') if p.is_file()}
    result=dict(artifact_sha256=artifact_sha256,status='VERIFIED REAL MATERIAL LIVE SPAWN PLACEMENT COMPOSITION',reference_receipt=dict(path=str(PRIOR),sha256=PRIOR_SHA),cases_per_run=8,repeats_per_architecture=2,material_receipt=str(material_receipt),material_receipt_sha256=MATERIAL_RECEIPT_SHA,material_profiles=2,live_child_queries=64,child_geometry_evaluations=128,placements=placements,builds=builds,runs=runs,source_sha256=frozen,guards=guards,original_sha256=prior['original_sha256'],editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Original server placement, hull constructor, simple-filter constructor and trace wrapper execute intact; engine interface forwards each current request to an isolated original collision child. Debug drawing disabled by explicit cvar service.','Owned placement and all owned collision child code execute as x64; fresh geometry is computed for each request, never supplied stored endpoints. This child boundary is test-only, not editor architecture.','All four selected spawn inputs supplied; live team/spawn eligibility and dynamic actors are not established. Static mode0 bypasses prop predicates; dynamic filter/group semantics are not claimed.','Original setters are observed requests; dirty/parent transforms, real physics/network startup and editor acceptance remain incomplete.','Completed hull cache and prepared-world services remain explicit fixtures. Native prop surfaces use pinned prior parser IDs; owned resolver reads configured loose files. World collision properties use authenticated prior original file/parameter/surface-policy output and separately owned field inputs; these material stages were not rerun here. No full native material startup claim.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),live_queries=64)))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
