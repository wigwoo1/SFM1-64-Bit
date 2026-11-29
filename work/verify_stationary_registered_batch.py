"""Fresh native/owned stationary world and registered-prop contact corpus.

Prior native streams choose physical locations only. All expected combined
results are freshly computed by the original x86 engine/partition/PHY chain.
"""
import argparse
import ast
from collections import Counter
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
LIVE=TEST/'20261128-selection-live-geometry-metadata-fixed/verify-baym2_om/results.json'
CLIP=TEST/'20261128-registered-static-prop-hull-clip/verify-t76dgu9n/results.json'
SWEPT=TEST/'20261128-real-material-trace-wiring/combined-trace/combined/verify-jds91v5x/results.json'
MATERIAL=TEST/'20261128-real-material-trace-wiring/combined-trace/verify-ts4ewkw5/results.json'
PINS={LIVE:'8114d2efff7cc6ffcb3c518e34fb2579ced8bce183e15b97187e9567838af2ed',
      CLIP:'79dafdfa48bd9c0bd6fb1ca30e0d1267983e80514791d260f8f608864a12237a',
      SWEPT:'a8590ac35cb8537e2be465575c8f8302945ebf09e83c654fb323fac2a9c2b4e0',
      MATERIAL:'d04aa54c9442280de3ec075a1777ffdc7ba71528d1cfdd4a0f1a285f1694d962'}

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def load(path):return json.loads(Path(path).read_text())
def f32(value):return struct.unpack('<f',struct.pack('<f',value))[0]

def closure():
    result={}
    def visit(path):
        path=path.resolve();name=path.relative_to(ROOT).as_posix()
        if name in result:return
        result[name]=sha(path);text=path.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for node in ast.walk(ast.parse(text)):
                names=[item.name for item in node.names] if isinstance(node,ast.Import) else [node.module] if isinstance(node,ast.ImportFrom) and node.module else []
                for module in names:
                    local=ROOT/(module.split('.')[0]+'.py')
                    if local.is_file():visit(local)
        if path.suffix=='.cmd':
            for source in re.findall(r'work[\\/]([\w.\\/-]+)',text):
                local=ROOT/source.replace('\\','/')
                if local.is_file():visit(local)
    for name in ('verify_stationary_registered_batch.py','derive_stationary_registered_geometry_batch.py',
                 'probe_stationary_registered_geometry_batch.cpp','build_stationary_registered_geometry_batch.cmd','x64_fsin_cos.asm'):
        visit(ROOT/name)
    return result

def corpus(clip,swept,pin):
    rows=[];labels=[];counts=Counter()
    def add(center,extent,label):
        assert all(math.isfinite(x) for x in (*center,*extent)) and any(extent) and all(x>=0 for x in extent)
        rows.append(struct.pack('<12f3I',*center,*center,*[-x for x in extent],*extent,0x201400b,0,1))
        labels.append(label)
    for model in clip['models']:
        directory=Path(model['path']);qpath=directory/'owned-queries.local.bin';npath=directory/'native-queries.local.bin'
        pin(qpath,model['owned_input_sha256']);pin(npath,model['native_input_sha256'])
        native_run=next(item for item in model['runs'] if item['architecture']=='x86' and item['repeat']==1)
        for suffix,key in (('', 'trace_sha256'),('.events','events_sha256'),('.contents','contents_sha256')):
            pin(Path(str(directory/'x86-1.bin')+suffix),native_run[key])
        queries=qpath.read_bytes();traces=(directory/'x86-1.bin').read_bytes()
        assert len(queries)==model['queries']*104 and len(traces)==model['queries']*92
        for index in range(model['queries']):
            row=queries[index*104:(index+1)*104];ray=row[8:88]
            extent=struct.unpack_from('<3f',ray,48);mask=struct.unpack_from('<I',row,88)[0]
            if ray[69] or mask!=0x200400b or not any(extent):continue
            assert ray[68]==0 and struct.unpack_from('<I',ray,64)[0]==0
            center=struct.unpack_from('<3f',ray);ordinal=(struct.unpack_from('<Q',row)[0]>>32)-1
            trace=traces[index*92:(index+1)*92];hit=bool(trace[54] or trace[55] or struct.unpack_from('<f',trace,44)[0]<1)
            add(center,extent,dict(source='registered_clip_stationary',model=model['model'],query=index,prop_ordinal=ordinal,prior_direct_clip_hit=hit))
            counts['direct_stationary_seeds']+=1;counts['prior_direct_hits']+=hit;counts['prior_direct_misses']+=not hit
    assert counts['direct_stationary_seeds']==870
    prior=next(item for item in swept['runs'] if item['scenario']=='dx100-hdr' and item['profile']==0 and item['architecture']=='x86' and item['repeat']==1)
    base=Path(prior['output'])
    for suffix,h in prior['streams'].items():pin(Path(str(base)+'.native-'+suffix),h)
    # The accepted complete trace corpus fixes this input stream hash separately.
    ray_path=Path(str(base)+'.rays');pin(ray_path,'264b7c180bcf0d5c49a920eab837a6026b6de260a40ae73863893a5c89a0325f')
    rays=ray_path.read_bytes();traces=Path(str(base)+'.native-physics').read_bytes()
    assert len(rays)%80==0 and len(traces)==len(rays)//80*92
    seen=set()
    for index in range(len(rays)//80):
        trace=traces[index*92:(index+1)*92];box=struct.unpack_from('<I',trace,88)[0]
        if not box:continue
        ray=rays[index*80:(index+1)*80];key=(ray[:12],ray[16:28],ray[48:60],trace[44:48])
        if key in seen:continue
        seen.add(key);center=struct.unpack_from('<3f',ray);delta=struct.unpack_from('<3f',ray,16)
        extent=struct.unpack_from('<3f',ray,48);fraction=struct.unpack_from('<f',trace,44)[0]
        distance=math.sqrt(sum(x*x for x in delta));assert distance>0 and ray[68]==0
        contact=[f32(f32(delta[a]*fraction)+center[a]) for a in range(3)]
        for step in (-.03125,0.,.25):
            point=[f32(contact[a]+f32(step*delta[a]/distance)) for a in range(3)]
            add(point,extent,dict(source='accepted_swept_prop_contact',query=index,prop_ordinal=box-1,contact_step=step))
            counts['swept_contact_seeds']+=1
    assert len(seen)==48 and counts['swept_contact_seeds']==144
    counts['rows']=len(rows);return b''.join(rows),labels,dict(counts)

def inspect(streams,n,mode):
    trace=streams['physics'];assert len(trace)==2*n*92
    assert len(streams['enumerated-rays'])==2*n*80 and len(streams['registration'])==145*64
    assert len(streams['leaves'])%212==0
    counts=Counter();winners=set();properties=set()
    for offset in range(0,len(trace),92):
        row=trace[offset:offset+92];fraction=struct.unpack_from('<f',row,44)[0]
        hit=bool(fraction<1 or row[54] or row[55]);entity=struct.unpack_from('<Q',row,80)[0];box=struct.unpack_from('<I',row,88)[0]
        counts['queries']+=1;counts['hits']+=hit;counts['misses']+=not hit
        counts['startsolid']+=bool(row[55]);counts['allsolid']+=bool(row[54])
        counts['prop_winners']+=bool(box);counts['world_winners']+=bool(entity and not box)
        if box:assert hit and 1<=box<=485;winners.add(box-1)
        if hit:properties.add(struct.unpack_from('<H',row,68)[0])
    raw=streams['events'];at=0;event_rows=0
    while at<len(raw):
        size=struct.unpack_from('<I',raw,at)[0];at+=4;assert at+size*8<=len(raw)
        events=[struct.unpack_from('<2I',raw,at+i*8) for i in range(size)];at+=size*8;event_rows+=1
        for index,(kind,label) in enumerate(events):
            assert kind in (1,2,3,4) and 1<=label<=485
            counts['resolve_calls']+=kind==1;counts['clip_calls']+=kind==3
            if kind==4:
                assert mode==1;counts['predicate_calls']+=1
                following=events[index+1] if index+1<len(events) else None
                if label%2==0:assert following==(3,label);counts['predicate_accepts']+=1
                else:assert following!=(3,label);counts['predicate_rejects']+=1
    assert at==len(raw) and event_rows==2*n
    for at in range(0,len(streams['leaves']),212):
        row=streams['leaves'][at:at+212];index,label=struct.unpack_from('<2I',row)
        assert index<2*n and 1<=label<=485 and struct.unpack_from('<I',row,112)[0]==0x201400b
        counts['physics_dispatches']+=bool(struct.unpack_from('<I',row,208)[0]);counts['leaf_records']+=1
    if mode==0:assert counts['predicate_calls']==0
    else:assert counts['predicate_accepts'] and counts['predicate_rejects']
    assert counts['prop_winners'] and counts['physics_dispatches'] and counts['misses'] and counts['startsolid']
    return dict(counts),sorted(winners),sorted(properties)

def main(directory):
    directory=directory.resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2)+'\n')
    guards={}
    def pin(path,expected):
        path=Path(path);assert sha(path)==expected,str(path);guards[str(path)]=expected
    for path,h in PINS.items():pin(path,h)
    live,clip,swept,materials=map(load,(LIVE,CLIP,SWEPT,MATERIAL))
    for name,h in live['source_sha256'].items():pin(ROOT/name,h)
    for path,h in live['guards'].items():pin(path,h)
    for receipt in (live,clip,swept):
        for build in receipt['builds'].values():pin(build['executable'],build['sha256'])
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543
    for name,h in deps.items():pin(ROOT.parent/name,h)
    payload,labels,seeds=corpus(clip,swept,pin);queries=run/'queries.local.bin';queries.write_bytes(payload)
    (run/'query-labels.local.json').write_text(json.dumps(labels,indent=2)+'\n');input_hash=sha(queries)
    assert len(payload)==60*seeds['rows'] and seeds['rows']<=10000
    measured=TEST/'20261128-measured-spawn-hull-contacts/verify-n50vd9lp/results.json'
    pin(measured,'ca22ad25349b4efb441d35312fa9029d828cc678b0467852254f0b92ac38a677');m=load(measured)
    props=run/'native-prop-surfaces.local.bin';props.write_bytes(struct.pack('<79H',*m['native_surface_properties']))
    libraries=run/'libraries';libraries.mkdir()
    for name in ('tier0.dll','vphysics.dll'):
        source=GAME/'bin'/name;pin(source,m['original_sha256'][str(source)]);shutil.copyfile(source,libraries/name);pin(libraries/name,sha(source))
    permutation=measured.parent/'private-permutation.local.bin';pin(permutation,'35e914e111dddaa8e76930d29c4c2f46156130b7f2d00ff7734274cb947adbe6')
    build=subprocess.run(['cmd','/c',str(ROOT/'build_stationary_registered_geometry_batch.cmd'),str(run)],capture_output=True,text=True,timeout=300)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for name in ('x86','x64','asm'):
        log=(run/(name+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={}
    for arch,machine,magic in (('x86',0x14c,0x10b),('x64',0x8664,0x20b)):
        exe=run/('stationary_batch_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
    env=os.environ.copy();env.update(SFM64_SPAWN_QUERIES=str(queries),SFM64_SCENE_MANIFEST=str(TEST/'20261128-static-prop-hull-spatial/verify-mkkm1ila/models.local.txt'),SFM64_SURFACE_MOUNTS=str(measured.parent/'mounts.local.txt'),SFM64_NATIVE_SURFACE_PROPERTIES=str(props),SFM64_STATIC_LIBRARY=str(libraries))
    runs=[];coverage=[];totals=Counter();ray_reference=None;suffixes=('physics','events','enumerated-rays','leaves','registration')
    for material in materials['profiles']:
        for key,hkey in (('owned_input','owned_input_sha256'),('native_table','native_table_sha256')):pin(material[key],material[hkey])
        env.update(SFM64_WORLD_MATERIAL_INPUT=material['owned_input'],SFM64_NATIVE_WORLD_MATERIAL_TABLE=material['native_table'])
        for mode in (0,1):
            env['SFM64_MIXED_ENTITY_PROFILE']=str(mode);reference=None
            for arch in ('x86','x64'):
                for repeat in (1,2):
                    output=run/f"{material['name']}-mode{mode}-{arch}-{repeat}.bin"
                    proc=subprocess.run([builds[arch]['executable'],str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(GAME/'tf_movies/maps/mtt_soldier.bsp'),str(permutation),str(output)],env=env,capture_output=True,text=True,timeout=600)
                    Path(str(output)+'.local.log').write_text(proc.stdout+proc.stderr);assert proc.returncode==0,(arch,mode,repeat,proc.returncode,proc.stdout,proc.stderr,str(output))
                    summary=json.loads(proc.stdout);assert summary['passed'] and summary['cases']==2*seeds['rows'] and summary['face_modes']==2
                    streams={suffix:Path(str(output)+'.owned-'+suffix).read_bytes() for suffix in suffixes}
                    if arch=='x86':
                        for suffix,data in streams.items():assert Path(str(output)+'.native-'+suffix).read_bytes()==data,('complete native stream',suffix,str(output))
                    if reference is None:reference=streams
                    else:assert streams==reference,('architecture/repeat complete streams',arch,mode,repeat,str(output))
                    input_rays=Path(str(output)+'.rays').read_bytes();assert len(input_rays)==2*seeds['rows']*80
                    if ray_reference is None:ray_reference=input_rays
                    else:assert input_rays==ray_reference,('input rays changed across builds/profiles',str(output))
                    for face in (0,1):assert sha(str(output)+'.world-table-'+str(face))==material['native_table_sha256']
                    runs.append(dict(material_profile=material['name'],mode=0 if mode==0 else 3,architecture=arch,repeat=repeat,output=str(output),streams={key:hashlib.sha256(data).hexdigest() for key,data in streams.items()},input_rays_sha256=sha(str(output)+'.rays')))
                    print('PASS stationary batch '+material['name']+' mode='+str(mode)+' '+arch+' repeat='+str(repeat),flush=True)
            counts,winners,properties=inspect(reference,seeds['rows'],mode);totals.update(counts)
            coverage.append(dict(material_profile=material['name'],mode=0 if mode==0 else 3,counts=counts,prop_ordinals=winners,surface_properties=properties))
    assert closure()==frozen and sha(queries)==input_hash and all(sha(path)==h for path,h in guards.items())
    result=dict(status='VERIFIED STATIONARY REGISTERED WORLD PROP CONTACT BATCH',source_sha256=frozen,builds=builds,runs=runs,coverage=coverage,totals=dict(totals),input_seeds=seeds,input_sha256=input_hash,guards=guards,editor_dependencies_unchanged=543,editor_rebuilt=False,artifact_sha256={str(p.relative_to(run)):sha(p) for p in run.rglob('*') if p.is_file()},limits=[
        'Prior authenticated native direct-clip and combined swept outputs select input locations only. All combined stationary geometry expectations come from fresh original x86 executions, compared with independent owned x64.',
        'Actual fixed BSP prop registration, original spatial/outer/world/studio/PHY geometry and modes0/3 are compared; mode3 uses the declared even-label predicate. This does not model actual server dynamic filtering.',
        'Input rays have canonical zero padding in this standalone batch; no sentinel or semantic-field normalization is used. Original server wrapper/caller-padding behavior is separately verified by the accepted live gate.',
        'Material fields are authenticated original/owned prior pipeline results. Resource/cache/list services remain declared fixtures. Live entity/team initialization, dynamic actors, selected benchmark spawn and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),coverage=dict(totals))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
