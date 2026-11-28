"""Actual outer/world/studio/PHY composition with explicit prop placement/order.

Independent outer predictions use immutable native world records. Every clipped
prop is separately replayed through the accepted native studio executable.
No supplied collision answers execute inside the new native prop route.
"""
import argparse
import ast
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from verify_engine_hull_trace import prediction
from verify_world_engine_mixed_hull import guards as mixed_guards, world_trace, RAY_SHA
from verify_world_engine_swept_hull import ROOT, TEST_ROOT, selected_public_rows, sha, f32, ENGINE, BSP, PINS, PERM_SHA
from verify_engine_studio_hull_clip import guards as studio_guards
from verify_physics_hull_ray_preparation import BASE, LIBRARY_SHA

STUDIO=TEST_ROOT/'20261128-engine-studio-hull-clip/verify-gi708d61/results.json'
MIXED=TEST_ROOT/'20261128-world-engine-mixed-hull/verify-4p451lcw/results.json'
MODELS=('models/props_2fort/miningcrate001.mdl','models/props_2fort/chimney003.mdl')


def closure():
    files={}
    def visit(path):
        path=path.resolve();name=path.relative_to(ROOT).as_posix()
        if name in files:return
        files[name]=sha(path);text=path.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for node in ast.walk(ast.parse(text)):
                modules=[a.name for a in node.names] if isinstance(node,ast.Import) else [node.module] if isinstance(node,ast.ImportFrom) and node.module else []
                for module in modules:
                    local=ROOT/(module.split('.')[0]+'.py')
                    if local.is_file():visit(local)
    for name in ('verify_world_engine_real_static_hull.py','probe_world_engine_real_static_hull.cpp','build_world_engine_real_static_hull.cmd','x64_fsin_cos.asm'):visit(ROOT/name)
    return files


def guards():
    result=mixed_guards()+studio_guards()
    for path in (STUDIO,MIXED):
        old=json.loads(path.read_text())
        assert all(sha(ROOT/n)==h for n,h in old['source_sha256'].items())
        assert all(sha(b['executable'])==b['sha256'] for b in old['builds'].values())
        result.append(dict(receipt=str(path),sha256=sha(path),source_and_binary_hashes_unchanged=True))
    return result


def run_process(args,log,env=None):
    p=subprocess.run([str(x) for x in args],capture_output=True,text=True,env=env,timeout=240)
    log.write_text(p.stdout+p.stderr)
    assert p.returncode==0,(p.returncode,str(log),p.stdout,p.stderr)
    return p


def original_worlds():
    halves,_=selected_public_rows();rows=[];queries=[]
    for _,values in halves:
        for original,query in values:
            result=bytearray(world_trace(original))
            # New fixture binds the engine default property to its normal zero.
            # Geometry/material-specific bindings are otherwise unchanged.
            if struct.unpack_from('<H',result,68)[0]==0x3344:
                assert struct.unpack_from('<Q',result,60)[0]==0
                result[68:70]=bytes(2)
            rows.append(bytes(result));queries.append(query)
    return rows,queries


def leaves(data):
    assert len(data)%212==0
    result={}
    for at in range(0,len(data),212):
        row=data[at:at+212];case,id=struct.unpack_from('<2I',row)
        assert case<9632 and 1<=id<=3 and (case,id) not in result
        result[case,id]=row
    return result


def predict(profile,rays,leaf_data,mdl):
    assert len(rays)==9632*80 and hashlib.sha256(rays).hexdigest()==RAY_SHA
    world,queries=original_worlds();clips=leaves(leaf_data);out=[];event_data=[];enumerated=[];coverage=Counter();outer=Counter();used=set()
    lo=struct.unpack_from('<3f',mdl,104);hi=struct.unpack_from('<3f',mdl,116)
    center=[f32(f32(lo[a]+hi[a])*.5) for a in range(3)]
    mode=3 if profile==1 else 0
    for case,(w,q) in enumerate(zip(world,queries)):
        ray=rays[case*80:(case+1)*80];mask=q['mask']&~0x40000000
        _,short=prediction(ray,mode,1,w,[],Counter())
        candidates=[]
        for id in range(1,4):
            row=clips.get((case,id))
            if row:
                assert row[8:88]==short
                scale=(8. if id==3 else .25) if profile==3 else (8. if id==3 else 0.) if profile==2 else (.25 if id==1 else .65 if id==2 else 8.)
                original_center=struct.unpack_from('<3f',ray);delta=struct.unpack_from('<3f',ray,16)
                origin=[f32(f32(original_center[a]+f32(delta[a]*f32(scale)))-center[a]) for a in range(3)]
                if id==3:origin=[f32(x+4096.) for x in origin]
                angles=(0.,90. if profile==0 and id==2 else 0.,0.)
                assert row[88:112]==struct.pack('<6f',*origin,*angles)
                assert struct.unpack_from('<I',row,112)[0]==mask
                trace=row[116:208];dispatch=struct.unpack_from('<I',row,208)[0]
                content=struct.unpack_from('<I',mdl,332)[0]
                assert dispatch==bool(mask&content)
                hit=struct.unpack_from('<f',trace,44)[0]<1 or trace[54] or trace[55]
                if hit:
                    assert struct.unpack_from('<QIIHHQI',trace,60)==(2**64-1,0x7100+id,0,0,0,0x3333000000000001,id+1)
                coverage['leaf_hits']+=bool(hit);coverage['leaf_startsolid']+=bool(trace[55]);coverage['leaf_allsolid']+=bool(trace[54]);coverage['physics_dispatches']+=dispatch
                coverage['filtered_contents_leaves']+=not dispatch
            else:trace=bytes(92)
            candidates.append((0x40000000+id,trace))
        framed,expected_ray=prediction(ray,mode,1,w,candidates,outer);payload=framed[4:];trace=payload[:92];events=payload[116:]
        count=struct.unpack_from('<I',events)[0];calls=[struct.unpack_from('<2I',events,4+8*i) for i in range(count)]
        for kind,id in calls:
            if kind==3:assert (case,id) in clips;used.add((case,id))
        out.append(trace);event_data.append(events);enumerated.append(expected_ray)
        entity=struct.unpack_from('<Q',trace,80)[0];hitbox=struct.unpack_from('<I',trace,88)[0]
        coverage['prop_winners']+=bool(hitbox);coverage['world_winners']+=bool(entity and not hitbox);coverage['misses']+=not entity
        coverage['world_startsolid_early_returns']+=bool(w[55]);coverage['zero_masks']+=mask==0;coverage['player_hulls']+=q['variant']==1
        a=clips.get((case,1));b=clips.get((case,2))
        if a and b:
            x=a[116:208];y=b[116:208]
            tied=x[44:48]==y[44:48] and struct.unpack_from('<f',x,44)[0]<1
            coverage['equal_prop_fractions']+=tied
            if tied and not (x[54] or x[55] or y[54] or y[55]):
                assert hitbox==2
                coverage['nonsolid_ties_keep_first']+=1
    assert used==set(clips)
    assert coverage['world_winners'] and coverage['prop_winners'] and coverage['misses'] and coverage['player_hulls']
    assert coverage['leaf_hits'] and coverage['filtered_contents_leaves'] and outer['clipped'] and outer['early_returns']
    if profile==1:assert outer['filtered'] and outer['predicates']
    else:assert outer['static_predicate_bypass'] and not outer['predicates']
    if profile==3:assert coverage['nonsolid_ties_keep_first']>0
    if profile==2:assert coverage['leaf_startsolid'] and coverage['leaf_allsolid'] and outer['allsolid_stops']
    return dict(physics=b''.join(out),events=b''.join(event_data),enumerated=b''.join(enumerated),coverage=dict(coverage),outer=dict(outer))


def check(path,expected):
    actual=path.read_bytes()
    assert actual==expected,(str(path),len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
    return sha(path)


def main(directory):
    directory=directory.resolve();assert directory.is_relative_to(TEST_ROOT.resolve());directory.mkdir(parents=True,exist_ok=True)
    frozen=closure();accepted=guards();originals={str(p):h for p,h in PINS.items()};base=json.loads(BASE.read_text());studio=json.loads(STUDIO.read_text())
    models=[next(m for m in base['models'] if m['model']==name) for name in MODELS]
    for model in models:
        for kind in ('phy','mdl'):originals[model[kind]]=model[kind+'_sha256']
    for lib in base['libraries']:originals[lib['source']]=lib['sha256'];assert lib['sha256']==LIBRARY_SHA[Path(lib['source']).name.lower()]
    assert all(sha(p)==h for p,h in originals.items())
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    libs=run/'libraries';libs.mkdir()
    for lib in base['libraries']:shutil.copyfile(lib['source'],libs/Path(lib['source']).name)
    from pe_image import Image
    image=Image(ENGINE);raw=ENGINE.read_bytes();at=image.offset(0x104129b0);permutation=run/'private-permutation.bin';permutation.write_bytes(raw[at:at+1024]);assert sha(permutation)==PERM_SHA
    run_process(['cmd','/c',ROOT/'build_world_engine_real_static_hull.cmd',run],run/'build.local.log')
    builds={}
    for arch,machine,magic in (('x86',0x14c,0x10b),('x64',0x8664,0x20b)):
        log=(run/f'{arch}-build.log').read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/f'world_engine_real_static_hull_{arch}.exe';data=exe.read_bytes();pe=struct.unpack_from('<I',data,60)[0]
        assert data[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',data,pe+4)[0]==machine and struct.unpack_from('<H',data,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),warnings=0,machine=hex(machine),optional_header_magic=hex(magic),floating_point="/fp:strict")
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    results=[]
    for mi,model in enumerate(models):
        mdl=Path(model['mdl']).read_bytes();reference={}
        for profile in range(4):
            env=os.environ.copy();env.update(SFM64_STATIC_PHY=model['phy'],SFM64_STATIC_MDL=model['mdl'],SFM64_STATIC_LIBRARY=str(libs),SFM64_MIXED_ENTITY_PROFILE=str(profile))
            for arch in ('x86','x64'):
                for repeat in (1,2):
                    output=run/f'model{mi}-profile{profile}-{arch}-{repeat}.bin'
                    proc=run_process([builds[arch]['executable'],ENGINE if arch=='x86' else '-',BSP,permutation,output],Path(str(output)+'.log'),env)
                    counts=json.loads(proc.stdout);assert counts['cases']==9632 and counts['finish_cases']==36
                    rays=Path(str(output)+'.rays').read_bytes();leaf_bytes=Path(str(output)+'.owned-leaves').read_bytes()
                    if arch=='x86':
                        check(Path(str(output)+'.native-leaves'),leaf_bytes)
                        if repeat==1:
                            # Independent accepted native studio executable replays the
                            # exact shortened rays/poses; its client annotation uses the
                            # same explicit world identity as the new server binding.
                            entries=list(leaves(leaf_bytes).values());queries=[]
                            for row in entries:
                                id=struct.unpack_from('<I',row,4)[0];mask=struct.unpack_from('<I',row,112)[0]
                                queries.append(row[8:112]+struct.pack('<5IQ',mask,0,0,0x40000000+id,0x7100+id,0x3333000000000001))
                            qfile=Path(str(output)+'.replay-queries');qfile.write_bytes(b''.join(queries));replay=Path(str(output)+'.replay')
                            run_process([studio['builds']['x86']['executable'],ENGINE,libs,model['phy'],model['mdl'],qfile,replay],Path(str(replay)+'.log'))
                            check(replay,b''.join(row[116:208] for row in entries))
                            reference[profile]=dict(leaves=leaf_bytes,predicted=predict(profile,rays,leaf_bytes,mdl),replay_sha256=sha(replay))
                    assert profile in reference;ref=reference[profile];assert leaf_bytes==ref['leaves']
                    expected=ref['predicted'];hashes={}
                    for suffix,key in (('physics','physics'),('events','events'),('enumerated-rays','enumerated')):
                        hashes[key]=check(Path(str(output)+'.owned-'+suffix),expected[key])
                        if arch=='x86':check(Path(str(output)+'.native-'+suffix),expected[key])
                        else:assert Path(str(output)+'.native-'+suffix).stat().st_size==0
                    assert hashlib.sha256(rays).hexdigest()==RAY_SHA
                    results.append(dict(model=model['model'],profile=profile,architecture=arch,repeat=repeat,hashes=hashes,leaf_sha256=sha(Path(str(output)+'.owned-leaves')),independent_studio_replay_sha256=ref['replay_sha256'],coverage=expected['coverage'],outer=expected['outer']))
    assert closure()==frozen and guards()==accepted and all(sha(p)==h for p,h in originals.items())
    assert all(sha(b["executable"])==b["sha256"] for b in builds.values())
    for lib in base['libraries']:assert sha(libs/Path(lib['source']).name)==lib['sha256']
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED REAL STATIC STUDIO HULLS WITH PREPARED WORLD AND OUTER TRACE',cases_per_profile=9632,models=MODELS,profiles=4,repeats_per_architecture=2,builds=builds,runs=results,source_sha256=frozen,accepted_guards=accepted,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,
        limits=['Mode0/3 swept nonray axis-aligned hulls; actual loose one-solid MDL/PHY. All model/cache/pose/partition/world storage/material bindings are explicit fixtures.',
                'Three instances of one pinned asset per run, placed relative to each input ray as controlled geometry. This is not actual BSP prop population or native spatial partition ordering.',
                'Server annotation uses world-record flag4/entity; separate accepted client-annotation replay binds that same world identity. Equivalence of unbound client/server services is not inferred.',
                'Mask hitbox bit is excluded; BSP geometry has no hitbox contents. Default engine/world surface property is explicitly zero; other benchmark material bindings stay supplied.',
                'Fresh scratch, identity/null query transforms, available caches only. Dynamic geometry, transforms, production resource lifetime, spawn and editor integration remain unverified. Preservation guards are not rerun regressions.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'),distinct_queries=9632*4*len(MODELS))))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
