"""Real global-table lifecycle required by skill.cfg helper, private x86 only."""
import hashlib,json,re,shutil,subprocess,sys,tempfile
from pathlib import Path
from audit_skill_config_command_pipeline import GAME,PIN_SERVER
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-native-config-execution/verify-fx9fym_7/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='198a54e08b47c873d6a47faa4565ccac17793db6138ea298222b1869556a0c7e'
 guards=dict(json.loads(PRIOR.read_text())['guarded_inputs']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/name)
 for name in ('probe_skill_config_global_table.cpp','build_skill_config_global_table.cmd','verify_skill_config_global_table.py'):capture(ROOT/'work'/name)
 guards[str(GAME/'tf/bin/server.dll')]=PIN_SERVER;assert all(sha(p)==h for p,h in guards.items())
 server,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'global-table.local.txt',[
 ('whole global table initializer',0x1041da60,0x1041dabd),('whole registered cleanup',0x104341d0,0x104341ee),
 ('whole system constructor',0x10163930,0x10163971),('whole system destructor',0x101635f0,0x1016363f),
 ('whole global lookup',0x1015c500,0x1015c552),('whole global add wrapper',0x1015ca00,0x1015ca1b),
 ('whole global add worker',0x1015c950,0x1015c9f1),('whole record vector insertion',0x1015c860,0x1015c8e0),
 ('whole dictionary constructor',0x1038b070,0x1038b0db),('whole symbol text lookup',0x1038a600,0x1038a63c),
 ('whole skill helper',0x10150790,0x1015087c),('whole skill variable reference',0x10386a90,0x10386b0c)])
 assert server.string(0x10496818)=='skill.cfg' and server.string(0x104967fc)=='exec skill%d.cfg\n'
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_skill_config_global_table.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',(run/'build.log').read_text(),re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 exe=run/'skill_config_global_table_x86.exe';runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(GAME/'tf/bin/server.dll')],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  result=json.loads(p.stdout);assert result==dict(passed=True,records=3,duplicate_preserved=True,missing_lookups=2);runs.append(result)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='PARTIALLY_VERIFIED_SKILL_GLOBAL_TABLE_PREREQUISITE',previous_goal_turn='progress',executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,guarded_inputs=guards,spans=spans,
  verified=['genuine rebased server mapping and separate engine/server CRT lifetimes; actual global-table initializer and captured registered cleanup',
  'three real interned key/map/state rows, actual lookup, duplicate key preserves first record bytes, two absent lookups; all table allocations retire',
  'real system constructor adds table to pre-start pending chain; destructor executes; RX and guard checks; all543 editor dependencies unchanged'],
  limitations=['no skill helper invocation/config read in this probe','native64 global table translation remains unimplemented','no whole table/arena/image independent byte oracle; padding/auxiliary row fields not interpreted','duplicate insertion may intern new unreferenced map text; dictionary growth/overflow/serialization/concurrency unverified','pending chain not consumed; no full game-system startup or unregistration claim','atexit registration captured as declared boundary; actual captured cleanup executes'])
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
