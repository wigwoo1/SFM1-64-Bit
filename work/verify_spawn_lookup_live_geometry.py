"""Actual lookup and spawn policies with fresh original/owned static geometry."""
import argparse,hashlib,json,os,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from derive_spawn_lookup_live_fixtures import lookup_fixture,geometry_fixture
from verify_selection_live_geometry import normalized_ray

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIORS={
 '20261128-spawn-lookup-eligibility/verify-4ekkifnd/results.json':'c775bb10e3c223fcbae40a20872b15a0007b6980d330769083cf6becadde4a91',
 '20261128-selection-live-geometry-metadata-fixed/verify-baym2_om/results.json':'8114d2efff7cc6ffcb3c518e34fb2579ced8bce183e15b97187e9567838af2ed',
}
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(Path(p).read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',text,re.M):
                if (ROOT/(name+'.py')).is_file():visit(ROOT/(name+'.py'))
    for n in ('verify_spawn_lookup_live_geometry.py','probe_spawn_lookup_live_geometry.cpp','probe_selection_geometry_child.cpp','build_spawn_lookup_live_geometry.cmd','x64_fsin_cos.asm','probe_spawn_lookup_eligibility.cpp','probe_selection_live_geometry.cpp'):visit(ROOT/n)
    return files

def selections(raw):
    at=request=0;rows=[]
    while at<len(raw):
        face,scenario,selected,success,n=struct.unpack_from('<5I',raw,at);at+=20
        assert face<2 and scenario<8 and selected<=97 and success<2
        words=struct.unpack_from('<'+'I'*n,raw,at);at+=4*n
        flags=struct.unpack_from('<97I',raw,at);at+=388;assert not any(flags)
        i=lookups=types=bounds=folds=handles=0;geometry=[];lookup_previous=[]
        while i<len(words):
            kind=words[i]
            if kind==3:handles+=1;assert 1<=words[i+1]<=97;i+=2
            elif kind==4:folds+=1;assert words[i+1]<128;i+=2
            elif kind==5:bounds+=1;i+=1
            elif kind==8:types+=1;assert 1<=words[i+1]<=97 and words[i+2]==1;i+=3
            elif kind==9:lookups+=1;assert words[i+1]<=97;lookup_previous.append(words[i+1]);i+=2
            elif kind==6:
                identity,group,mask=words[i+1:i+4];assert identity in (79,94,95) and group in (0,8) and mask==0x201400b
                trace=struct.pack('<23I',*words[i+16:i+39]);fraction,allsolid,startsolid=words[i+39:i+42]
                assert fraction==struct.unpack_from('<I',trace,44)[0] and allsolid==trace[54] and startsolid==trace[55]
                geometry.append(dict(request=request,identity=identity,group=group,query_sha256=hashlib.sha256(struct.pack('<12I',*words[i+4:i+16])).hexdigest(),trace_sha256=hashlib.sha256(trace).hexdigest(),fraction=struct.unpack_from('<f',trace,44)[0],startsolid=startsolid));request+=1;i+=42
            else:raise AssertionError(('unexpected dirty/missing service or event',kind))
        assert i==len(words) and lookups
        if scenario in (0,1):assert success==1 and selected==79 and geometry
        if scenario in (2,3):assert success==0 and not geometry
        if scenario in (4,6):assert success==0 and geometry and all(x['startsolid']==1 for x in geometry)
        if scenario==5:assert success==1 and selected==94 and geometry
        if scenario==7:assert success==1 and selected==95 and geometry
        if scenario==1:assert lookup_previous[0]==79 and 0 in lookup_previous,'tail/wrap lookup required'
        if scenario==3:assert types>0,'typed-disabled path required'
        rows.append(dict(face=face,scenario=scenario,selected=selected,success=success,lookups=lookups,types=types,bounds=bounds,folds=folds,handles=handles,geometry=geometry))
    assert at==len(raw) and len(rows)==16 and {(r['face'],r['scenario']) for r in rows}=={(f,s) for f in range(2) for s in range(8)}
    assert {g['group'] for r in rows for g in r['geometry']}=={0,8}
    assert {g['startsolid'] for r in rows for g in r['geometry']}=={0,1}
    assert all(sum(r[key] for r in rows)>0 for key in ('folds','handles','lookups','types','bounds'))
    return rows

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={}
    for name,h in PRIORS.items():
        p=TEST/name;assert sha(p)==h;prior=load(p);guards[str(p)]=h
        for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
        for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
        for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    assert (ROOT/'lookup_live_policy_services_test_fixture.h').read_text()==lookup_fixture()
    assert (ROOT/'live_static_geometry_child_services_test_fixture.h').read_text()==geometry_fixture()
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    entities=TEST/'20261128-spawn-lookup-eligibility/verify-4ekkifnd/map-entities.local.bin';assert str(entities) in guards
    scope_path=ROOT.parent/'outputs/studio-vcollide-read-20261016/verification-gr1jjsch/results.json'
    assert sha(scope_path)=='515d99d916b7cc7f44d1c5650630e1eefc1251b83fbe41b83749c38217341c09';scope=load(scope_path);guards[str(scope_path)]=sha(scope_path)
    manifest=TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/models.local.txt';expected_manifest=[]
    for model in scope['records']:
        expected_manifest.extend([model['model'],model['mdl'],model['phy'] or '-',str(1 if model['phy'] else 2)])
        for key in ('mdl','phy'):
            if model[key]:assert sha(model[key])==scope['original_hashes'][model[key]];guards[model[key]]=scope['original_hashes'][model[key]]
    assert manifest.read_text()=='\n'.join(expected_manifest)+'\n';guards[str(manifest)]=sha(manifest)
    placement=TEST/'20261128-real-material-spawn-placement/verify-o3npgmb6/results.json';assert sha(placement)=='80b9868cb6f5890509fadbfcab07f116e7c8e085dc86494e571ee52efb0f723c';guards[str(placement)]=sha(placement)
    p=load(placement);material_receipt=Path(p['material_receipt']);assert sha(material_receipt)==p['material_receipt_sha256'];materials=load(material_receipt);guards[str(material_receipt)]=sha(material_receipt)
    measured=TEST/'20261128-measured-spawn-hull-contacts/verify-n50vd9lp/results.json';assert sha(measured)=='ca22ad25349b4efb441d35312fa9029d828cc678b0467852254f0b92ac38a677';m=load(measured);guards[str(measured)]=sha(measured)
    query=measured.parent/'spawn-queries.local.bin';assert sha(query)==m['query_sha256'];guards[str(query)]=sha(query)
    permutation=measured.parent/'private-permutation.local.bin';assert str(permutation) in guards
    native_props=run/'native-prop-surfaces.local.bin';native_props.write_bytes(struct.pack('<79H',*m['native_surface_properties']));guards[str(native_props)]=sha(native_props)
    libraries=run/'libraries';libraries.mkdir()
    for name in ('tier0.dll','vphysics.dll'):
        source=GAME/'bin'/name;assert sha(source)==m['original_sha256'][str(source)];shutil.copyfile(source,libraries/name);guards[str(source)]=sha(source);guards[str(libraries/name)]=sha(source)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_spawn_lookup_live_geometry.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for name in ('x86','x64','placement-x86','placement-x64','asm'):
        log=(run/(name+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        for name in ('lookup_live','live_spawn_collision_child'):
            exe=run/(name+'_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
            assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
            builds[name+'_'+arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
    env=os.environ.copy();env.update(SFM64_SCENE_MANIFEST=str(manifest),SFM64_SURFACE_MOUNTS=str(measured.parent/'mounts.local.txt'),SFM64_NATIVE_SURFACE_PROPERTIES=str(native_props),SFM64_STATIC_LIBRARY=str(libraries),SFM64_MIXED_ENTITY_PROFILE='0')
    assert all(env[k] in guards for k in ('SFM64_SCENE_MANIFEST','SFM64_SURFACE_MOUNTS'))
    runs=[];reference=None;child_references={}
    for material in materials['profiles']:
        for key,hkey in [('owned_input','owned_input_sha256'),('native_table','native_table_sha256')]:assert sha(material[key])==material[hkey];guards[material[key]]=material[hkey]
        env.update(SFM64_WORLD_MATERIAL_INPUT=material['owned_input'],SFM64_NATIVE_WORLD_MATERIAL_TABLE=material['native_table'])
        for arch in ('x86','x64'):
            for repeat in (1,2):
                output=run/f"{material['name']}-{arch}-{repeat}.bin"
                proc=subprocess.run([builds['lookup_live_'+arch]['executable'],str(GAME/'tf/bin/server.dll') if arch=='x86' else '-',str(entities),str(query),builds['live_spawn_collision_child_'+arch]['executable'],str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(permutation),str(output)],env=env,capture_output=True,text=True,timeout=600)
                Path(str(output)+'.local.log').write_text(proc.stdout+proc.stderr);assert proc.returncode==0,(arch,repeat,proc.returncode,proc.stdout,proc.stderr)
                summary=json.loads([line for line in proc.stdout.splitlines() if line.startswith('{')][-1]);assert summary['cases']==16 and summary['passed'] and summary['requests']>0
                raw=output.read_bytes();rows=selections(raw);embedded={g['request']:(row['face'],g) for row in rows for g in row['geometry']};assert len(embedded)==summary['requests']
                if reference is None:reference=raw
                else:assert raw==reference,('complete parent selection/event/state mismatch',material['name'],arch,repeat)
                per_run=[]
                for request in range(summary['requests']):
                    base=Path(str(output)+f'.request-{request}');context=Path(str(base)+'.input').read_bytes();assert len(context)==60
                    mask,group,excluded=struct.unpack_from('<3I',context,48);assert mask==0x201400b and group in (0,8) and excluded==1
                    child=Path(str(base)+'.bin');owned=Path(str(child)+'.owned-physics').read_bytes();assert len(owned)==184
                    if arch=='x86':
                        assert Path(str(child)+'.native-physics').read_bytes()==owned
                        for stream in ('events','leaves','registration'):assert Path(str(child)+'.native-'+stream).read_bytes()==Path(str(child)+'.owned-'+stream).read_bytes(),(request,stream)
                        caller=Path(str(base)+'.caller-ray').read_bytes();assert len(caller)==80
                        native_rays=Path(str(child)+'.native-enumerated-rays').read_bytes();canonical=Path(str(child)+'.owned-enumerated-rays').read_bytes();assert normalized_ray(native_rays)==canonical
                        for i,v in enumerate(native_rays):
                            if native_rays[i//80*80:(i//80+1)*80]==b'\xff'*80:assert owned[i//80*92+55]!=0;continue
                            at=i%80
                            if at<64 and at%16>=12 or at>=70:assert v==caller[at]
                    streams={name:sha(Path(str(child)+'.owned-'+name)) for name in ('physics','events','leaves','registration','enumerated-rays')}
                    key=(material['name'],request)
                    if key not in child_references:child_references[key]=streams
                    else:assert streams==child_references[key],('child architecture/repeat stream mismatch',key)
                    face,g=embedded[request];assert hashlib.sha256(owned[face*92:(face+1)*92]).hexdigest()==g['trace_sha256'] and group==g['group'] and hashlib.sha256(context[:48]).hexdigest()==g['query_sha256']
                    for face in (0,1):assert sha(Path(str(child)+'.world-table-'+str(face)))==material['native_table_sha256']
                    per_run.append(dict(request=request,group=group,streams=streams,fractions=[struct.unpack_from('<f',owned,i*92+44)[0] for i in range(2)],startsolid=[owned[i*92+55] for i in range(2)]))
                runs.append(dict(material_profile=material['name'],architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),requests=summary['requests'],selections=rows,geometry=per_run));print('PASS actual lookup live geometry '+material['name']+' '+arch+' repeat='+str(repeat)+' requests='+str(summary['requests']),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    artifacts={str(p.relative_to(run)):sha(p) for p in run.rglob('*') if p.is_file()}
    receipt=dict(status='VERIFIED ACTUAL LOOKUP WITH LIVE STATIC GEOMETRY SELECTION',builds=builds,runs=runs,source_sha256=frozen,guards=guards,artifact_sha256=artifacts,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual original lookup/matcher/chooser/eligibility/occupancy/server wrapper and static filter construction execute together unchanged. Every request computes original/owned world and registered-prop geometry in a fresh test-only child; x64 policies and geometry are independent.',
        '93 authored classname/origin records plus controlled alternatives, declared team2/type/bounds and authored/reverse/permuted stable orders; no runtime creation order/team/cache/lifetime or actual benchmark selected-entity claim.',
        'Clean transforms and no missing entity slots only. ASCII folding, dynamic cast, standing bounds and initialized entity state are supplied services; dirty/missing-slot cases have separate accepted comparisons.',
        'Static filter mode0 only; group0/8 and excluded player are authenticated but dynamic occupants/predicate semantics, full startup and editor acceptance remain incomplete. Materials use authenticated earlier pipelines; original ray padding passes unchanged and is normalized only for comparison. No IPC/editor architecture change.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
