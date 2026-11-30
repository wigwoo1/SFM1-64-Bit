"""Whole-image queue storage/splitting/growth evidence; execution remains unverified."""
import hashlib,json,re,subprocess,sys,tempfile,shutil
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-command-buffer-lifecycle-final/verify-h85v1fe1/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='127c45f88d3b05a8ce6f5bd14c9baee526521818244863f2b1642a6116914eb8'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['sources']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 for name in ('probe_engine_queue_refusal.cpp','build_engine_queue_refusal_x86.cmd','verify_engine_queue_refusal.py'):guards[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 audit(run/'static')
 _,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'queue-workers.local.txt',[
  ('whole insertion worker',0x102606f0,0x1026089b),('whole storage insertion',0x10260610,0x102606e7),
  ('whole quoted/comment splitter',0x1025fec0,0x1025ff37),('whole sorted insertion',0x10260560,0x1026060f),('whole node allocation',0x10260130,0x102602c0),('whole iterator advance',0x10260030,0x102600ad),('whole cleanup walk',0x10260350,0x10260414),('whole iterator ordering predicate',0x102600b0,0x1026012b)])
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_engine_queue_refusal_x86.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 exe=run/'queue_refusal_x86.exe';runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  assert 'WARNING: Command too long... ignoring!\n'+('q'*511)+'\n' in p.stdout
  result=json.loads(p.stdout.splitlines()[-1]);assert result['passed'] and not result['executed'] and result['whole_image_checks']==41 and result['commands']==39 and result['con_messages']==3 and result['real_warnings']==1;runs.append(result)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='PARTIALLY_VERIFIED_COMMAND_PIPELINE',executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,
  guarded_inputs=guards,spans=spans,
  verified=['actual VEngineServer022 enqueue slot/validator/worker on 35 authored commands, quoted semicolon/comment/empty delimiter cases and capacity32->64 growth',
    '38 whole enqueue image predictions per run, full populated cleanup/final CRT image oracle, every backing byte; signed delay ordering and wait-disabled literal retention',
    'no retained temporary allocations; actual cleanup retires all five backing owners; CRT retirement balanced; guard/poison/RX code checks'],
  unverified=['wait-enabled mode/cumulative text overflow/null input/allocator failure/concurrent cases','command executor and file loading','native64 logical implementation','editor integration'],
  boundary='atexit registration captured exactly as accepted lifecycle fixture; actual captured cleanup executes')
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
