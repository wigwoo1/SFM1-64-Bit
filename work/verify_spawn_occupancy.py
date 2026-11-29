"""Intact original strict occupancy vs independent owned x64; trace service explicit."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-team-spawn-eligibility/verify-x3qmdfzb/results.json'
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
    for name in ('verify_spawn_occupancy.py','probe_spawn_occupancy.cpp','build_spawn_occupancy.cmd'):visit(ROOT/name)
    return result
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure()
    (run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)=='5fe58c9f3bea00ffaa904544c3b13f0cffa2995614136010fa2a4ea9820a45e4'
    prior=json.loads(PRIOR.read_text());guards={str(PRIOR):sha(PRIOR)}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server_sha=sha(SERVER);assert server_sha==prior['server_sha256']
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(SERVER,run/'native-reference.local.txt',[
        ('complete strict occupancy',0x10268120,0x10268234),
        ('actual player virtual mask',0x101b9f60,0x101b9f66)])
    assert image.word(0x10444f40)==0x3f000000 and image.word(0x10445660)==0x80000000
    assert image.word(0x1050eaac+0x2b4)==0x101b9f60
    p=subprocess.run(['cmd','/c',str(ROOT/'build_spawn_occupancy.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('occupancy_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=60)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            summary=json.loads(p.stdout);assert summary==dict(cases=14784,passed=True),summary
            raw=output.read_bytes()
            if reference is None:reference=raw
            else:assert raw==reference,('native/owned/repeat mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)))
    at=0;cases=hits=0;mask_callbacks=actual_mask_cases=null_player_cases=0
    while at<len(reference):
        box,mode,tracecase,success,n=struct.unpack_from('<5I',reference,at);at+=20
        end=at+n*4;assert end<=len(reference)
        events=struct.unpack_from('<'+'I'*n,reference,at);i=0
        if mode in (1,2):assert events[0]==1;i=1;mask_callbacks+=1
        assert events[i]==2 and len(events)==i+16
        assert events[i+1:i+4]==events[i+4:i+7]
        wanted_mask={0:0x200400b,1:0,2:0xfedcba98,3:0x201400b}[mode]
        assert events[-3:]==(wanted_mask,int(mode!=0),0)
        assert success==int(tracecase in (2,10,11,12,13))
        actual_mask_cases+=mode==3;null_player_cases+=mode==0
        at=end;cases+=1;hits+=success
    assert cases==14784 and actual_mask_cases==null_player_cases==3696
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and sha(SERVER)==server_sha
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED ACTUAL STRICT SPAWN OCCUPANCY REQUESTS',cases_per_run=cases,successful=hits,mask_callbacks=mask_callbacks,actual_player_mask_cases=actual_mask_cases,null_player_cases=null_player_cases,builds=builds,runs=runs,source_sha256=frozen,guards=guards,server_sha256=server_sha,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original strict occupancy10268120 and actual player mask101B9F60 execute unchanged. Original trace wrapper10019790 remains a declared callback with complete semantic request capture.',
        '264 deterministic ordered finite box pairs include signed-zero, subnormal, cancellation and large coordinates. Four player/mask profiles and14trace responses compare output and exact float bits of every trace argument twice per architecture.',
        'Actual collision/filter/dynamic population, full chooser/eligibility composition and initialized runtime entity/cache state remain unverified. This tests request preparation and acceptance policy, not occupant geometry or benchmark selected entity.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],cases=cases,receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
