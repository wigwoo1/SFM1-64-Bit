"""Actual borrowed owner-root fields against independent/original mixed wire."""
import hashlib,json,re,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from borrowed_root_dispatch_test_adaptation import candidate_source,probe_source,build_source
from verify_game_system_cache_dispatch_reference import oracle
from verify_mixed_game_system_cache_owned import EXPECTED as BASE_EXPECTED
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PINS={
 TEST/'20261201-native-mixed-cache-dispatch1/verify-ukfi2vj3/results.json':'31295bfb949182e5f90930f9497ffb0533745d59f5151852f47a458385c05999',
 TEST/'20261201-started-public-reference3/verify-wght9e91/results.json':'f60659a80801a5c8a8e4c17943e6164c97d17fd572879e92aa28f2720eda5d74'}
EXPECTED=dict(BASE_EXPECTED,native_refusals=22)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);protected={}
    for receipt,wanted in PINS.items():
        assert sha(receipt)==wanted,str(receipt);protected[str(receipt)]=wanted
        for path,digest in json.loads(receipt.read_text())['guarded_inputs'].items():
            assert sha(path)==digest,path;assert path not in protected or protected[path]==digest,path;protected[path]=digest
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                candidate=path.parent/(module+'.py')
                if candidate.exists():visit(candidate)
    for name in ('source_borrowed_root_game_system_dispatch_candidate.h','probe_borrowed_root_game_system_dispatch_owned.cpp','build_borrowed_root_game_system_dispatch_owned.cmd','borrowed_root_dispatch_test_adaptation.py','verify_borrowed_root_game_system_dispatch_owned.py'):visit(ROOT/'work'/name)
    for name,body in [('source_borrowed_root_game_system_dispatch_candidate.h',candidate_source()),('probe_borrowed_root_game_system_dispatch_owned.cpp',probe_source()),('build_borrowed_root_game_system_dispatch_owned.cmd',build_source())]:assert (ROOT/'work'/name).read_text()==body,name
    owned=run/'owned';owned.mkdir()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_borrowed_root_game_system_dispatch_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(owned/'build.log').read_text() if (owned/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=owned/'borrowed_root_game_system_dispatch_owned_x64.exe';executable_digest=verify_pe(exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(owned/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    raw=exe.read_bytes().lower();assert all(name not in raw for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll',b'filesystem_stdio.dll'))
    expected=oracle();expected_digest=hashlib.sha256(expected).hexdigest();assert expected_digest=='32739bdec9d876f48f0b3dba50f17edd6b77f31b49422d84c0946c06195e3689';(run/'expected.bin').write_bytes(expected);runs=[]
    for repeat in range(2):
        wire=owned/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(wire)],cwd=owned,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (owned/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(owned/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run));assert json.loads(p.stdout)==EXPECTED,p.stdout
        actual=wire.read_bytes();assert actual==expected,(len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None),str(run));assert sha(exe)==executable_digest
        runs.append(dict(repeat=repeat,result=EXPECTED,wire_sha256=sha(wire)));print(f'PASS borrowed actual owner roots repeat{repeat}:14states,15callbacks,111entries,22preserving refusals',flush=True)
    baseline=subprocess.run([sys.executable,str(ROOT/'work/verify_mixed_game_system_cache_owned.py'),str(run/'frozen-baseline')],cwd=ROOT,capture_output=True,text=True,timeout=360)
    (run/'baseline-build-console.local.txt').write_text(baseline.stdout+baseline.stderr);assert baseline.returncode==0,(baseline.returncode,baseline.stdout,baseline.stderr)
    match=re.search(r'\{\s*"receipt"\s*:',baseline.stdout);assert match,baseline.stdout
    report=json.loads(baseline.stdout[match.start():]);baseline_receipt=Path(report['receipt']);base=json.loads(baseline_receipt.read_text());assert sha(baseline_receipt)==report['sha256'] and base['expected_sha256']==expected_digest
    for profile in ('native','reference'):assert sha(base[profile]['executable'])==base[profile]['executable_sha256']
    for path,wanted in protected.items():assert sha(path)==wanted,path
    for path,wanted in base['guarded_inputs'].items():assert sha(path)==wanted,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    assert sha(exe)==executable_digest;protected.update(base['guarded_inputs']);protected[str(baseline_receipt)]=sha(baseline_receipt)
    result=dict(status='VERIFIED_BOUNDED_NATIVE_BORROWED_ROOT_MIXED_DISPATCH_FULL_STARTED_RULES_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),native=dict(executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls),baseline=dict(receipt=str(baseline_receipt),sha256=sha(baseline_receipt),native=base['native'],reference=base['reference']),runs=runs,guarded_inputs=protected,expected_bytes=len(expected),expected_sha256=expected_digest,editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['fresh new native64 plus frozen native64 and original x86 strict builds;zero warnings,two runs each match independent14state wire','new membership node BORROWS actual separate owner root by reference;no copied root/reset/adoption;compile-time noncopy/nonmove node lifetime','actual init/pre-entity callbacks validate root address equals actual owner field;retirement changes that owner field and fullwidth identities remain above4GiB','22preserving refusals include all former20plus aliased borrowed root and borrowed node cross-service registration;all failed admissions preserve unused external root','real three-section/cache nesting/exception cleanup and guarded storage balance unchanged;frozen pre-start full rules/public and prior mixed candidates unchanged'],
      limitations=['not full native final/public started integration;services hierarchy must still use this policy with actual configRoot/base.root and truthful started admission','fresh roots only;no adoption of already constructed live root,implicit reset/destruction or general exception rollback after full rules construction side effects','borrowed root/node/context/name/Memory/cache must outlive registered uses and explicit retirement;no arbitrary external mutation or concurrent access contract','same installed generic true/RET callback leaves and legitimate empty native generic cache sections;not complete CGlobalState payload,final Init/model clients/world/editor workflow','mixed growth beyond4/reentrant mutation/callback membership changes remain outside paired original runtime evidence;native rejects reentrant mutations'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),native_executable=str(exe),native_sha256=sha(exe),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
