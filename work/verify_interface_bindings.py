"""Actual interface binding/history with two real filesystem providers.

Native code implements the generic binding algorithm, not the original
asynchronous/queued interfaces. Native test-only borrowed facet identities are
fixtures and are never integrated into the editor or claimed as those APIs.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-trace2/verify-imm_mt60/results.json'
PIN='b3a6f2df20af9ccf91cdb523e5949221e48448b797c688783d9b74378f83856b'
EXPOSED=['VFileSystem017','VNewAsyncFileSystem001','QueuedLoaderVersion001']
# Each entry is (connect,list of actual provider factories), or a disconnect.
PROFILES=[[(1,[0,1]),(1,[1,0]),(1,[1]),(0,[]),(0,[]),(0,[]),(1,[1,0]),(0,[])],
 [(1,[]),(1,[0]),(1,[1,0]),(0,[]),(0,[]),(0,[]),(1,[0,1]),(0,[]),(1,[]),(1,[]),(0,[]),(0,[]),(1,[0]),(1,[1]),(0,[]),(0,[])]]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return uint(len(b))+b
def oracle(names,operations):
    depth=0;history=[];cells=[0]*56;out=bytearray();steps=queries=0;events=[]
    def snapshot():
        nonlocal out,steps
        out+=uint(steps,depth,len(history),*cells)
        for index,tag in history:out+=uint(index,tag)
        out+=uint(len(events))
        for provider,name in events:out+=uint(provider)+text(name)
        steps+=1;events.clear()
    snapshot()
    for connect,factories in operations:
        if connect:
            initial=not history
            for provider in factories:
                for index,name in enumerate(names):
                    if initial and cells[index]:continue
                    events.append((provider,name));queries+=1
                    cells[index]=provider*3+EXPOSED.index(name)+1 if name in EXPOSED else 0
                    if cells[index] and all(row[0]!=index for row in history):history.append((index,depth))
            depth+=1
        else:
            assert depth>0;depth-=1
            for index,tag in history:
                if tag==depth:cells[index]=0
        snapshot()
    assert depth==0 and cells==[0]*56 and len(history)==3
    return bytes(out),dict(states=steps,queries=queries,retained_history=history)
def authenticate(run):
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-interface-binding.local.txt',[
      ('whole real acquisition adapter',0x10261cf0,0x10261cf9),('whole real binding worker',0x102395f0,0x10239739),
      ('whole real disconnection adapter',0x10261d00,0x10261d05),('whole real disconnection worker',0x10239740,0x1023977d),
      ('whole resource helper distinct from interface binding',0x10269670,0x102696ba),('whole empty third Connect stage',0x10043910,0x10043911)])
    transfer(im,0x10261cf4,0x102395f0);transfer(im,0x10261d00,0x10239740)
    rows=[dict(name=im.string(im.word(at)),cell=im.word(at+4)) for at in range(0x1040e8e8,0x1040eaa8,8)]
    assert len(rows)==56 and len({r['cell'] for r in rows})==56
    assert [r['name'] for r in rows if r['name'] in EXPOSED]==EXPOSED
    return [r['name'] for r in rows],dict(spans=spans,catalog=rows,scope='whole real binding and disconnect with actual factories;not full engine Connect,resource helper or map startup;native borrowed facet identities are test fixtures,not async/queued implementations')
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in prior['builds'].values():protected[b['executable']]=b['sha256']
    def visit(p):
        p=Path(p).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.cpp','.h'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['source_interface_bindings_candidate.h','probe_interface_bindings.cpp','build_interface_bindings.cmd','verify_interface_bindings.py']:visit(ROOT/'work'/name)
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:protected[str(GAME/name)]=sha(GAME/name)
    for p,h in protected.items():assert sha(p)==h,p
    names,evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll']:shutil.copyfile(GAME/name,libs/name);protected[str(libs/name)]=sha(GAME/name)
    mount=run/'mount';mount.mkdir()
    for id,name in enumerate(['a','b']):
        d=mount/name;d.mkdir();p=d/'filesystem_stdio.dll';shutil.copyfile(GAME/'filesystem_stdio.dll',p);protected[str(p)]=sha(p)
        p=d/'service.txt';p.write_bytes(('owned filesystem '+('B' if id else 'A')+'\n').encode());protected[str(p)]=sha(p)
    fixture=run/'fixture.bin';data=uint(56)+b''.join(text(name) for name in names)
    for operations in PROFILES:
        data+=uint(len(operations))
        for connect,factories in operations:data+=uint(connect,len(factories),*factories)
    fixture.write_bytes(data);protected[str(fixture)]=sha(fixture)
    expected=[oracle(names,p) for p in PROFILES]
    for i,(wire,_) in enumerate(expected):(run/f'expected-{i}.bin').write_bytes(wire)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_interface_bindings.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('interface_bindings_'+arch+'.exe');digest=verify_pe(exe,machine,magic);imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'])
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for profile,(want,details) in enumerate(expected):
            for repeat in range(2):
                wire=run/f'{arch}-{profile}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(fixture),str(wire),str(mount),str(profile)]
                p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000);(run/f'{arch}-{profile}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{profile}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(passed=True,profile=profile,states=details['states']);actual=wire.read_bytes()
                if actual!=want:raise AssertionError((arch,profile,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
                runs.append(dict(architecture=arch,profile=profile,repeat=repeat,bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} profile{profile} repeat{repeat}: {details}',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for b in builds.values():assert sha(b['executable'])==b['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_REAL_INTERFACE_ACQUISITION_AND_NATIVE64_BINDING_HISTORY',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=[dict(**detail,bytes=len(wire),sha256=hashlib.sha256(wire).hexdigest()) for wire,detail in expected],editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['real engine binding adapter/worker/disconnect execute on actual initially empty56catalog cells with two independent normally loaded private filesystem providers;all calls forward to real factories with null status;no runtime10643F20 assignment or fabricated original interface answers',
      'full alias roles,persistent history/cell identities/first-acquisition phase,exact factory query ordering,first-connect null-only versus later unconditional overwrite,balanced/repeated/zero-factory connections and generation-based cleanup match independent Python and native binding authority',
      'actual acquired original filesystem primary interfaces read unchanged disposable bytes from two different roots at every state;native fixture reads same authored files and preserves fullwidth borrowed context/facet identities;this is not native async/queued API equivalence',
      'every original engine byte outside independently specified retained history unchanged after real CRT retirement;all engine/provider code unchanged,selected allocations balanced;fresh strict x86/x64 zero warnings,eight repeated profile runs,543editor dependencies unchanged'],
      limitations=['native fixture facet identities are test-only borrowed resources;VNewAsyncFileSystem001/QueuedLoaderVersion001 APIs are NOT implemented or executed by the native application;only generic binding semantics and ownership are newly implemented',
      'actual resource helper10269670,full engine Connect101CDFC0/runtime10643F20 binding,production provider readiness/teardown,filesystem startup/tracking selection,whole map-name/server/entity/world/editor workflows remain pending;no original process/GUI interaction or installation writes'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
