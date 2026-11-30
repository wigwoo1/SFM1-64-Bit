"""Verify the isolated real x86 command-buffer lifecycle and fault diagnosis.

Captures atexit registration as a declared harness boundary; executes the
captured real destructor. Does not test command enqueue/exec or native x64.
"""
import hashlib,json,re,subprocess,sys,tempfile
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import PINS,verify_receipt

ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-base-voice-composition/verify-epgfplt2/results.json')
PRIOR_PIN='95ef3d3abb65e2718cdba9458948564eea6c9d8d9e968e71e80f90dbb5523f3c'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main(parent):
    parent=Path(parent).resolve()
    assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve())
    parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
    guards={str(PRIOR):PRIOR_PIN}
    assert sha(PRIOR)==PRIOR_PIN
    prior=json.loads(PRIOR.read_text())
    for p,h in PINS.items():
        accepted=verify_receipt(p,h);guards[str(p)]=h;guards.update(accepted['guards'])
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543
    guards.update({str(ROOT/p):h for p,h in deps.items()})
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    sources={}
    def visit(p):
        p=p.resolve()
        if str(p) in sources:return
        sources[str(p)]=sha(p)
        if p.suffix in ('.cpp','.h'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
    for name in ('probe_engine_command_buffer_lifecycle.cpp','build_engine_command_buffer_lifecycle_x86.cmd','verify_engine_command_buffer_lifecycle.py','audit_skill_config_command_pipeline.py'):
        visit(ROOT/'work'/name)
    guards.update(sources)
    assert all(sha(p)==h for p,h in guards.items())
    audit(run/'static')
    _,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'registration-fault.local.txt',[
        ('whole allocator size dispatch causing prior null call',0x1019d790,0x1019d7a7),
        ('whole cleanup registration storage worker',0x102de371,0x102de427),
        ('whole command-list cleanup',0x10260520,0x10260553),
        ('whole command token separator setup',0x1025b550,0x1025b592)])
    command=['cmd','/c',str(ROOT/'work/build_engine_command_buffer_lifecycle_x86.cmd'),str(run)]
    build=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
    (run/'build-driver.log').write_text(build.stdout+build.stderr)
    assert build.returncode==0
    log=(run/'build.log').read_text()
    assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I),log
    exe=run/'command_buffer_lifecycle_x86.exe';exe_hash=sha(exe)
    records=[]
    for i in range(2):
        output=run/f'final-{i}.local.bin'
        p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(output)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
        (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        state=json.loads(p.stdout);assert state['passed'] and state['command_buffers']==5
        records.append(dict(executable=str(exe),executable_sha256=exe_hash,returncode=p.returncode,output=str(output),output_sha256=sha(output),result=state))
    # Final images include OS-owned CRT lock internals; do not claim cross-process
    # byte identity. Each run checks its whole image against its own exact oracle.
    assert all(sha(p)==h for p,h in guards.items())
    result=dict(status='VERIFIED_BOUNDED_X86_LIFECYCLE',receipt=str(run/'results.json'),
        sources=sources,protected_input_count=len(guards),editor_dependencies_unchanged=len(deps),
        build=dict(executable=str(exe),sha256=exe_hash,warnings=0),runs=records,
        registration_fault_spans=spans,
        assertions=['five genuine initialized/retired command-buffer storage allocations; exact 648-byte storage headers and unused bytes',
                    'one captured atexit callback, followed by actual 0x10316ff0 execution',
                    'whole private engine image predicted at initialization, cleanup and CRT retirement',
                    'allocator guards, retired poison, exact balanced owners and RX code bytes checked',
                    'all pinned prerequisites, accepted source hashes and 543 editor dependencies unchanged'],
        limitations=['atexit registration is explicitly captured by existing harness boundary; the original atexit storage worker is not executed in the passing probe',
                     'no enqueue, command execution, config loading, concurrency, native x64 logical command implementation or editor integration verified'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),status=result['status'],build=result['build']),indent=2))
if __name__=='__main__':
    if len(sys.argv)!=2:raise SystemExit('usage: verifier <D:/SFM64-development-tests/fresh-parent>')
    main(sys.argv[1])
