"""Real exec file reader with exclusive disposable filesystem mount."""
import hashlib,json,re,shutil,subprocess,sys,tempfile
from pathlib import Path
from audit_skill_config_command_pipeline import GAME,PIN_ENGINE
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-ordinary-queued-final/verify-1mzoq_q7/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve())
 parent.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='f399a5df868bfcf5bb90896cac6c7361a376bb6773d664d949c37a63cb3d31e3'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 for name in ('probe_exec_file_reader.cpp','build_exec_file_reader.cmd','verify_exec_file_reader.py'):
  guards[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 guards[str(GAME/'bin/engine.dll')]=PIN_ENGINE
 assert all(sha(p)==h for p,h in guards.items())
 engine,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'reader.local.txt',[
 ('whole caller-buffer file reader',0x101526c0,0x101526e8),('whole file reader worker code',0x10152530,0x101526ac),
 ('whole filename filter',0x10143f30,0x10143ff3),('whole path filter',0x101524d0,0x10152528),
 ('whole config line reader',0x10151c30,0x10151c94),('whole split flag getter',0x100836e0,0x10083728)])
 assert engine.word(0x101526ac+12)==0x10152624 and engine.string(0x1031c4c4)=='rb'
 guards[str(ROOT/'work/engine_real_filesystem_reference_fixture.h')]=sha(ROOT/'work/engine_real_filesystem_reference_fixture.h')
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_exec_file_reader.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 mount=run/'files';(mount/'cfg').mkdir(parents=True)
 for size in (0,17,16383,16384,20000):
  target=mount/'cfg'/f'owned-{size}.cfg';target.write_bytes(bytes(97+i%23 for i in range(size)));guards[str(target)]=sha(target)
 assert not (mount/'cfg/missing.cfg').exists()
 exe=run/'exec_file_reader_x86.exe';runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  row=json.loads(p.stdout);assert row==dict(passed=True,cases=6,opens=6,reads=5,closes=5,borrowed=3,owned=2);runs.append(row)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='PARTIALLY_VERIFIED_EXEC_FILE_READER',previous_goal_turn='progress',executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,guarded_inputs=guards,spans=spans,
  verified=['actual101526C0 wrapper and10152530 worker perform genuine filesystem reads under one verified disposable D search path; read-only rb opens and exact filenames observed',
  'six cases/run: empty,17,16383,16384,20000bytes and missing; exact payload/terminators, borrowed/owned boundary, all caller redzones and unused bytes, owned result engine-free and CRT retirement',
  'all543 editor dependencies and prior guarded inputs unchanged'],
  limitations=['private x86 reference only; no new native64 file/exec implementation','actual exec callback, synchronous nested dispatch and skill helper not yet executed','short reads, allocation failure, invalid paths, embedded NUL/encoding and oversized configs unverified','filesystem provider allocations use its real allocator, not the engine guarded allocator'],
  non_actions=['no original writes or SFM launch/control','no original config read','no editor rebuild or dependency changes'])
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
