"""Fresh actual native/owned fixed-insertion hull partition ordering.

Native original insertion, complete hull/box query and destructor execute with
normal tier0 allocation/locks and explicit cache-scope/profiling services.
Independent brute membership is a separate check, never an ordering oracle.
"""
import argparse
import ast
from collections import Counter
import hashlib
import json
import math
import random
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from verify_world_engine_swept_hull import ROOT, TEST_ROOT, ENGINE, PINS, sha, f32
from verify_sliding_door_spawn import verify_installed_ranges
from verify_native_spatial_partition import nativeWorldClip, expanded, eligible, intersects

GEOMETRY=TEST_ROOT/'20261128-world-engine-real-static-hull/verify-5_v9wf5o/results.json'
POINT=TEST_ROOT/'20261121-dynamic-spatial-partition/dynamic-zvrct7m2/results.json'
FLAGS=ROOT.parent/'outputs/spatial-ray-flags-20261016/verification-unn8kagu/results.json'
REFERENCE=ROOT.parent/'outputs/native-spatial-partition-20261016/verification-r0u7wtua/results.json'
TIER=ENGINE.parent/'tier0.dll'
TIER_SHA='6c05ae3d1f32e9f943b1ad30005f55ae69ddfad2f00f969b11d0c6d9c7356251'


def closure():
    files={}
    def visit(path):
        path=path.resolve();name=path.relative_to(ROOT).as_posix()
        if name in files:return
        files[name]=sha(path);s=path.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for node in ast.walk(ast.parse(s)):
                names=[a.name for a in node.names] if isinstance(node,ast.Import) else [node.module] if isinstance(node,ast.ImportFrom) and node.module else []
                for name in names:
                    p=ROOT/(name.split('.')[0]+'.py')
                    if p.is_file():visit(p)
    for n in ('verify_spatial_hull_partition.py','probe_native_spatial_hull_partition.cpp','probe_spatial_hull_partition.cpp','build_spatial_hull_partition.cmd','probe_native_spatial_partition.cpp','probe_spatial_point_partition.cpp'):visit(ROOT/n)
    return files


def guards():
    result=[]
    for path in (GEOMETRY,POINT,FLAGS,REFERENCE):
        d=json.loads(path.read_text());builds=list(d.get('builds',{}).values())+d.get('executables',[])
        if 'executable' in d:builds.append(d['executable'])
        for b in builds:assert sha(Path(b.get('executable',b.get('path'))))==b['sha256'],b
        if path==GEOMETRY:assert all(sha(ROOT/n)==h for n,h in d['source_sha256'].items())
        result.append(dict(receipt=str(path),sha256=sha(path),recorded_binaries_unchanged=True))
    # Old point source receipts predate intentional mutation/flag corrections;
    # protect current source through the published editor dependency checkpoint.
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    return result


def ray(start,delta,extent,swept,offset=(0.,0.,0.)):
    out=bytearray(80)
    for at,values in ((0,start),(16,delta),(32,offset),(48,extent)):struct.pack_into('<3f',out,at,*map(f32,values))
    # Distinguishing unused padding must survive actual native query unchanged.
    for at in (12,28,44,60):struct.pack_into('<I',out,at,0xabc00000+at)
    out[68:70]=bytes((0,swept));out[70:80]=bytes(range(10))
    return bytes(out)


def scenarios():
    old=json.loads(REFERENCE.read_text());benchmark=next(s for s in old['scenarios'] if s['scenario']=='benchmark');fixture=Path(benchmark['path'])/'fixture.bin';assert sha(fixture)==benchmark['fixture_sha256']
    b=fixture.read_bytes();n=struct.unpack_from('<I',b)[0];objects=[struct.unpack_from('<QI6f',b,4+i*36) for i in range(n)]
    groups=[('benchmark-boxes',objects)]
    grid=[]
    for i,(position,size) in enumerate((([x,y,z],s) for x,y,z in [(0,0,0),(-256,0,256),(256,-256,0),(1024,1024,-1024),(16384,0,0),(-16384,0,0)] for s in [0.,1.,127.,128.,256.,1024.,4096.])):
        grid.append(((i+1)<<32|0xdecafbad,0x65,*[v-size for v in position],*[v+size for v in position]))
    groups.append(('grid-levels',grid))
    same=[((i+1)<<32|0xdecafbad,mask,-4.,-4.,-4.,4.,4.,4.) for i,mask in enumerate([1,4,32,64,0x65,0x100,0x200,0xffff]*2)]
    groups.append(('same-cell-masks',same))
    rng=random.Random(0x1c28d0);random_objects=[]
    for i in range(128):
        center=[rng.uniform(-16500,16500) for _ in range(3)];ext=[rng.choice([.125,1,127,256,1024,4096]) for _ in range(3)]
        random_objects.append(((i+1)<<32|0x12345678,rng.choice([0,1,4,0x65,0x100,0x200,0xffff]),*[f32(center[a]-ext[a]) for a in range(3)],*[f32(center[a]+ext[a]) for a in range(3)]))
    groups.extend([('random-boxes',random_objects),('empty',[])])
    for label,entries in groups:
        queries=[]
        def add(start,delta,extent,swept=1,mask=0x65,stop=0,tag='directed'):
            raw=ray(start,delta,extent,swept,(.125,-2.75,-41.))
            for coarse in (0,1):queries.append((mask,raw,coarse,stop,tag))
        for p in [-20000.,-16384.,-16383.,-1024.,-256.,-0.,256.,1024.,16383.,16384.,20000.]:
            for extent in [(0.,0.,0.),(.125,2.75,7.0625),(24.,24.,41.),(256.,128.,64.),(1024.,1024.,1024.)]:
                for delta in [(0.,0.,0.),(2048.,0.,0.),(-2048.,0.,0.),(512.,-512.,512.)]:add((p,0.,0.),delta,extent,tag='grid-directed')
                add((p,0.,0.),(4096.,-32.,7.),extent,0,tag='stationary-ignores-delta')
        for start,delta in [((-20000,0,0),(40000,0,0)),((20000,0,0),(-40000,0,0)),((-16512,0,0),(257.03125,0,0)),((16512,0,0),(-257.03125,0,0)),((0,0,0),(1e-20,-0.,0.)),((0,0,0),(-0.,0.,0.))]:
            for extent in [(0.,0.,0.),(24.,24.,41.)]:add(start,delta,extent,tag='world-small-delta')
        for entry in entries:
            box=expanded(entry[2:]);center=[f32((box[a]+box[a+3])*.5) for a in range(3)]
            for swept in (0,1):add(center,(0,0,0),(24,24,41),swept,entry[1],tag='object-center')
            start=center[:];start[0]=f32(box[0]-128);add(start,(f32(box[3]+128-start[0]),0,0),(24,24,41),mask=entry[1],tag='object-cross')
        for _ in range(512):
            start=[rng.uniform(-17000,17000) for _ in range(3)];end=[rng.uniform(-17000,17000) for _ in range(3)];extent=rng.choice([(0,0,0),(24,24,41),(.125,2.75,7.0625),(256,128,64)])
            add(start,[f32(end[a]-start[a]) for a in range(3)],extent,rng.randrange(2),rng.choice([0,1,4,32,64,0x65,0x100,0x200,0xffff]),rng.choice([0,0,1,5]),'random')
        for mask in [0,1,4,32,64,0x65,0x100,0x200,0xffff]:
            for stop in [0,1,2,5,20]:
                for swept in (0,1):add((0,0,0),(256,0,0),(24,24,41),swept,mask,stop,'mask-stop')
        yield label,entries,queries


def wire(entries,queries):
    data=bytearray(struct.pack('<I',len(entries)))
    for e in entries:data+=struct.pack('<QI6f',*e)
    data+=struct.pack('<I',len(queries))
    for mask,raw,coarse,stop,_ in queries:data+=struct.pack('<I',mask)+raw+struct.pack('<2I',coarse,stop)
    return bytes(data)


def parse(data,count,queries):
    assert struct.unpack_from('<I',data)[0]==count
    assert struct.unpack_from('<'+'H'*count,data,4)==tuple(range(count))
    at=4+count*2;assert struct.unpack_from('<I',data,at)[0]==queries;at+=4;rows=[]
    for _ in range(queries):
        n=struct.unpack_from('<I',data,at)[0];at+=4;rows.append(list(struct.unpack_from('<'+'Q'*n,data,at)));at+=8*n
    assert at==len(data);return rows


def membership(entries,query):
    mask,raw,_,stop,_=query;start=list(struct.unpack_from('<3f',raw));delta=list(struct.unpack_from('<3f',raw,16));ext=struct.unpack_from('<3f',raw,48)
    if raw[69]:
        clipped=nativeWorldClip(start+delta)
        if clipped is None:return []
        start,delta=clipped[:3],clipped[3:]
    lo=[max(-16384.,min(16384.,f32(start[a]-ext[a]))) for a in range(3)]
    hi=[max(-16384.,min(16384.,f32(start[a]+ext[a]))) for a in range(3)]
    answer=[]
    for entry in entries:
        if not eligible(entry[1],mask):continue
        box=expanded(entry[2:])
        if raw[69]:
            expanded_box=[f32(box[a]-ext[a]) for a in range(3)]+[f32(box[a+3]+ext[a]) for a in range(3)]
            hit=intersects(expanded_box,start+delta)
        else:hit=all(hi[a]>=box[a] and box[a+3]>=lo[a] for a in range(3))
        if hit:answer.append(entry[0])
    return answer


def main(directory):
    directory=directory.resolve();assert directory.is_relative_to(TEST_ROOT.resolve());directory.mkdir(parents=True,exist_ok=True)
    assert all(sha(p)==h for p,h in PINS.items()) and sha(TIER)==TIER_SHA
    frozen=closure();prior=guards();run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));libs=run/'libraries';libs.mkdir();shutil.copyfile(TIER,libs/'tier0.dll')
    p=subprocess.run(['cmd','/c',str(ROOT/'build_spatial_hull_partition.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,str(run/'build.local.log')
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/f'spatial_hull_partition_{arch}.exe';raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0];assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    records=[];totals=Counter()
    for label,entries,queries in scenarios():
        case=run/label;case.mkdir();fixture=case/'input.bin';fixture.write_bytes(wire(entries,queries));outputs={}
        for arch in ('x86','x64'):
            for repeat in (1,2):
                output=case/f'{arch}-{repeat}.bin';args=[builds[arch]['executable']]
                if arch=='x86':args+=[str(ENGINE),str(libs)]
                p=subprocess.run(args+[str(fixture),str(output)],capture_output=True,text=True,timeout=180);(case/f'{arch}-{repeat}.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(str(case),arch,repeat,p.stdout,p.stderr)
                data=output.read_bytes();stored=Path(str(output)+'.stored-boxes').read_bytes();rows=parse(data,len(entries),len(queries));assert len(stored)==32*len(entries)
                if not outputs:outputs=dict(data=data,stored=stored,rows=rows)
                else:
                    if data!=outputs['data']:
                        diff=next(i for i,(a,b) in enumerate(zip(rows,outputs['rows'])) if a!=b);(case/'difference.local.json').write_text(json.dumps(dict(query=diff,controls=queries[diff][:1]+queries[diff][2:],ray_hex=queries[diff][1].hex(),native=outputs['rows'][diff],owned=rows[diff]),indent=2));raise AssertionError(str(case/'difference.local.json'))
                    assert stored==outputs['stored']
        full={ (q[0],q[1],q[2]):row for q,row in zip(queries,outputs['rows']) if q[3]==0 }
        for index,(q,actual) in enumerate(zip(queries,outputs['rows'])):
            expected=membership(entries,q);stop=q[3];assert len(actual)==len(set(actual))
            if stop:assert len(actual)==min(stop,len(expected)) and set(actual)<=set(expected),(label,index,'membership stop',actual,expected)
            else:assert set(actual)==set(expected),(label,index,'membership',actual,expected)
            if index%2:assert actual==outputs['rows'][index-1],'coarse changes native hull query'
            if stop and (q[0],q[1],q[2]) in full:
                assert actual==full[q[0],q[1],q[2]][:stop]
                totals['exact_early_stop_prefixes']+=1
            totals['order_differs_from_insertion']+=actual!=[e[0] for e in entries if e[0] in set(actual)]
            totals['queries']+=1;totals['callbacks']+=len(actual);totals['stationary' if not q[1][69] else 'swept']+=1;totals['player_hulls']+=struct.unpack_from('<3f',q[1],48)==(24.,24.,41.);totals['zero_delta_swept']+=bool(q[1][69] and struct.unpack_from('<3f',q[1],16)==(0.,0.,0.));totals['mask_zero']+=q[0]==0;totals['early_stop']+=stop>0
        records.append(dict(scenario=label,entities=len(entries),queries=len(queries),fixture_sha256=sha(fixture),ordered_sha256=hashlib.sha256(outputs['data']).hexdigest(),stored_sha256=hashlib.sha256(outputs['stored']).hexdigest(),path=str(case)))
        print('PASS '+label+' queries='+str(len(queries)),flush=True)
    _,spans=verify_installed_ranges(ENGINE,run/'engine-reference.local.txt',[
        ('complete outer query',0x101becf0,0x101bedb0),('complete tree ray dispatch',0x101c2fd0,0x101c32c7),('complete swept hull',0x101c28d0,0x101c2fcf),('complete box query',0x101c3b70,0x101c3e5d),('complete event preparation',0x101be510,0x101be708),('complete starting hull cell',0x101c02b0,0x101c0405),('complete entering hull face',0x101c04e0,0x101c0741),('complete stationary box traversal',0x101c39e0,0x101c3b64),('complete single box cell',0x101bff10,0x101bffec),('complete multi box cell',0x101bfff0,0x101c00fa)])
    assert closure()==frozen and guards()==prior and all(sha(p)==h for p,h in PINS.items()) and sha(TIER)==sha(libs/'tier0.dll')==TIER_SHA
    assert all(sha(b['executable'])==b['sha256'] for b in builds.values())
    assert totals['exact_early_stop_prefixes']>0 and totals['order_differs_from_insertion']>0
    receipt=dict(status='VERIFIED FIXED-INSERTION NATIVE HULL PARTITION ORDER',coverage=dict(totals),scenarios=records,builds=builds,repeats_per_architecture=2,source_sha256=frozen,accepted_guards=prior,verified_spans=spans,original_sha256={**{str(p):h for p,h in PINS.items()},str(TIER):TIER_SHA},originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,
        limits=['Fixed insertion only; mutations, concurrent queries and callbacks changing the partition are not verified for the hull owner.',
                'Actual native allocator/locks/constructor/insertion/query/destructor execute. MDL cache begin/end and disabled profiling are explicit services. No code patches or original byte/table arrays.',
                'Nonray null-transform finite boxes; both swept flag values, full input80-byte immutability, signed zero, ignored startOffset/delta in stationary route, masks, coarse options and early stops.',
                'Prepared registered benchmark boxes and controlled boxes; not original BSP model loading/registration or outer world+prop geometry integration. Independent membership does not establish order; actual native ordered lists do.',
                'Old point source receipts predate intentional corrections. Their exact old executables/receipts are guarded; current point sources are frozen and match the published editor dependency checkpoint. These are preservation guards, not fresh point regressions.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'),coverage=receipt['coverage'])))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('directory',type=Path);main(p.parse_args().directory)
