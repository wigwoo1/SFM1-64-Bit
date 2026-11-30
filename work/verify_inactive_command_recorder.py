"""Bounded inactive demo-recorder prerequisite; private reference process only."""
import hashlib,json,re,shutil,subprocess,sys,tempfile
from pathlib import Path
from audit_skill_config_command_pipeline import GAME,PIN_ENGINE
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-owned-command-execution/verify-s9cydb05/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve())
 parent.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='5c9cc102311077328f81f6efa0bf19bb93a103a07b4882257cb26bf16029265c'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 for name in ('probe_inactive_command_recorder.cpp','build_inactive_command_recorder.cmd','verify_inactive_command_recorder.py'):
  guards[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 guards[str(GAME/'bin/engine.dll')]=PIN_ENGINE
 assert all(sha(p)==h for p,h in guards.items())
 engine,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'recorder.local.txt',[
 ('whole overlay control initializer',0x10306750,0x10306777),('whole overlay cleanup',0x10314840,0x1031484a),
 ('whole recorder initializer',0x103065f0,0x10306610),('whole recorder pointer binding',0x10306610,0x1030661b),
 ('whole recorder cleanup',0x10314960,0x10314989),('whole command recording hook',0x10063540,0x10063590),
 ('whole recording predicate',0x10063880,0x1006390f),('whole overlay update',0x10062360,0x100624f0),
 ('whole recorder stop',0x10063590,0x10063684),('whole file member constructor',0x100ac500,0x100ac50d),
 ('whole file open predicate',0x100acc70,0x100acc93),('whole file member close',0x100acd10,0x100acd46),
 ('whole nested container constructor',0x1025b820,0x1025b83d),
 ('whole exec command initializer',0x1030ca50,0x1030ca7c),('whole exec callback',0x10145410,0x10145423),
 ('whole exec worker',0x10144f50,0x1014540d)])
 assert engine.string(0x10327414)=='cl_showdemooverlay' and engine.string(0x1031ebfc)=='0'
 assert engine.string(0x103501f4)=='exec' and engine.word(0x103fe6b0)==0x103fe6b8
 assert engine.word(0x103fe6b8)==0x10326ba4
 assert [engine.word(0x10326ba4+o) for o in (0x18,0x28)]==[0x10063880,0x10063540]
 service=imported_service(engine,0x1031a530);assert 'Plat_FloatTime' in str(service)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_inactive_command_recorder.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 exe=run/'inactive_command_recorder_x86.exe';runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  row=json.loads(p.stdout);assert row['passed'] and row['hook_calls']==4 and row['predicate_calls']==4 and row['demo_writer_calls']==0 and 0<=row['overlay_refreshes']<=4;runs.append(row)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='PARTIALLY_VERIFIED_INACTIVE_RECORDER_PREREQUISITE',executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,guarded_inputs=guards,spans=spans,clock_service=service,
  verified=['authentic overlay default construction, recorder member initialization and global binding; real inactive command-hook/predicate calls with real tier0 clock',
  'four command hook inputs including empty/null; whole recorder and control bytes unchanged; restored overlay guard; no demo writer call; balanced guarded allocations and authentic cleanup',
  'installed exec command flags are zero: ordinary execution cannot rely on DONTRECORD suppression'],
  limitations=['reference x86 prerequisite only, not independently owned x64 recorder logic','no ordinary queued command composed with this recorder yet','no config filesystem reads or exec callback execution','active recording, nonzero overlay, alternate clock behavior and whole-image oracle unverified','atexit registration captured at declared boundary; actual captured cleanup executes'],
  non_actions=['original installation read-only','no SFM launch or computer control','no editor dependency changed or editor rebuild','no original machine-code arrays copied into source'])
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
