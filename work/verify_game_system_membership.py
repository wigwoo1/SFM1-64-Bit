"""Original per-frame root construction, startup drain and full root retirement."""
import argparse,hashlib,itertools,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-rules-lifetime/audit-meqwm8i5/results.json'
PIN='3a9b75bfa7284112b6e2d901b0fba17553511dc56700c4954b4811c0555f49d2'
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
    for n in ('verify_game_system_membership.py','probe_game_system_membership.cpp','build_game_system_membership.cmd'):visit(ROOT/n)
    return out
def expected(case):
    order=list(itertools.permutations(range(3)))[case//2];immediate=case%2;marker=0xa5a5a5a5
    slots=([1,2,3] if immediate else [])+[marker]*(1 if immediate else 4);count=3 if immediate else 0;stage=[1]*3
    head=0 if immediate else 3;nexts=[marker]*3 if immediate else [0,1,2];started=immediate;events=[]
    out=bytearray(struct.pack('<4I',immediate,*order))
    def snap():
        wire=[0]*28;wire[:7]=[count,started,head,*slots]
        for i in range(3):wire[7+4*i:11+4*i]=[stage[i],nexts[i],i+1,marker]
        wire[19]=len(events);wire[20]=count;wire[21:25]=slots
        return struct.pack('<28I',*wire)+struct.pack('<'+'I'*len(events),*events)
    out+=snap()
    if not immediate:slots=[3,2,1,marker];count=3;started=1;events=[0,1,2,3]*3
    out+=snap()
    for i in order:
        stage[i]=2;at=slots.index(i+1,0,count)
        for j in range(at,count-1):slots[j]=slots[j+1]
        count-=1;out+=snap()
    return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for p,h in prior['source_sha256'].items():guards[str(ROOT/p)]=h
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('actual per-frame root constructor',0x101639f0,0x10163a31),('actual root destructor',0x10163640,0x101636d2),
        ('complete active registration',0x101636e0,0x101637cf),('complete deferred drain and startup',0x101637d0,0x10163927),
        ('complete stable removal',0x1013d120,0x1013d182),('primary collection initializer',0x1041dc50,0x1041dc80),
        ('secondary collection initializer',0x1041dc80,0x1041dcb0),('actual RTTI cast',0x103eb9c7,0x103ebb07)])
    for vt,name in [(0x1049cc34,'.?AVCAutoGameSystemPerFrame@@'),(0x1044666c,'.?AVIGameSystemPerFrame@@')]:
        loc=image.word(vt-4);assert image.string(image.word(loc+12)+8)==name
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    p=subprocess.run(['cmd','/c',str(ROOT/'build_game_system_membership.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build failed: inspect logs'
    builds={};runs=[];reference={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('game_system_membership_'+arch+'.exe');data=exe.read_bytes();pe=struct.unpack_from('<I',data,60)[0]
        assert struct.unpack_from('<H',data,pe+4)[0]==machine and struct.unpack_from('<H',data,pe+24)[0]==magic
        assert b'asInvoker' in data and struct.unpack_from('<I' if arch=='x86' else '<Q',data,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),warnings=0,machine=hex(machine),optional_magic=hex(magic))
        for repeat in (1,2):
            for case in range(12):
                output=run/f'{arch}-{repeat}-{case}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output),str(case)],capture_output=True,text=True,timeout=30)
                (run/f'{arch}-{repeat}-{case}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,case,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(cases=1,passed=True);actual=output.read_bytes();want=expected(case);assert actual==want,(arch,repeat,case,'independent expected state')
                if case not in reference:reference[case]=actual
                assert actual==reference[case]
                runs.append(dict(architecture=arch,repeat=repeat,case=case,output=str(output),sha256=sha(output)))
            print('PASS '+arch+' repeat='+str(repeat)+' 12 scenarios',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED BOUNDED PER-FRAME GAME-SYSTEM MEMBERSHIP',cases_per_architecture_repeat=12,process_runs=48,constructed_objects=144,retirements=144,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual root constructor, active registration, RTTI casts, deferred drain, stable removal and root destructor execute. No RTTI, membership, removal or startup-return answer is intercepted. This root is CAutoGameSystemPerFrame and belongs to both collections.',
        'Each scenario starts a fresh process/private image; real collection initializers allocate retained four-slot arrays once, real global collection destructors free them after actual object retirement. Allocator and atexit registration services are declared. Three objects fit initial capacity; growth/failure not covered.',
        'Deferred startup uses genuine root virtual4 success method. A declared timing-only receiver observes void calls C4/74/78/C8 without providing membership/results. The ordinary/per-frame deferred root head48 remains retained after startup exactly as original; it must never be traversed again after object retirement. Second drain, deferred destruction before startup, other system classes/listener semantics and concurrency excluded.',
        'Owned logical identity/name/next bindings keep native64 pointers above4GiB; comparison wire is separate. All primary/secondary active and inactive slots, object fields and guards, callback order and unrelated retirement image bytes checked. Not a complete owned original C++ ABI.',
        'Setup findings: first preflight assumed this root was not per-frame; actual RTTI corrected domain. Second preflight reused static initializer after final global destruction, whose capacity had been cleared; fresh process per lifecycle avoids artificial static reinitialization. These were fixture assumptions, not repaired original code.',
        'Full rules constructors, real global startup services, engine/world lifetime, derived Spawn and editor integration remain incomplete. No editor rebuild/dependency change, GUI, original installation writes or publication.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
