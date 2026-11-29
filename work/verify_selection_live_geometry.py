"""Live original/owned chooser policies with freshly computed static geometry."""
import argparse,hashlib,json,os,re,shutil,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261128-spawn-selection-composition/verify-l3ctp447/results.json'
PRIOR_SHA='dc9514351725bc7a1a02586c1e667e5c8279073905e3457ae35924c6b04e9179'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(Path(p).read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p)
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(encoding='utf-8-sig'),re.M):visit(p.parent/inc)
    for n in ['verify_selection_live_geometry.py','probe_selection_live_geometry.cpp','probe_selection_geometry_child.cpp','build_selection_live_geometry.cmd','x64_fsin_cos.asm','probe_stationary_hull_world_trace.cpp']:visit(ROOT/n)
    return files
def normalized_ray(raw):
    b=bytearray(raw)
    for i in range(len(b)):
        if raw[i//80*80:(i//80+1)*80]==b'\xff'*80:continue
        at=i%80
        if at<64 and at%16>=12 or at>=70:b[i]=0
    return bytes(b)
def selection_rows(raw):
    at=0;rows=[];request=0
    while at<len(raw):
        face,scenario,selected,success,n=struct.unpack_from('<5I',raw,at);at+=20
        words=struct.unpack_from('<'+'I'*n,raw,at);at+=n*4;i=0;geometry=[]
        while i<len(words):
            kind=words[i]
            if kind in (1,3,4):i+=1
            elif kind in (2,8):i+=2
            elif kind==9:i+=3
            elif kind==6:i+=7
            elif kind==7:
                mask,group=words[i+7:i+9];assert mask==0x201400b and group in (0,8);i+=9
                trace=struct.pack('<23I',*words[i:i+23]);i+=23
                geometry.append(dict(request=request,group=group,trace_sha256=hashlib.sha256(trace).hexdigest(),fraction=struct.unpack_from('<f',trace,44)[0],startsolid=trace[55],surface_property=struct.unpack_from('<H',trace,68)[0]));request+=1
            else:raise AssertionError(('unknown selection event',kind))
        assert i==len(words);rows.append(dict(face=face,scenario=scenario,selected=selected,success=success,geometry=geometry))
    assert at==len(raw) and len(rows)==10
    return rows
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)==PRIOR_SHA;prior=load(PRIOR);guards={str(PRIOR):PRIOR_SHA}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    assert (ROOT/'selection_policy_services_test_fixture.h').read_text()=='// Accepted composed policy services, without standalone main.\n'+(ROOT/'probe_spawn_selection_composition.cpp').read_text().split('int main(int argc,char** argv)',1)[0]
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    placement=TEST/'20261128-real-material-spawn-placement/verify-o3npgmb6/results.json';assert sha(placement)=='80b9868cb6f5890509fadbfcab07f116e7c8e085dc86494e571ee52efb0f723c';guards[str(placement)]=sha(placement)
    p=load(placement);material_receipt=Path(p['material_receipt']);assert sha(material_receipt)==p['material_receipt_sha256'];materials=load(material_receipt)
    measured=TEST/'20261128-measured-spawn-hull-contacts/verify-n50vd9lp/results.json';assert sha(measured)=='ca22ad25349b4efb441d35312fa9029d828cc678b0467852254f0b92ac38a677';m=load(measured)
    query=measured.parent/'spawn-queries.local.bin';assert sha(query)==m['query_sha256'];guards[str(query)]=sha(query)
    permutation=measured.parent/'private-permutation.local.bin';guards[str(permutation)]=sha(permutation)
    nativeProps=run/'native-prop-surfaces.local.bin';nativeProps.write_bytes(struct.pack('<79H',*m['native_surface_properties']))
    libraries=run/'libraries';libraries.mkdir()
    for name in ['tier0.dll','vphysics.dll']:
        source=GAME/'bin'/name;assert sha(source)==m['original_sha256'][str(source)];shutil.copyfile(source,libraries/name);guards[str(source)]=sha(source);guards[str(libraries/name)]=sha(source)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_selection_live_geometry.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for name in ['x86','x64','placement-x86','placement-x64','asm']:
        log=(run/(name+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        for name in ['placement','live_spawn_collision_child']:
            exe=run/(name+'_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
            assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
            builds[name+'_'+arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
    env=os.environ.copy();env.update(SFM64_SCENE_MANIFEST=str(TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/models.local.txt'),SFM64_SURFACE_MOUNTS=str(measured.parent/'mounts.local.txt'),SFM64_NATIVE_SURFACE_PROPERTIES=str(nativeProps),SFM64_STATIC_LIBRARY=str(libraries),SFM64_MIXED_ENTITY_PROFILE='0')
    runs=[];coverage=[];reference=None;child_references={}
    for material in materials['profiles']:
        for key,hkey in [('owned_input','owned_input_sha256'),('native_table','native_table_sha256')]:assert sha(material[key])==material[hkey];guards[material[key]]=material[hkey]
        env.update(SFM64_WORLD_MATERIAL_INPUT=material['owned_input'],SFM64_NATIVE_WORLD_MATERIAL_TABLE=material['native_table'])
        for arch in ['x86','x64']:
            for repeat in [1,2]:
                output=run/f"{material['name']}-{arch}-{repeat}.bin"
                proc=subprocess.run([builds['placement_'+arch]['executable'],str(GAME/'tf/bin/server.dll') if arch=='x86' else '-',str(query),builds['live_spawn_collision_child_'+arch]['executable'],str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(permutation),str(output)],env=env,capture_output=True,text=True,timeout=600)
                Path(str(output)+'.local.log').write_text(proc.stdout+proc.stderr);assert proc.returncode==0,(arch,repeat,proc.returncode,proc.stdout,proc.stderr)
                summary=json.loads([line for line in proc.stdout.splitlines() if line.startswith('{')][-1]);assert summary['cases']==10 and summary['passed'] and summary['requests']>0
                raw=output.read_bytes()
                selections=selection_rows(raw);selected_geometry={g['request']:(row['face'],g) for row in selections for g in row['geometry']};assert len(selected_geometry)==summary['requests']
                if reference is None:reference=raw
                else:assert raw==reference,('complete selection/request/state mismatch',material['name'],arch,repeat)
                per_run=[]
                for request in range(summary['requests']):
                    base=Path(str(output)+f'.request-{request}');context=Path(str(base)+'.input').read_bytes();assert len(context)==60
                    mask,group,excluded=struct.unpack_from('<3I',context,48);assert mask==0x201400b and group in (0,8) and excluded==1
                    child=Path(str(base)+'.bin');owned=Path(str(child)+'.owned-physics').read_bytes();assert len(owned)==184
                    if arch=='x86':
                        assert Path(str(child)+'.native-physics').read_bytes()==owned
                        for stream in ('events','leaves','registration'):assert Path(str(child)+'.native-'+stream).read_bytes()==Path(str(child)+'.owned-'+stream).read_bytes(),(request,stream)
                        caller=Path(str(base)+'.caller-ray').read_bytes();assert len(caller)==80
                        shortened=Path(str(child)+'.native-enumerated-rays').read_bytes()
                        canonical=Path(str(child)+'.owned-enumerated-rays').read_bytes();assert normalized_ray(shortened)==canonical
                        for i,v in enumerate(shortened):
                            if shortened[i//80*80:(i//80+1)*80]==b'\xff'*80:
                                assert owned[i//80*92+55]!=0,'only a startsolid world result skips enumeration';continue
                            at=i%80
                            if at<64 and at%16>=12 or at>=70:assert v==caller[at]
                    streams={name:sha(Path(str(child)+'.owned-'+name)) for name in ('physics','events','leaves','registration','enumerated-rays')}
                    key=(material['name'],request)
                    if key not in child_references:child_references[key]=streams
                    else:assert streams==child_references[key],('child architecture/repeat stream mismatch',key)
                    face,embedded=selected_geometry[request];assert hashlib.sha256(owned[face*92:(face+1)*92]).hexdigest()==embedded['trace_sha256'] and group==embedded['group']
                    for face in (0,1):assert sha(Path(str(child)+'.world-table-'+str(face)))==material['native_table_sha256']
                    per_run.append(dict(request=request,group=group,streams=streams,trace_sha256=sha(Path(str(child)+'.owned-physics')),fractions=[struct.unpack_from('<f',owned,i*92+44)[0] for i in range(2)],startsolid=[owned[i*92+55] for i in range(2)]))
                runs.append(dict(material_profile=material['name'],architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),requests=summary['requests'],geometry=per_run,selections=selections))
                print('PASS live selection '+material['name']+' '+arch+' repeat='+str(repeat)+' requests='+str(summary['requests']),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    artifacts={str(p.relative_to(run)):sha(p) for p in run.rglob('*') if p.is_file()}
    receipt=dict(status='VERIFIED LIVE STATIC GEOMETRY SPAWN SELECTION',builds=builds,runs=runs,source_sha256=frozen,guards=guards,artifact_sha256=artifacts,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Original chooser/eligibility/occupancy and original server trace wrapper/simple-filter construction execute intact; each current engine interface request computes real original world/registered-prop geometry in a fresh synchronous child. Owned x64 policies and geometry execute independently.',
        'Four actual authored origins and a controlled pair at downward query endpoints, matching team2/type/standing bounds and stable lookup lists are supplied. No claim about actual initialized teams, live list order/cache or selected benchmark entity.',
        'Static-only engine trace mode0 is verified at the original filter vtable; group0/8 and excluded player are checked and carried but dynamic actors/predicate behavior are not modeled by the child. Full dynamic filter equivalence remains incomplete.',
        'Real material inputs are authenticated earlier original/owned pipelines, not newly rerun. Original ray padding is forwarded unchanged and normalized only in comparisons. No original application/GUI startup, editor integration or IPC architecture change.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
