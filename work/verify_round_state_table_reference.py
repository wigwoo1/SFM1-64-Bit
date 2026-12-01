"""Whole original round-state table initialization/lookup, no callback execution.

Independent expected descriptors are authored data, not bytes from probe output.
All disassembly, builds, golden data and observations remain private on D:.
"""
import hashlib,json,re,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261130-native-middle-rules-accepted/verify-vlsaoi_6/results.json'
PIN='3aad35809054ea1e2552a6e136dc1a34aa6d172de8a0a5d1f009c81d02204a98'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

# Callback identities only: unimplemented original bodies must never be
# represented by callable native success stubs. Offsets are not machine code.
DESCRIPTORS=[
 ('INIT',0x104db544,(0x102448a0,0,0x10240f40)),
 ('PREGAME',0x104db530,(0x10240f50,0,0x102448c0)),
 ('STARTGAME',0x104db51c,(0x10240f80,0,0x102443f0)),
 ('PREROUND',0x104db508,(0x10245730,0,0x10244930)),
 ('RND_RUNNING',0x104db4f0,(0x10241c80,0,0x10245a40)),
 ('TEAM_WIN',0x104db4dc,(0x10241370,0,0x10242c50)),
 ('RESTART',0x104db4c8,(0x102449a0,0,0x1002ac90)),
 ('STALEMATE',0x104db4b4,(0x10242d10,0x10242fb0,0x10243050)),
 ('GAME_OVER',0x104db4a0,(0,0,0))]

def oracle():
 out=bytearray()
 for ordinal,(_,name,callbacks) in enumerate(DESCRIPTORS):
  out.extend(struct.pack('<2I',ordinal,name))
  for callback in callbacks:out.extend(struct.pack('<4I',callback,0,0,0 if callback else 0xffffffff))
 assert len(out)==504
 return bytes(out)

def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 def capture(path):
  path=Path(path).resolve()
  if str(path) in guards:return
  guards[str(path)]=sha(path)
  if path.suffix in ('.h','.cpp'):
   for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):capture(path.parent/inc)
 for name in ('probe_round_state_table_reference.cpp','build_round_state_table_reference.cmd','verify_round_state_table_reference.py'):capture(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 image,spans=verify_installed_ranges(SERVER,run/'complete-dependencies.local.txt',[
  ('complete lazy descriptor initialization and lookup',0x10245c20,0x1024615d),
  ('complete round constructor',0x102465e0,0x102468c9),
  ('complete map time reset event helper',0x102446c0,0x1024475f),
  ('complete reset flags helper',0x102420b0,0x10242176),
  ('complete rules network notification helper',0x10150b30,0x10150b5d)])
 assert sha(SERVER)=='47a03f6bce8f519dafe1cfbcb9ba97cf0b0069d6eab57c2a52cffd61c66265d4'
 rows=spans[0]['instructions'];assert not any(re.search(r'\bcall\b',r['instruction']) for r in rows),'leaf lookup must not acquire unverified services'
 # Lazy flag lives in virtual zero-fill, not file-backed PE bytes. The probe
 # validates the initial mapped value before executing any original code.
 for name,address,_ in DESCRIPTORS:assert image.string(address)=='GR_STATE_'+name
 assert image.word(0x104457d8)==0xbf800000
 assert image.string(0x104db388)=='teamplay_map_time_remaining' and image.string(0x104db334)=='seconds'
 build=subprocess.run(['cmd','/c',str(ROOT/'work/build_round_state_table_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240)
 (run/'build-console.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text();assert build.returncode==0,(build.returncode,log,build.stdout,build.stderr)
 assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I),log
 exe=run/'round_state_table_reference_x86.exe';verify_pe(exe,0x14c,0x10b)
 imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(run/'imports.local.txt').write_text(imports)
 dlls=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [d.lower() for d in dlls]==['kernel32.dll']
 table=oracle();golden=run/'expected-table.bin';golden.write_bytes(table);runs=[]
 for repeat,first in enumerate((-1,1)):
  ids=[first]+list(range(-16,25))+[0x7fffffff,-0x80000000]+list(reversed(range(9)))+[1,1,0,8,9,-1]
  queries=run/f'queries-{repeat}.bin';queries.write_bytes(struct.pack('<'+'i'*len(ids),*ids));out=run/f'observed-{repeat}.bin'
  expected=b''.join(struct.pack('<I',i if 0<=i<9 else 0xffffffff)+table for i in ids)
  p=subprocess.run([str(exe),str(SERVER),str(golden),str(queries),str(out)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{repeat}.stdout.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  result=json.loads(p.stdout);assert result==dict(passed=True,calls=len(ids),callbacks_executed=0,whole_image_checked=True)
  assert out.read_bytes()==expected,(repeat,'independent full-table/lookup mismatch')
  runs.append(dict(repeat=repeat,first_query=first,result=result,wire_sha256=sha(out)))
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_ORIGINAL_ROUND_STATE_DESCRIPTOR_LOOKUP_ONLY',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=sha(exe),warnings=0,direct_imports=dlls,table_bytes=504,table_sha256=sha(golden),runs=runs,guarded_inputs=guards,spans=spans,editor_rebuilt=False,editor_dependencies_unchanged=543,
  verified=['whole original lazy initializer and lookup executes without imports/callback interception','all nine descriptors: IDs, exact ROM names and all 27 complete 16-byte member-pointer representations independently predicted','invalid first lookup still initializes the table; valid first state1 returns exact original descriptor; repeats and signed out-of-range IDs preserve whole image except exact 504-byte table/guard writes'],
  next_dependencies=['102446C0 creates teamplay_map_time_remaining event through GAMEEVENTSMANAGER002 +18, sets seconds via event+30, fires via manager+1C; callback execution/dispatch/free and clock arithmetic remain to authenticate','102420B0 skips team/player resetting in zero-initialized constructor because flags241/242/243 are initially0, then sets them1; repeated invocation takes different paths','10150B30 network dirty helper is called by several changed defaults; global10636660 branch and live entity notification remain distinct requirements'],
  unverified=['native64 descriptor model and callback execution','whole102465E0 constructor and downstream event services','full rules/world/editor/SFM compatibility'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),runs=runs),indent=2))
if __name__=='__main__':main(sys.argv[1])
