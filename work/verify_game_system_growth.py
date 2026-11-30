"""Original per-frame root construction, startup drain and full root retirement."""
import argparse,hashlib,itertools,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-game-system-ownership/verify-jrqi3j7d/results.json'
PIN='99f78d21bbc5dd6109b81e27e635d9b7c04846177dd20ca9169f95fd015cadee'
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p);s=p.read_text()
        for n in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/n)
        if p.suffix=='.py':
            for n in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(n+'.py')).is_file():visit(ROOT/(n+'.py'))
    for n in ('verify_game_system_growth.py','probe_game_system_growth.cpp','build_game_system_growth.cmd'):visit(ROOT/n)
    return out
def expected(case):
    total=(5,9,17)[case//6];immediate=(case//3)%2;policy=case%3;marker=0xa5a5a5a5
    remain=list(range(total));removal=[]
    while remain:removal.append(remain.pop(0 if policy==0 else -1 if policy==1 else len(remain)//2))
    slots=[marker]*4;capacity=4;count=0;stage=[0]*total;nexts=[marker]*total;names=[0]*total;head=0;started=immediate;events=[]
    out=bytearray(struct.pack('<3I',total,immediate,policy))
    def append(id):
        nonlocal capacity,count
        if count==capacity:slots.extend([marker]*capacity);capacity*=2
        slots[count]=id;count+=1
    def snap():
        wire=[count,capacity,count,capacity,started,head]+slots+slots
        for i in range(total):wire.extend([stage[i],nexts[i],names[i]])
        out.extend(struct.pack('<I',len(wire)));out.extend(struct.pack('<'+'I'*len(wire),*wire));out.extend(struct.pack('<I',len(events)));out.extend(struct.pack('<'+'I'*len(events),*events))
    for i in range(total):
        stage[i]=1;names[i]=i+1
        if immediate:append(i+1)
        else:nexts[i]=head;head=i+1
        snap()
    snap()
    if not immediate:
        for i in range(total,0,-1):append(i)
        started=1;events=list(range(4))*total
    snap()
    for i in removal:
        stage[i]=2;at=slots[:count].index(i+1)
        for j in range(at,count-1):slots[j]=slots[j+1]
        count-=1;snap()
    return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for p,h in prior['source_sha256'].items():guards[str(ROOT/p)]=h
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete vector growth normal and overflow code',0x1012fbf0,0x1012fc80),
        ('actual per-frame root constructor',0x101639f0,0x10163a31),('actual root destructor',0x10163640,0x101636d2),
        ('complete active registration',0x101636e0,0x101637cf),('complete deferred drain and startup',0x101637d0,0x10163927),
        ('complete stable removal',0x1013d120,0x1013d182),('primary collection initializer',0x1041dc50,0x1041dc80),
        ('secondary collection initializer',0x1041dc80,0x1041dcb0),('actual RTTI cast',0x103eb9c7,0x103ebb07)])
    for vt,name in [(0x1049cc34,'.?AVCAutoGameSystemPerFrame@@'),(0x1044666c,'.?AVIGameSystemPerFrame@@')]:
        loc=image.word(vt-4);assert image.string(image.word(loc+12)+8)==name
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    p=subprocess.run(['cmd','/c',str(ROOT/'build_game_system_growth.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build failed: inspect logs'
    builds={};runs=[];reference={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('game_system_growth_'+arch+'.exe');data=exe.read_bytes();pe=struct.unpack_from('<I',data,60)[0]
        assert struct.unpack_from('<H',data,pe+4)[0]==machine and struct.unpack_from('<H',data,pe+24)[0]==magic
        assert b'asInvoker' in data and struct.unpack_from('<I' if arch=='x86' else '<Q',data,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),warnings=0,machine=hex(machine),optional_magic=hex(magic))
        for repeat in (1,2):
            for case in range(18):
                output=run/f'{arch}-{repeat}-{case}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output),str(case)],capture_output=True,text=True,timeout=30)
                (run/f'{arch}-{repeat}-{case}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,case,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(cases=1,passed=True);actual=output.read_bytes();want=expected(case);assert actual==want,(arch,repeat,case,'independent expected state')
                if case not in reference:reference[case]=actual
                assert actual==reference[case]
                runs.append(dict(architecture=arch,repeat=repeat,case=case,output=str(output),sha256=sha(output)))
            print('PASS '+arch+' repeat='+str(repeat)+' 18 scenarios',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED GROWING PER-FRAME GAME-SYSTEM COLLECTIONS',cases_per_architecture_repeat=18,process_runs=72,constructed_objects=744,retirements=744,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Original root constructor, RTTI, deferred drain, registration, growth1012FBF0, stable removal and full destructor execute unmodified. Eighteen5/9/17-object scenarios cover capacity4->8->16->32 in both vectors, immediate/deferred startup, front/back/middle retirement, two repetitions per architecture and independent full snapshot predictions.',
        'Original initializer allocates4entries; original growth updates capacity before allocatorvirtual0C reallocation and keeps contents. Owned reuses growRecoveredStorageCandidate normal nonoverflow rule with initial8, typed native-width pointers and guarded moving allocation. Full inactive tails and uninitialized marker entries compare separately from native pointer identity.',
        'Successful retained storage only; negative/external growth, positive fixed growBy, zero-capacity first growth, numeric overflow and allocator failure paths not executed in this gate. The original complete growth body is authenticated but excluded branches are not claimed tested.',
        'Allocator, atexit and void timing services remain explicit fixtures. Root per-frame head48 remains retained after startup; no second drain/retire-before-startup/concurrency or complete rules-engine startup claim. Full image/code checked during retirement, objects/storage guards and balanced release checked. Editor dependencies unchanged; original installation read-only; no GUI or publication.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
