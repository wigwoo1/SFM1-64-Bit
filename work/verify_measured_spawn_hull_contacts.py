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
    for n in ['verify_measured_spawn_hull_contacts.py','probe_measured_spawn_hull_contacts.cpp','build_measured_spawn_hull_contacts.cmd','x64_fsin_cos.asm','pe_image.py','derive_measured_spawn_hull_contacts.py','derive_verify_measured_spawn_hull_contacts.py','derive_registered_hull_resolved_surfaces.py','derive_verify_measured_spawn_hull_contacts.py']:visit(ROOT/n)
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
    accepted=TEST/'20261128-registered-hull-resolved-surfaces/verify-_mdsghzo/results.json'
    assert sha(accepted)=='c6f243e103e30a8c481c854672a17434fc35eec08690d2b4ee615862e757ddb3'
    prior=load(accepted);refs[str(accepted)]=sha(accepted)
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server=GAME/'tf/bin/server.dll';serverImage=Image(server)
    assert sha(server)==originals[str(server)]
    boundsFunction=serverImage.word(0x10506404+0x78)
    assert boundsFunction==0x102f6b50
    at=serverImage.offset(boundsFunction);assert serverImage.b[at:at+1]==b'\xb8' and serverImage.b[at+5:at+6]==b'\xc3'
    boundsAddress=serverImage.u32(at+1);assert boundsAddress==0x105ec6b8
    boundValues=struct.unpack_from('<9f',serverImage.b,serverImage.offset(boundsAddress))
    minimum=boundValues[3:6];maximum=boundValues[6:9]
    assert minimum==(-24.,-24.,0.) and maximum==(24.,24.,82.)
    bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';raw=bsp.read_bytes()
    offset,length=struct.unpack_from('<II',raw,8);assert raw[:4]==b'VBSP' and offset+length<=len(raw)
    entityText=raw[offset:offset+length].decode('ascii').rstrip('\0')
    spawns=[];queryBytes=bytearray();expectedRays=bytearray()
    f32=lambda x:struct.unpack('<f',struct.pack('<f',x))[0]
    for ordinal,block in enumerate(re.findall(r'\{([^{}]*)\}',entityText)):
        fields=dict(re.findall(r'"([^"\n]*)"\s*"([^"\n]*)"',block))
        if fields.get('classname') not in ('info_player_start','info_player_teamspawn'):continue
        start=tuple(f32(float(x)) for x in fields['origin'].split());assert len(start)==3
        end=(*start[:2],f32(start[2]-500.))
        queryBytes.extend(struct.pack('<12f',*start,*end,*minimum,*maximum))
        middle=tuple(f32(f32(a+b)*.5) for a,b in zip(minimum,maximum))
        center=tuple(f32(a+b) for a,b in zip(start,middle));delta=tuple(f32(b-a) for a,b in zip(start,end))
        extents=tuple(f32(f32(b-a)*.5) for a,b in zip(minimum,maximum))
        ray=bytearray(80);struct.pack_into('<3f',ray,0,*center);struct.pack_into('<3f',ray,16,*delta)
        struct.pack_into('<3f',ray,32,*(-x for x in middle));struct.pack_into('<3f',ray,48,*extents);ray[69]=1
        expectedRays.extend(ray);spawns.append(dict(ordinal=ordinal,classname=fields['classname'],origin=start,angles=fields.get('angles'),team=fields.get('TeamNum'),disabled=fields.get('StartDisabled')))
    assert [s['ordinal'] for s in spawns]==[51,52,53,78]
    queryFile=run/'spawn-queries.local.bin';queryFile.write_bytes(queryBytes)
    expectedRays=bytes(expectedRays)*2;rayHash=hashlib.sha256(expectedRays).hexdigest()
    p=subprocess.run(['cmd','/c',str(ROOT/'build_measured_spawn_hull_contacts.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        text=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',text,re.I),text
        exe=run/('measured_spawn_hull_contacts_'+arch+'.exe');raw=exe.read_bytes();at=struct.unpack_from('<I',raw,60)[0];assert raw[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',raw,at+4)[0]==machine and struct.unpack_from('<H',raw,at+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    totals=Counter();runs=[]
    for profile in [0]:
        reference=None
        for arch in ['x86','x64']:
            for repeat in [1,2]:
                output=run/f'profile{profile}-{arch}-{repeat}.bin';env=os.environ.copy();env.update(SFM64_SCENE_MANIFEST=str(manifest),SFM64_STATIC_LIBRARY=str(libs),SFM64_MIXED_ENTITY_PROFILE=str(profile),SFM64_SURFACE_MOUNTS=str(mounts),SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile),SFM64_SPAWN_QUERIES=str(queryFile))
                p=subprocess.run([builds[arch]['executable'],str(engine) if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(permutation),str(output)],capture_output=True,text=True,env=env,timeout=300)
                Path(str(output)+'.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout,p.stderr,str(output))
                if arch=='x64':assert Path(str(output)+'.resolved-model-surfaces').read_bytes()==b''.join(nativeModelRows[:79]),'resolved model/bone cache mismatch'
                counts=json.loads(p.stdout);assert counts['cases']==8 and counts['finish_cases']==36
                assert Path(str(output)+'.rays').read_bytes()==expectedRays
                streams={suffix:Path(str(output)+'.owned-'+suffix).read_bytes() for suffix in ['physics','events','enumerated-rays','leaves','registration']}
                if arch=='x86':
                    for suffix,value in streams.items():assert Path(str(output)+'.native-'+suffix).read_bytes()==value,('native/owned full stream',suffix,str(output))
                    if reference is None:reference=streams
                assert streams==reference,('cross-architecture full streams',profile,arch,repeat)
                assert len(streams['physics'])==8*92 and len(streams['registration'])==145*64
                runs.append(dict(profile=profile,architecture=arch,repeat=repeat,output=str(output),streams={key:hashlib.sha256(value).hexdigest() for key,value in streams.items()}))
                print('PASS profile='+str(profile)+' '+arch+' repeat='+str(repeat),flush=True)
        traces=reference['physics'];leaves=reference['leaves'];assert len(leaves)%212==0
        for at in range(0,len(traces),92):
            trace=traces[at:at+92];entity=struct.unpack_from('<Q',trace,80)[0];box=struct.unpack_from('<I',trace,88)[0];totals['queries']+=1;totals['prop_winners']+=bool(box);totals['world_winners']+=bool(entity and not box);totals['misses']+=not entity;totals['startsolid']+=bool(trace[55]);totals['allsolid']+=bool(trace[54]);
        for at in range(0,len(leaves),212):
            row=leaves[at:at+212];case,id=struct.unpack_from('<2I',row);assert case<8 and 1<=id<=485
            trace=row[116:208];dispatch=struct.unpack_from('<I',row,208)[0];totals['prop_clips']+=1;totals['physics_dispatches']+=dispatch;totals['leaf_hits']+=bool(struct.unpack_from('<f',trace,44)[0]<1 or trace[54] or trace[55])
            if struct.unpack_from('<f',trace,44)[0]<1 or trace[54] or trace[55]:assert struct.unpack_from('<I',trace,88)[0]==id
        events=reference['events'];at=0;event_counts=Counter()
        for _ in range(8):
            n=struct.unpack_from('<I',events,at)[0];at+=4
            for i in range(n):kind,id=struct.unpack_from('<2I',events,at);at+=8;assert 1<=id<=485;event_counts[kind]+=1
        assert at==len(events)
        if profile==1:assert event_counts[4]>0
        else:assert event_counts[4]==0
        totals['predicate_calls']+=event_counts[4]
    assert totals['queries']==8
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in refs.items()) and all(sha(p)==h for p,h in originals.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for lib in scope['libraries']:
        if (libs/Path(lib['source']).name).exists():assert sha(libs/Path(lib['source']).name)==lib['sha256']
    assert all(sha(p)==h for p,h in surfaceOriginals.items())
    result=dict(spawns=spawns,hull_minimum=minimum,hull_maximum=maximum,bounds_function=hex(boundsFunction),bounds_address=hex(boundsAddress),query_sha256=sha(queryFile),ray_sha256=rayHash,surface_reference=str(nativeSurface),surface_reference_sha256=sha(nativeSurface),native_surface_properties=nativeProperties[:79],surface_originals_unchanged=len(surfaceOriginals),status='VERIFIED MEASURED BENCHMARK SPAWN HULL CONTACTS',coverage=dict(totals),profiles=1,repeats_per_architecture=2,builds=builds,runs=runs,source_sha256=frozen,guards=guards,accepted_receipts=refs,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['All four map spawn origins are explicit inputs; no live team/spawn selection, placement routine, transform setter or server trace-filter wrapper executes in this contact gate. Mode0, static world/props only; dynamic entities and full placement remain unverified.','Actual benchmark poses and retained one-solid hull assets, fixed insertion native partition, mode0/3 axis-aligned swept nonray hulls.','Original native world/outer/studio/PHY and spatial routines execute unchanged with explicit imports/cache/work-pool/material services.','Completed model cache states and world/brush bindings are fixtures; prop surface IDs come from checked configured scripts and MDL names. Native prop surface IDs are supplied from pinned prior original datacache/parser results. Whole engine startup/resource discovery is not executed.','Dynamic geometry, live archive/cache policy, archive/live resource binding, spawn and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),coverage=dict(totals))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
