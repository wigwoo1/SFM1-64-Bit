"""Composed intact original spawn policies vs independent owned x64; final services explicit."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-spawn-occupancy/verify-76ccriau/results.json'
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
    for name in ('verify_spawn_selection_composition.py','probe_spawn_selection_composition.cpp','build_spawn_selection_composition.cmd'):visit(ROOT/name)
    return result
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure()
    (run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)=='8451613e6b7ce94758a92633bdf5d513d27408929a4911bc3ccf046b4fa053d5'
    prior=json.loads(PRIOR.read_text());guards={str(PRIOR):sha(PRIOR)}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server_sha=sha(SERVER);assert server_sha==prior['server_sha256']
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(SERVER,run/'native-reference.local.txt',[
        ('complete strict occupancy',0x10268120,0x10268234),
        ('actual player virtual mask',0x101b9f60,0x101b9f66),
        ('complete chooser',0x10315f80,0x1031607f),
        ('complete eligibility',0x102f9b00,0x102f9d1b),
        ('actual spawn predicate',0x10142f50,0x10142f55)])
    assert image.word(0x10444f40)==0x3f000000 and image.word(0x10445660)==0x80000000
    assert image.word(0x1050eaac+0x2b4)==0x101b9f60
    assert (ROOT/'spawn_eligibility_services_test_fixture.h').read_text()=='// Derived service declarations only; accepted probe remains unchanged.\n'+re.sub(r'\brelaxed\b','standaloneRelaxed',(ROOT/'probe_team_spawn_eligibility.cpp').read_text().split('int main(int argc,char** argv)',1)[0])
    p=subprocess.run(['cmd','/c',str(ROOT/'build_spawn_selection_composition.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('selection_composition_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=60)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            summary=json.loads(p.stdout);assert summary==dict(cases=80128,passed=True),summary
            raw=output.read_bytes()
            if reference is None:reference=raw
            else:
                if raw!=reference:
                    first=next((i for i,(a,b) in enumerate(zip(raw,reference)) if a!=b),None)
                    raise AssertionError(('native/owned/repeat mismatch',arch,repeat,'first_byte',first,'sizes',len(raw),len(reference)))
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)))
    at=0;cases=hits=0;strict_calls=relaxed_calls=lookups=dirty_calls=0
    while at<len(reference):
        row=struct.unpack_from('<10I',reference,at);at+=40
        count,cached,team,pattern,zero,dirty,occupancy,selected,success,n=row
        end=at+n*4;assert end+count*4<=len(reference)
        events=struct.unpack_from('<'+'I'*n,reference,at);i=0
        while i<len(events):
            kind=events[i]
            if kind in (1,3):i+=1
            elif kind in (2,8):i+=2
            elif kind==4:dirty_calls+=1;i+=1
            elif kind==6:i+=7
            elif kind==7:
                assert events[i+7]==0x201400b
                group=events[i+8];assert group in (0,8)
                strict_calls+=group==0;relaxed_calls+=group==8;i+=9
            elif kind==9:lookups+=1;i+=3
            else:raise AssertionError(('event kind',kind))
        assert i==len(events) and selected<=count
        if success:assert selected and not (zero&(1<<(selected-1)))
        at=end+count*4;cases+=1;hits+=success
    assert cases==80128 and strict_calls and relaxed_calls and lookups and dirty_calls
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and sha(SERVER)==server_sha
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED COMPOSED ORIGINAL SPAWN CHOOSER ELIGIBILITY OCCUPANCY',cases_per_run=cases,successful=hits,strict_trace_calls=strict_calls,relaxed_trace_calls=relaxed_calls,lookup_calls=lookups,dirty_origin_services=dirty_calls,builds=builds,runs=runs,source_sha256=frozen,guards=guards,server_sha256=server_sha,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original chooser10315F80, eligibility102F9B00, team accessor100B6440, strict occupancy10268120, actual spawn predicate10142F50 and actual player mask101B9F60 execute together unchanged. Owned x64 composes independent checked policy helpers.',
        'Entity-list lookup, dynamic type resolution, standing bounds, dirty recomputation and final trace/filter/collision are declared services. No selected IDs, eligibility answers or strict-occupancy answers are supplied to either composed policy chain.',
        'Stable controlled lists0..3with cached hints, teams0..3,16team/typed/disabled patterns, zero/dirty masks and four normal/relaxed trace-response profiles are covered; complete event/request/result/dirty-state streams agree.',
        'Actual runtime list/cache/team initialization, dynamic collision population, benchmark selected entity, world startup and editor integration remain incomplete. This does not replace required real-geometry/filter composition.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],cases=cases,receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
