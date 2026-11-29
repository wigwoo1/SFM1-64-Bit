"""Intact original chooser traversal vs independent owned x64, services explicit."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-real-material-spawn-placement/verify-o3npgmb6/results.json'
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
    for name in ('verify_team_spawn_traversal.py','probe_team_spawn_traversal.cpp','build_team_spawn_traversal.cmd'):visit(ROOT/name)
    return result
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure()
    (run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)=='80b9868cb6f5890509fadbfcab07f116e7c8e085dc86494e571ee52efb0f723c'
    prior=json.loads(PRIOR.read_text());guards={str(PRIOR):sha(PRIOR)}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server_sha=sha(SERVER);assert server_sha==prior['original_sha256'][str(SERVER)]
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(SERVER,run/'native-reference.local.txt',[
        ('complete team spawn traversal',0x10315f80,0x1031607f),
        ('complete game rules spawn eligibility - inspected only',0x102f9b00,0x102f9d1b)])
    p=subprocess.run(['cmd','/c',str(ROOT/'build_team_spawn_traversal.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('traversal_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=60)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            summary=json.loads(p.stdout);assert summary==dict(cases=17185,passed=True),summary
            raw=output.read_bytes()
            if reference is None:reference=raw
            else:assert raw==reference,('native/owned/repeat mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)))
    at=0;cases=hits=relaxed=dirty=0
    while at<len(reference):
        n,cached,policy,zero,dirty_mask,selected,success,events=struct.unpack_from('<8I',reference,at);at+=32
        end=at+events*4;assert end<=len(reference)
        rows=struct.unpack_from('<'+'I'*events,reference,at);i=0
        while i<len(rows):
            kind=rows[i]
            if kind==1:i+=3
            elif kind==2:relaxed+=rows[i+2]==1;i+=4
            elif kind==3:dirty+=1;i+=2
            else:raise AssertionError(('event kind',kind))
        assert i==len(rows);at=end;cases+=1;hits+=success
    assert cases==17185 and relaxed and dirty
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and sha(SERVER)==server_sha
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED BOUNDED ACTUAL TEAM SPAWN TRAVERSAL',cases_per_run=cases,successful=hits,relaxed_predicate_calls=relaxed,dirty_origin_services=dirty,builds=builds,runs=runs,source_sha256=frozen,guards=guards,server_sha256=server_sha,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original chooser10315F80 executes unchanged. Entity-list next lookup, game-rules eligibility and dirty-origin recomputation are declared services; original selector/eligibility/full engine startup are not executed.',
        'All finite stable lists with0..3candidate objects, cached hints, independent normal/relaxed eligibility bits, zero-origin and dirty-origin masks are compared. Actual runtime entity-list/class lookup and mutation/lifetime rules remain unverified.',
        'Eligibility static inspection identifies team comparison, virtual predicate128, dynamic type/disabled3AC, rule bounds, strict occupancy10268120 and relaxed trace10019790 with mask0201400B/group8. These are not implemented or verified by this traversal gate.',
        'Benchmark has supplied spawn origins; real team chooser eligibility, dynamic occupants, actual setters and editor acceptance remain incomplete. No claim of selected benchmark entity.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],cases=cases,receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
