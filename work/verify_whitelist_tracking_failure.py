"""Verify the mechanism of an existing private reference crash,not a fix.

Only dedicated disposable x86 children are expected to exit with access faults.
Original SFM is not launched or controlled. No original instruction is patched.
"""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from verify_whitelist_path_id_enumeration import cleanup_registry
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
ROOT=v.ROOT;TEST=v.TEST
PRIOR=TEST/'20261202-map-whitelist-mounted1/verify-_m7q45vi/results.json';PIN='7017ecd7ed33ffbb2ba76ebd68d5f444391da39947cc6eee34aafd8c89f706ed'
FILES=('whitelist_tracking_failure_reference_fixture.h','probe_whitelist_tracking_failure_reference.cpp','build_whitelist_tracking_failure_reference.cmd','verify_whitelist_tracking_failure.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def decode(path):
 r=v.Reader(path);events=[]
 while r.at<len(r.b):
  tag=r.u()
  if tag==0:assert r.u()==0;events.append((tag,r.text(),r.text(),r.text()))
  elif tag==1:events.append((tag,r.u(),r.text(),r.text()))
  elif tag in (2,3):assert r.u()==0;events.append((tag,0))
  else:assert tag==4 and (r.u(),r.u(),r.u())==(0,0,0);events.append((tag,0,0,0))
 initial=[i for i,row in enumerate(events) if row[0]==0];assert len(initial)==1;at=initial[0];_,destination,filename,source=events[at];assert filename=='materials\\keep.txt' and destination and source
 refresh=[i for i,row in enumerate(events) if row[0]==1 and row[1]==0x1b9ef];assert len(refresh)==1 and refresh[0]>at and events[refresh[0]][2:]==(filename,source)
 assert events[-1]==(4,0,0,0) and any(row[0]==2 for row in events[refresh[0]+1:]) and sum(row[0]==2 for row in events)==sum(row[0]==3 for row in events)
 assert r.at==len(r.b);return dict(destination_path_id=destination,relative_filename=filename,source_path_id=source,initial_lookup=0,tracking_enabled=False,early_return_observed=True,relookup_result=0,retained_initial_pointer=0,tracker_records=0,ordered_events=events)
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['runs']:
  for field in ('report','reference','mount_plan','clock_replay'):guard[row[field]]=row[field+'_sha256']
  for n in row['natives']:guard[n['path']]=n['sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());libs=run/'providers';libs.mkdir()
 for p in Path(execution['args'][2]).glob('*.dll'):shutil.copyfile(p,libs/p.name);guard[str(p)]=guard[str(libs/p.name)]=sha(p)
 _,spans=verify_installed_ranges(libs/'filesystem_stdio.dll',run/'failure-mechanism-reference.local.txt',[
  ('whole tracked-record copy/refresh',0x1001b9b0,0x1001bac1),('whole refresh open',0x1001b6e0,0x1001b790),('whole tracking-open admission',0x100017a0,0x10001860),('whole mounted enumeration worker',0x10010ca0,0x10010feb)])
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whitelist_tracking_failure_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=run/'whitelist_tracking_failure_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);runs=[]
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source,game=v.fixtures(root,0);combined=v.map_fixtures(root,expected,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined);env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+value for k,value in env.items()];(current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries));report=current/'actual.local.json';args=list(execution['args']);args[0]=str(exe);args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[8]='0';args[10]=str(current/'combined.bin')
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  stdout=current/'stdout.local.txt';stderr=current/'stderr.local.txt';stdout.write_text(p.stdout);stderr.write_text(p.stderr);assert p.returncode==94,(p.returncode,p.stdout,p.stderr[-3000:]);assert 'rva=1ba27' in p.stderr and re.search(r'PRIVATE_REFERENCE_FAULT ip=[0-9a-f]+ ecx=0',p.stderr);assert not report.exists(),'failed process must not emit a normal completion report';assert v.file_tree(root)==expected
  wire=Path(str(report)+'.map.bin.tracking');mechanism=decode(wire);runs.append(dict(repeat=repeat,expected_private_failure_returncode=p.returncode,wire=str(wire),wire_sha256=sha(wire),stderr=str(stderr),stderr_sha256=sha(stderr),mechanism=mechanism,disposable_registry_retired=True,owned_fixture_tree_unchanged_beyond_expected_startup=True));print('PASS expected private failure mechanism repeat',repeat,mechanism,flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_REFERENCE_FAILURE_MECHANISM_NOT_FIXED',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0)),runs=runs,guarded_inputs=guard,spans=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,verified=['Real whole startup disables tracking;whole populated map call observes initial tracker miss,real refresh open,actual tracking-disabled early return,no new tracker record,and retained null local immediately before real original dereference fault.', 'Original engine and connected provider executable sections checked at final observation before fault. No return replacement,tracking override,patched instruction or live SFM process. Failed-child exclusively owned registry branches retired independently.'],boundaries=['This verifies a private failure mechanism,NOT repaired behavior or all-profile compatibility. Normal original caller invariants for singleplayer_only plus maxclients2/pure1 remain unverified.', 'Process intentionally reaches its existing private access fault;normal cleanup/whole-image retirement cannot be claimed for this failed child. Original installation hashes and owned fixture files remain protected. No editor/runtime/rendering improvement claim.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
