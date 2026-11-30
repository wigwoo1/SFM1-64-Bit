"""Whole-image queue storage/splitting/growth evidence; execution remains unverified."""
import hashlib,json,re,subprocess,sys,tempfile,shutil,struct
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-command-buffer-lifecycle-final/verify-h85v1fe1/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def oracle():
 rows=[['owned_observe','alpha','two words'],['OWNED_OBSERVE','tail'],['owned_observe','delayed']];wire=bytearray()
 for step in range(3):
  for slot in range(5):wire+=struct.pack('<II',step+1,int(slot==4 and step<2))
  history=rows[:2 if step<2 else 3];wire+=struct.pack('<I',len(history))
  for row in history:
   wire+=struct.pack('<I',len(row))
   for item in row:
    data=item.encode();wire+=struct.pack('<I',len(data))+data
 return bytes(wire)
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='127c45f88d3b05a8ce6f5bd14c9baee526521818244863f2b1642a6116914eb8'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['sources']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 for name in ('probe_command_execution_reference.cpp','build_command_execution_reference.cmd','verify_command_execution_owned.py'):guards[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/name)
 for name in ('source_command_execution_candidate.h','probe_command_execution_owned.cpp','build_command_execution_owned.cmd'):capture(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 audit(run/'static')
 engine,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'executor-services.local.txt',[
 ('whole command constructor with arguments',0x1024e780,0x1024e819),('whole command invoke',0x1024e8c0,0x1024e8ff),('whole command base destructor',0x1024e8b0,0x1024e8b7),('whole command tokenizer init',0x1024f390,0x1024f3ca),('whole tokenizer',0x1024f6f0,0x1024f879),('whole dispatcher',0x10144a00,0x10144d4a),('whole engine registration',0x101ce440,0x101ce45b),('whole engine unregistration',0x101ce460,0x101ce46f),('whole manager init',0x100832e0,0x10083394),('whole manager shutdown',0x10083730,0x10083767),('whole derived client constructor',0x100929b0,0x10092c4d),('whole derived destructor',0x10092890,0x10092979),('whole base constructor',0x1005b780,0x1005b99f),('whole base destructor',0x1005b680,0x1005b6d9),('whole nested pool constructor',0x10256290,0x10256303),('whole pool growth',0x102561b0,0x10256239),('whole timestamp initializer',0x101b1b50,0x101b1b60),('whole address type setter',0x1025c920,0x1025c92c),('whole address value setter',0x1025ca50,0x1025ca5f),('whole address port setter',0x1025ca80,0x1025ca91),('whole embedded buffer constructor',0x10143970,0x1014398e),('whole split getter',0x10083550,0x100835a7),('whole split setter',0x100835b0,0x10083663),('whole flag setter',0x10083670,0x100836dd),('whole TLS init',0x10307560,0x1030757e),('whole TLS cleanup',0x10314d90,0x10314d9b),('whole begin processing',0x1025ffe0,0x10260011),('whole dequeue',0x10260950,0x102609c1),('whole finish processing',0x102609d0,0x10260aae),('whole tokenizer reset',0x1024e630,0x1024e63b)])
 assert engine.word(0x103ffa9c)==0x103ffaa0 and engine.word(0x103ffaa0)==0x1033389c
 assert [engine.word(0x1033389c+o) for o in (0x14,0x18,0x3c)]==[0x10083550,0x100835b0,0x10083670]
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_command_execution_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 exe=run/'command_execution_reference_x86.exe';runs=[]
 native=run/'native';native.mkdir();b=subprocess.run(['cmd','/c',str(ROOT/'work/build_command_execution_owned.cmd'),str(native)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW);assert b.returncode==0,(b.stdout,b.stderr)
 assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',(native/'build.log').read_text(),re.I)
 owned=native/'command_execution_owned_x64.exe';verify_pe(exe,0x14c,0x10b);verify_pe(owned,0x8664,0x20b)
 imports=subprocess.run([str(DUMP),'/imports',str(owned)],capture_output=True,text=True,check=True,creationflags=subprocess.CREATE_NO_WINDOW).stdout
 dlls=sorted(set(re.findall(r'^\s+(\S+\.dll)\s*$',imports,re.M|re.I)));assert [d.lower() for d in dlls]==['kernel32.dll'];(native/'imports.txt').write_text(imports)
 expected=oracle();(run/'expected.bin').write_bytes(expected);native_runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(run/f'reference-{i}.bin')],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  result=json.loads(p.stdout);assert result==dict(passed=True,real_client_owners=4,nested_pools=4,commands_dispatched=3,executor_calls=3);runs.append(result)
  assert (run/f'reference-{i}.bin').read_bytes()==expected
  output=native/f'owned-{i}.bin';p=subprocess.run([str(owned),'-','-',str(output)],cwd=native,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW);assert p.returncode==0,(p.stdout,p.stderr)
  assert output.read_bytes()==expected;native_runs.append(dict(executable=str(owned),sha256=sha(owned),output_sha256=sha(output),result=json.loads(p.stdout)))
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_BOUNDED_NATIVE64_COMMAND_EXECUTION',native_runs=native_runs,native_direct_imports=dlls,expected_wire_sha256=sha(run/'expected.bin'),executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,
  guarded_inputs=guards,spans=spans,
  verified=['real enqueue/execute interface slots compose with authentic clients/registered command/tokenizer/dispatch; three executor calls deliver two immediate and one delayed command with exact history and arguments',
 'actual four18FA0client owners/fourpool slabs; whole pool/freechain/unusedbyte checks and10240timestamp records perclient; balanced retirement',
 'per-pass all client and command bytes unchanged, exact TLS restoration, five buffer ticks/pending counts/processing flags, released queue lock, exact owner counts; actual cleanup/guards/poison/RX checks'],
  unverified=['ordinary recording/forwarding branch','broader callback/argument variants','config loading','broader native64 executor/argument policy semantics','full client owner-byte oracle and whole manager/engine image prediction','concurrency/alternate split state'],
  boundary='atexit registration captured exactly as accepted lifecycle fixture; actual captured cleanup executes')
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
