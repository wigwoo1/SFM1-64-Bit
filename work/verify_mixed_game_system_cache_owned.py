"""Native mixed-root dispatch with actual typed three-section cache operations."""
import hashlib,json,re,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_game_system_cache_dispatch_reference import oracle
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261201-game-system-cache-dispatch-reference2/verify-lc6k_556/results.json'
PIN='7938ec986cd78d1e812504e61660f222c76ad55ab2e8d982422754f2fe5feb51'
EXPECTED=dict(states=14,systems=4,callbacks=15,trace_events=111,native_refusals=20,exception_cleanup=True,balanced_storage=True)

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());assert sha(prior['executable'])==prior['executable_sha256']
    protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,wanted in protected.items():assert sha(path)==wanted,path
    for name in ('source_three_cache_sections_candidate.h','source_mixed_game_system_cache_dispatch_candidate.h','probe_mixed_game_system_cache_owned.cpp','build_mixed_game_system_cache_owned.cmd','verify_mixed_game_system_cache_owned.py'):
        path=ROOT/'work'/name;protected[str(path)]=sha(path)
    owned=run/'owned';owned.mkdir();build=subprocess.run(['cmd','/c',str(ROOT/'work/build_mixed_game_system_cache_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(owned/'build.log').read_text() if (owned/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=owned/'mixed_game_system_cache_owned_x64.exe';executable_digest=verify_pe(exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(owned/'imports.local.txt').write_text(imports);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    raw=exe.read_bytes().lower();assert all(name not in raw for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll',b'filesystem_stdio.dll'))
    expected=oracle();assert hashlib.sha256(expected).hexdigest()==prior['expected_sha256'];(run/'expected.bin').write_bytes(expected);runs=[]
    for repeat in range(2):
        wire=owned/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(wire)],cwd=owned,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (owned/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(owned/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run));assert json.loads(p.stdout)==EXPECTED,p.stdout
        actual=wire.read_bytes();assert actual==expected,(len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None),str(run));assert sha(exe)==executable_digest
        runs.append(dict(repeat=repeat,result=EXPECTED,wire_sha256=sha(wire)));print(f'PASS native mixed/cache repeat{repeat}:14states,15actual callbacks,111real section/callback entries,20preserving refusals',flush=True)
    reference=subprocess.run([sys.executable,str(ROOT/'work/verify_game_system_cache_dispatch_reference.py'),str(run/'reference')],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'reference-build-console.local.txt').write_text(reference.stdout+reference.stderr);assert reference.returncode==0,(reference.returncode,reference.stdout,reference.stderr)
    match=re.search(r'\{\s*"receipt"\s*:',reference.stdout);assert match,reference.stdout
    report=json.loads(reference.stdout[match.start():]);reference_receipt=Path(report['receipt']);ref=json.loads(reference_receipt.read_text());assert sha(reference_receipt)==report['sha256'] and sha(ref['executable'])==ref['executable_sha256'] and ref['expected_sha256']==hashlib.sha256(expected).hexdigest()
    for path,wanted in protected.items():assert sha(path)==wanted,path
    for path,wanted in ref['guarded_inputs'].items():assert sha(path)==wanted,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    assert sha(exe)==executable_digest;protected.update(ref['guarded_inputs']);protected[str(reference_receipt)]=sha(reference_receipt)
    result=dict(status='VERIFIED_BOUNDED_NATIVE_MIXED_SYSTEM_DISPATCH_WITH_REAL_CACHE_FRAMES',verified_utc=datetime.now(timezone.utc).isoformat(),native=dict(executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls),reference=dict(receipt=str(reference_receipt),sha256=sha(reference_receipt),executable=ref['executable'],executable_sha256=ref['executable_sha256']),runs=runs,guarded_inputs=protected,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['fresh strict original x86 and independent native64 builds,zero warnings,two runs each match independent14state oracle including111actual cache/callback entries','native borrowed three-section adapter calls actual owned cache Begin/End in installed order;installed original C4/C8 RET targets justify absence of other effects','ordinary/per-frame pending roots drain separately,primary both kinds,secondary frame only;nonempty startup sets started before real callback execution;late immediate registration and stable removal/retirement checked','real native frame depth/free-tag state and correct receiver/context under every known original Init/PreEntity leaf;outer nesting survives whole callback dispatch,empty dispatch performs no cache calls','20native refusal/failure cases preserve logical state/collection/cache/history,including partial constructor failure,invalid/foreign/alias sections,invalid callback/root bindings,duplicate roots,wrong worker,second startup and closed service','native extra exception path releases all3real frames;borrowed node/client lifetime explicit,guarded cache/frame/vector storage and retire poison balanced','cache/membership/forwarder/section/root/context/callback identities retain native width above4GiB;native receives output filename only,no original DLL imports/names/arguments'],
      limitations=['installed CGlobalState/generic-auto-system root callback leaves only;not full final rules construction,world startup,save/restore payload or actual live SFM startup order','native3generic sections are legitimate test-owned empty resources,not native original model clients/complete CMDLCache owner;original reference uses genuine3model-owned sections','current callbacks do not mutate membership;native rejects reentrant mutation,ordinary/per-frame mixed growth beyond4not reference-tested here though existing storage growth leaf reused','borrowed nodes/context/name/cache/Memory must outlive uses;no stale pending traversal/second startup;native exception/failure semantics are native safety checks,not paired original runtime failure behavior','reference server image declares allocator and captured manual cleanup-registration boundary;all original cache/root/callback code executes,providers normally initialize;no whole-process heap balance or full SFM completion claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),native_executable=str(exe),native_sha256=sha(exe),reference_executable=ref['executable'],reference_sha256=sha(ref['executable']),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
