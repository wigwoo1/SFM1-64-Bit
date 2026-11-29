"""Intact original rule eligibility vs independent owned x64, occupancy services explicit."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-team-spawn-traversal/verify-mtdjb3sj/results.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    result={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in result:return
        result[n]=sha(p)
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(encoding='utf-8-sig'),re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                f=ROOT/(name+'.py')
                if f.is_file():visit(f)
    for name in ('verify_team_spawn_eligibility.py','probe_team_spawn_eligibility.cpp','build_team_spawn_eligibility.cmd'):visit(ROOT/name)
    return result
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure()
    (run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)=='977bbdb76a34bc9117d5acc3c42adcf259b20d806d6503dffddc93a5f0705428'
    prior=json.loads(PRIOR.read_text());guards={str(PRIOR):sha(PRIOR)}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server_sha=sha(SERVER);assert server_sha==prior['server_sha256']
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(SERVER,run/'native-reference.local.txt',[
        ('complete game rules spawn eligibility',0x102f9b00,0x102f9d1b),
        ('team accessor',0x100b6440,0x100b6447),
        ('actual teamspawn virtual predicate',0x10142f50,0x10142f55)])
    assert image.string(0x105eb758+8)=='.?AVCTFTeamSpawn@@'
    assert image.word(0x10500354-4)==0x10571df4
    assert image.word(0x10571df4+12)==0x105eb758 and image.word(0x10571df4+4)==0
    assert image.word(0x10500354+0x128)==0x10142f50
    p=subprocess.run(['cmd','/c',str(ROOT/'build_team_spawn_eligibility.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('eligibility_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=60)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            summary=json.loads(p.stdout);assert summary==dict(cases=21504,passed=True),summary
            raw=output.read_bytes()
            if reference is None:reference=raw
            else:assert raw==reference,('native/owned/repeat mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)))
    at=0;cases=hits=relaxed_calls=dirty_calls=0;strict_calls=actual_predicate_cases=0
    while at<len(reference):
        row=struct.unpack_from('<11I',reference,at);at+=44
        pt,st,pred,typed,disabled,dirty,relaxed,clear,tracecase,success,n=row
        actual_predicate_cases+=pred==2
        end=at+n*4;assert end<=len(reference)
        events=struct.unpack_from('<'+'I'*n,reference,at);i=0
        while i<len(events):
            kind=events[i]
            if kind in (1,3):i+=1
            elif kind==2:i+=2
            elif kind==4:dirty_calls+=1;i+=1
            elif kind==5:strict_calls+=1;i+=7
            elif kind==6:relaxed_calls+=1;i+=7
            elif kind==7:
                assert events[i+7:i+9]==(0x201400b,8);i+=9
            else:raise AssertionError(('event kind',kind))
        assert i==len(events)
        if pt!=st or pred==0 or typed and disabled:assert success==0
        elif not relaxed:assert success==clear
        else:assert success==int(tracecase in (2,10,11,12,13))
        at=end;cases+=1;hits+=success
    assert cases==21504 and strict_calls and relaxed_calls and dirty_calls
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and sha(SERVER)==server_sha
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED BOUNDED ACTUAL TEAM SPAWN ELIGIBILITY',cases_per_run=cases,successful=hits,relaxed_trace_calls=relaxed_calls,strict_occupancy_calls=strict_calls,dirty_origin_services=dirty_calls,actual_predicate_cases=actual_predicate_cases,builds=builds,runs=runs,source_sha256=frozen,guards=guards,server_sha256=server_sha,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original game-rule eligibility102F9B00, original team accessor100B6440 and actual teamspawn virtual128=10142F50 execute unchanged. RTTI/COL/vtable links are checked.',
        'Dynamic type, rule bounds, dirty-origin recomputation, strict occupancy10268120 and relaxed hull trace10019790 are explicit services. Complete request coordinates/mask/group/player exclusion and output/event order are compared, not actual occupant geometry.',
        'Controlled predicate false/true supplements the actual always-true teamspawn implementation. Teams0..3, typed/untypeable, disabled, dirty, both passes, strict result, fractions including NaN/infinities and noncanonical solid bytes are tested.',
        'No actual startup entity list, team assignment, dynamic occupants, full chooser composition, benchmark selected entity or editor integration claim.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],cases=cases,receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
