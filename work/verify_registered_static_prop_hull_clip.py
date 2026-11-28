"""Actual registered benchmark hull clips against fresh original studio/PHY."""
import argparse,collections,hashlib,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
SPATIAL=TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/results.json'
BOUNDS=TEST/'20261128-owned-hull-asset-bounds/verify-8a7yap_6/results.json'
REG=ROOT.parent/'outputs/static-prop-partition-registration-20261016/verification-or1d0we6/results.json'
SCOPE=ROOT.parent/'outputs/studio-vcollide-read-20261016/verification-gr1jjsch/results.json'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(p.read_text())
def f32(v):return struct.unpack('<f',struct.pack('<f',v))[0]
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);s=p.read_text(encoding='utf-8-sig')
        for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/name)
    for n in ['verify_registered_static_prop_hull_clip.py','probe_registered_static_prop_hull_clip.cpp','probe_engine_studio_hull_clip.cpp','build_registered_static_prop_hull_clip.cmd','x64_fsin_cos.asm']:visit(ROOT/n)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory))
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2)+'\n')
    refs={str(p):sha(p) for p in [SPATIAL,BOUNDS,REG,SCOPE]};spatial,bounds,reg,scope=map(load,[SPATIAL,BOUNDS,REG,SCOPE]);guards={}
    for receipt in [spatial,bounds]:
        for n,h in receipt['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
        for b in receipt['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    originals=spatial['original_sha256'];assert all(sha(p)==h for p,h in originals.items())
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    libs=run/'libraries';libs.mkdir()
    for lib in scope['libraries']:
        if Path(lib['source']).name.lower() not in ['tier0.dll','vphysics.dll']:continue
        assert sha(lib['source'])==lib['sha256'];shutil.copyfile(lib['source'],libs/Path(lib['source']).name)
    manifest=SPATIAL.parent/'models.local.txt';manifest_raw=manifest.read_text();manifest_expected=[]
    for m in scope['records']:manifest_expected.extend([m['model'],m['mdl'],m['phy'] or '-',str(1 if m['phy'] else 2)])
    assert manifest_raw=='\n'.join(manifest_expected)+'\n'
    build=subprocess.run(['cmd','/c',str(ROOT/'build_registered_static_prop_hull_clip.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        text=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',text,re.I),text
        exe=run/('registered_hull_clip_'+arch+'.exe');raw=exe.read_bytes();at=struct.unpack_from('<I',raw,60)[0];assert raw[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',raw,at+4)[0]==machine and struct.unpack_from('<H',raw,at+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    cases=load(Path(reg['path'])/'cases.json');baseline=(Path(reg['path'])/'native-ordered.bin').read_bytes();by_model=collections.defaultdict(list);ordinals=set();groups=collections.defaultdict(list)
    for j,c in enumerate(cases):groups[c['model']].append(j)
    for mi,indices in groups.items():
        model=reg['records'][mi];old=Path(model['path']);assert sha(old/'native.bin')==model['sha256'];q=(old/'queries.bin').read_bytes();assert len(q)==60*len(indices)
        assert b''.join(baseline[j*56:(j+1)*56] for j in indices)==(old/'native.bin').read_bytes()
        for local,j in enumerate(indices):
            c=cases[j]
            if c['label']!='benchmark' or not struct.unpack_from('<I',baseline,j*56)[0]:continue
            ordinal=c['ordinal'];assert ordinal not in ordinals;ordinals.add(ordinal);pose=q[local*60:local*60+24];box=struct.unpack_from('<6f',baseline,j*56+32);center=[f32(f32(box[a]+box[a+3])*.5) for a in range(3)]
            seeds=[]
            for a in range(3):
                for sign in [-1,1]:
                    start=center.copy();start[a]=f32((box[a] if sign>0 else box[a+3])-sign*64.);delta=[0.,0.,0.];delta[a]=f32(sign*f32(f32(box[a+3]-box[a])+128.));seeds.append((start,delta,1,'crossing'))
            seeds.extend([(center,[0.,-0.,0.],0,'stationary'),(center,[0.,0.,0.],1,'explicit_swept_zero'),([1e6]*3,[0.]*3,0,'far_miss')])
            for start,delta,swept,label in seeds:
                for ext,offset in [((0.,0.,0.),(0.,0.,0.)),((1.,2.,3.),(-1.,-2.,-3.)),((24.,24.,41.),(0.,0.,-41.)),((.125,2.75,7.0625),(-.125,-2.75,-7.0625))]:
                    for mask in [0,1,2,0x200400b,0xbfffffff]:
                        ray=bytearray(80);struct.pack_into('<3f',ray,0,*start);struct.pack_into('<3f',ray,16,*delta);struct.pack_into('<3f',ray,32,*offset);struct.pack_into('<3f',ray,48,*ext);ray[69]=swept
                        index=len(by_model[mi]);surface=[0,1,32768,65535][index%4];world=[0,0x12345678,0x3333000000000001][index%3];identity=((ordinal+1)<<32)|0xdecafbad
                        native=bytes(ray)+pose+struct.pack('<5IQ',mask,0,0,0x40000000|ordinal,surface,world)
                        owned=struct.pack('<Q',identity)+bytes(ray)+struct.pack('<2IQ',mask,surface,world)
                        by_model[mi].append((owned,native,ordinal,label,mask,surface,world))
    assert len(ordinals)==145
    records=[];coverage=collections.Counter();hit_props=set()
    for mi,rows in sorted(by_model.items()):
        case=run/f'{mi:03d}';case.mkdir();asset=scope['records'][mi];native_query=case/'native-queries.local.bin';owned_query=case/'owned-queries.local.bin';native_query.write_bytes(b''.join(r[1] for r in rows));owned_query.write_bytes(b''.join(r[0] for r in rows));expected=None;runs=[]
        for arch in ['x86','x64']:
            for repeat in [1,2]:
                out=case/f'{arch}-{repeat}.bin'
                args=[GAME/'bin/engine.dll',libs,asset['phy'],asset['mdl'],native_query,out] if arch=='x86' else [GAME/'tf_movies/maps/mtt_soldier.bsp',manifest,owned_query,out]
                p=subprocess.run([builds[arch]['executable'],*map(str,args)],capture_output=True,text=True,timeout=240);(case/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(mi,arch,repeat,p.stdout,p.stderr)
                if arch=='x64':assert 'rejection_checks=342' in p.stdout
                streams=[Path(str(out)+suffix).read_bytes() for suffix in ['', '.events','.contents']]
                if expected is None:expected=streams
                assert streams==expected,('full92/events/contents',mi,arch,repeat,str(case))
                runs.append(dict(architecture=arch,repeat=repeat,trace_sha256=sha(out),events_sha256=sha(str(out)+'.events'),contents_sha256=sha(str(out)+'.contents')))
        traces,events,contents=expected;assert len(traces)==len(rows)*92 and len(events)==len(rows)*8 and len(contents)%12==0
        for i,row in enumerate(rows):
            _,_,ordinal,label,mask,surface,world=row;t=traces[i*92:(i+1)*92];dispatch,hit=struct.unpack_from('<2I',events,i*8);assert dispatch==bool(mask&1);assert hit==bool(struct.unpack_from('<f',t,44)[0]<1 or t[54] or t[55])
            if hit:
                assert struct.unpack_from('<Q',t,60)[0]==2**64-1 and struct.unpack_from('<I',t,68)[0]==surface and struct.unpack_from('<QI',t,80)==(world,ordinal+1);hit_props.add(ordinal)
            coverage.update(dict(queries=1,hits=hit,physics_dispatches=dispatch,startsolid=bool(t[55]),allsolid=bool(t[54]),player_hulls=struct.unpack_from('<3f',row[1],48)==(24.,24.,41.)))
            coverage[label]+=1
        for at in range(0,len(contents),12):
            qi,game_data,value=struct.unpack_from('<3I',contents,at);assert qi<len(rows) and value==1 and game_data<=1
        coverage['contents_callbacks']+=len(contents)//12
        records.append(dict(model=asset['model'],props=len({r[2] for r in rows}),queries=len(rows),path=str(case),native_input_sha256=sha(native_query),owned_input_sha256=sha(owned_query),runs=runs));print('PASS registered geometry '+asset['model']+' queries='+str(len(rows)),flush=True)
    assert coverage['queries']==26100 and coverage['hits']>100 and coverage['contents_callbacks']>0 and len(hit_props)>100
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in refs.items()) and all(sha(p)==h for p,h in originals.items())
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for lib in scope['libraries']:
        if (libs/Path(lib['source']).name).exists():assert sha(libs/Path(lib['source']).name)==lib['sha256']
    result=dict(status='VERIFIED REGISTERED BENCHMARK HULL GEOMETRY BINDINGS',builds=builds,models=records,coverage=dict(coverage),registered_props=145,props_with_hits=len(hit_props),repeats_per_architecture=2,rejection_checks_per_owned_run=342,source_sha256=frozen,guards=guards,accepted_receipts=refs,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Actual registered solid6 benchmark instances, available one-solid assets, null-transform nonray hulls, supplied surface/world identities.','Fresh original studio dispatch, MDL contents callback and full VPhysicsTraceBox execute unchanged, with explicit model/cache/pose/entity services.','Owned clipping retains the registry lease and uses its actual BSP binding; no oracle geometry or native trace answers enter owned process.','These are per-registered-prop contacts, without broadphase/world/outer merge in this gate. Dynamic entities, production resource lookup, full material binding, spawn and editor acceptance remain separate.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),coverage=dict(coverage),hit_props=len(hit_props))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
