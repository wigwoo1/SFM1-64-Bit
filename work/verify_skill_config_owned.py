"""Independent native skill-config helper versus original and fixed-spec oracle."""
import hashlib,json,re,subprocess,sys,tempfile,shutil,struct
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-skill-helper-final/verify-5513v7v3/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def oracle():
 def u(v):return struct.pack('<I',v)
 def text(v):b=v.encode('ascii');return u(len(b))+b
 rows=[['OWNED_OBSERVE','tail'],['owned_observe','cfg-first'],['owned_observe','cfg-second','two words'],['owned_observe','delayed']]
 hooks=['OWNED_OBSERVE tail','owned_observe cfg-first','owned_observe cfg-second "two words"','owned_observe cfg-second "two words"','owned_observe delayed']
 wire=b''
 for tick,pending,callbacks,observations in ((1,1,3,4),(1,1,3,4),(2,1,3,4),(3,0,4,5)):
  for slot in range(5):wire+=u(tick)+u(pending if slot==4 else 0)
  wire+=u(callbacks)
  for row in rows[:callbacks]:wire+=u(len(row))+b''.join(text(x) for x in row)
  wire+=u(observations)+b''.join(text(x) for x in hooks[:observations])+u(1)
  wire+=u(1)+u(1)+text('skill.cfg')+text('')+u(1)
 return wire

def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='ccc7182e6cbb81c50a88de90d9d0c33ce3734bd49e21a49721272e1f5b4adf3d'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/name)
 for name in ('probe_skill_config_reference.cpp','build_skill_config_reference.cmd','probe_skill_config_owned.cpp','build_skill_config_owned.cmd','source_skill_config_execution_candidate.h','verify_skill_config_owned.py'):capture(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 audit(run/'static')
 engine,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'executor-services.local.txt',[
 ('whole command constructor with arguments',0x1024e780,0x1024e819),('whole command invoke',0x1024e8c0,0x1024e8ff),('whole command base destructor',0x1024e8b0,0x1024e8b7),('whole command tokenizer init',0x1024f390,0x1024f3ca),('whole tokenizer',0x1024f6f0,0x1024f879),('whole dispatcher',0x10144a00,0x10144d4a),('whole engine registration',0x101ce440,0x101ce45b),('whole engine unregistration',0x101ce460,0x101ce46f),('whole manager init',0x100832e0,0x10083394),('whole manager shutdown',0x10083730,0x10083767),('whole derived client constructor',0x100929b0,0x10092c4d),('whole derived destructor',0x10092890,0x10092979),('whole base constructor',0x1005b780,0x1005b99f),('whole base destructor',0x1005b680,0x1005b6d9),('whole nested pool constructor',0x10256290,0x10256303),('whole pool growth',0x102561b0,0x10256239),('whole timestamp initializer',0x101b1b50,0x101b1b60),('whole address type setter',0x1025c920,0x1025c92c),('whole address value setter',0x1025ca50,0x1025ca5f),('whole address port setter',0x1025ca80,0x1025ca91),('whole embedded buffer constructor',0x10143970,0x1014398e),('whole split getter',0x10083550,0x100835a7),('whole split setter',0x100835b0,0x10083663),('whole flag setter',0x10083670,0x100836dd),('whole TLS init',0x10307560,0x1030757e),('whole TLS cleanup',0x10314d90,0x10314d9b),('whole begin processing',0x1025ffe0,0x10260011),('whole dequeue',0x10260950,0x102609c1),('whole finish processing',0x102609d0,0x10260aae),('whole tokenizer reset',0x1024e630,0x1024e63b)])
 queued_receipt=Path('D:/SFM64-development-tests/20261130-ordinary-queued-final/verify-1mzoq_q7/results.json')
 assert sha(queued_receipt)=='f399a5df868bfcf5bb90896cac6c7361a376bb6773d664d949c37a63cb3d31e3'
 queued=json.loads(queued_receipt.read_text());guards.update(queued['guarded_inputs']);guards[str(queued_receipt)]=sha(queued_receipt)
 _,recorder_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'recorder.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in queued['recorder_spans']])
 _,reader_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'reader.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in json.loads(Path('D:/SFM64-development-tests/20261130-exec-command-composition/verify-wp8x0mg1/results.json').read_text())['reader_spans']])
 _,extra_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'extra.local.txt',[('whole exec cleanup',0x10316fd0,0x10316fda),('whole format helper',0x10250800,0x1025082c)])
 from verify_entity_list_initialize import imported_service
 assert imported_service(engine,0x1031a484)['symbol']=='?ConMsg@@YAXPBDZZ' and imported_service(engine,0x1031a690)['symbol']=='ConDMsg'
 assert engine.string(0x10350510)=='{%s}cfg/%s' and engine.string(0x10334964)=='*'
 _,server_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'server.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in prior['server_spans']])
 _,skill_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'skill.local.txt',[('whole base constructor',0x10150b60,0x10150b9e),('whole per-frame system constructor',0x101639f0,0x10163a31),('whole skill control initializer',0x1041d5d0,0x1041d5f5),('whole skill cleanup',0x10433fc0,0x10433fca),('whole skill reference validity',0x10386790,0x1038679c)])
 from pe_image import Image
 provider=Image(GAME/'bin/vstdlib.dll');assert provider.word(0x10023754+15*4)==0x10001cd0
 _,lookup_spans=verify_installed_ranges(GAME/'bin/vstdlib.dll',run/'lookup.local.txt',[('whole mutable FindVar filter',0x10001cd0,0x10001d03)])
 assert engine.word(0x103ffa9c)==0x103ffaa0 and engine.word(0x103ffaa0)==0x1033389c
 assert [engine.word(0x1033389c+o) for o in (0x14,0x18,0x3c)]==[0x10083550,0x100835b0,0x10083670]
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_skill_config_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 mount=run/'files';(mount/'cfg').mkdir(parents=True);cfg=mount/'cfg/skill1.cfg'
 cfg.write_bytes(b'owned_observe cfg-first\nowned_observe cfg-second "two words"\n');guards[str(cfg)]=sha(cfg)
 exe=run/'skill_config_reference_x86.exe';runs=[]
 native=run/'native';native.mkdir();b=subprocess.run(['cmd','/c',str(ROOT/'work/build_skill_config_owned.cmd'),str(native)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW);assert b.returncode==0,(b.stdout,b.stderr)
 assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',(native/'build.log').read_text(),re.I)
 owned=native/'skill_config_owned_x64.exe';verify_pe(exe,0x14c,0x10b);verify_pe(owned,0x8664,0x20b)
 imports=subprocess.run([str(DUMP),'/imports',str(owned)],capture_output=True,text=True,check=True,creationflags=subprocess.CREATE_NO_WINDOW).stdout
 dlls=sorted(set(re.findall(r'^\s+(\S+\.dll)\s*$',imports,re.M|re.I)));assert [d.lower() for d in dlls]==['kernel32.dll'];(native/'imports.txt').write_text(imports)
 expected=oracle();(run/'expected.bin').write_bytes(expected);native_runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll'),str(run/f'reference-{i}.bin')],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  result=json.loads(p.stdout);assert result==dict(passed=True,real_client_owners=4,nested_pools=4,commands_dispatched=4,executor_calls=3,recorder_calls=5,demo_writer_calls=0,config_opens=1,helper_calls=2,skip_verified=True);runs.append(result)
  assert (run/f'reference-{i}.bin').read_bytes()==expected
  output=native/f'owned-{i}.bin';n=subprocess.run([str(owned),'-','-',str(mount),str(output)],cwd=native,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (native/f'run-{i}.stdout.txt').write_text(n.stdout);(native/f'run-{i}.stderr.txt').write_text(n.stderr);assert n.returncode==0,(n.returncode,n.stdout,n.stderr)
  assert json.loads(n.stdout)==dict(passed=True,executor_calls=3,commands_dispatched=4,recorder_calls=5,config_opens=1,helper_calls=2,snapshots=4)
  assert output.read_bytes()==expected;native_runs.append(dict(executable=str(owned),sha256=sha(owned),output_sha256=sha(output),result=json.loads(n.stdout)))
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_BOUNDED_NATIVE64_SKILL_HELPER',native_runs=native_runs,native_direct_imports=dlls,expected_wire_sha256=sha(run/'expected.bin'),executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,
  guarded_inputs=guards,spans=spans,recorder_spans=recorder_spans,reader_spans=reader_spans,server_spans=server_spans,skill_spans=skill_spans,extra_spans=extra_spans,lookup_spans=lookup_spans,
  verified=['independent native64 helper and four actual reference snapshots (including skipped-call state) match separate Python oracle, two repeats/target; real cfg read and fullwidth owners, KERNEL32-only native imports',
 'actual complete skill helper forced call composes real pre-system-start base rules/global table/registered skill default1/public engine queue-execute/config-file/nested command pipeline',
 'real global processed entry inserted, effective skill1 set, authored cfg commands delivered after existing tail; delayed callback preserved; subsequent nonforced helper skips config and executor',
 'public provider registration/unregistration of genuine server skill ConVar, actual base/global/control/CRT retirement balances added owners; original engine/client/TLS/recorder cleanup checks retained',
 'exact hook text sequence and no demo writer; one selected rb read on sole D mount; all543editor dependencies unchanged'],
  unverified=['nondefault native helper settings/force/map scenarios','started-game-system integration, nondefault skill values, other maps/force combinations','full combined state oracle and general config/active recording behavior','full inherited constructor'],
  boundary='atexit registration captured exactly as accepted lifecycle fixture; actual captured cleanup executes')
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
