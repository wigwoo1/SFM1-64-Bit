"""Whole-image queue storage/splitting/growth evidence; execution remains unverified."""
import hashlib,json,re,subprocess,sys,tempfile,shutil,struct
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-command-buffer-lifecycle-final/verify-h85v1fe1/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def oracle():
 cases=[([],0),(['exec authored_queue_probe.cfg'],0),(['alpha',' beta'],0),(['say "a;b"','next '],0),([],0)]
 cases += [(['owned'+str(i)],0) for i in range(30)]
 cases += [(['wait','afterwait'],0),(['later'],5),(['earlier'],-2),([],0),([],0),([],0)]
 rows=[];out=bytearray()
 for commands,tick in cases:
  rows.extend((tick,c) for c in commands);n=len(rows)
  out+=struct.pack('<III',n,max(32,((n+31)//32)*32),sum(len(c)+1 for _,c in rows))
  for t,c in rows:
   b=c.encode();out+=struct.pack('<iI',t,len(b))+b
  for i in sorted(range(n),key=lambda i:rows[i][0]):out+=struct.pack('<I',i)
 assert len(cases)==41 and len(rows)==39
 return bytes(out)
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='127c45f88d3b05a8ce6f5bd14c9baee526521818244863f2b1642a6116914eb8'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['sources']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 for name in ('probe_command_queue_reference.cpp','build_command_queue_reference.cmd','probe_command_queue_owned.cpp','build_command_queue_owned.cmd','source_command_queue_candidate.h','verify_command_queue_owned.py'):guards[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 audit(run/'static')
 _,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'queue-workers.local.txt',[
  ('whole insertion worker',0x102606f0,0x1026089b),('whole storage insertion',0x10260610,0x102606e7),
  ('whole quoted/comment splitter',0x1025fec0,0x1025ff37),('whole sorted insertion',0x10260560,0x1026060f),('whole node allocation',0x10260130,0x102602c0),('whole iterator advance',0x10260030,0x102600ad),('whole cleanup walk',0x10260350,0x10260414),('whole iterator ordering predicate',0x102600b0,0x1026012b)])
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_command_queue_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 exe=run/'command_queue_reference_x86.exe';runs=[]
 native=run/'native';native.mkdir()
 build=subprocess.run(['cmd','/c',str(ROOT/'work/build_command_queue_owned.cmd'),str(native)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW);assert build.returncode==0
 assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',(native/'build.log').read_text(),re.I)
 owned=native/'command_queue_owned_x64.exe'
 verify_pe(exe,0x14c,0x10b);verify_pe(owned,0x8664,0x20b)
 imports=subprocess.run([str(DUMP),'/imports',str(owned)],capture_output=True,text=True,check=True,creationflags=subprocess.CREATE_NO_WINDOW).stdout
 (native/'imports.txt').write_text(imports)
 dlls=sorted(set(re.findall(r'^\s+(\S+\.dll)\s*$',imports,re.M|re.I)))
 assert [d.lower() for d in dlls]==['kernel32.dll'],dlls
 expected=oracle();(run/'expected.bin').write_bytes(expected)
 native_runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(run/f'reference-{i}.bin')],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  assert 'WARNING: Command too long... ignoring!\n'+('q'*511)+'\n' in p.stdout
  result=json.loads(p.stdout.splitlines()[-1]);assert result['passed'] and not result['executed'] and result['whole_image_checks']==41 and result['commands']==39 and result['con_messages']==3 and result['real_warnings']==1;runs.append(result)
  assert (run/f'reference-{i}.bin').read_bytes()==expected
  output=native/f'owned-{i}.bin'
  p=subprocess.run([str(owned),'-','-',str(output)],cwd=native,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  assert p.returncode==0,(p.stdout,p.stderr)
  assert output.read_bytes()==expected
  native_runs.append(dict(executable=str(owned),sha256=sha(owned),output=str(output),output_sha256=sha(output),result=json.loads(p.stdout)))
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_BOUNDED_X86_X64_LOGICAL_QUEUE',native_runs=native_runs,wire_sha256=sha(run/'expected.bin'),native_direct_imports=dlls,executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,
  guarded_inputs=guards,spans=spans,
  verified=['actual VEngineServer022 enqueue slot/validator/worker on 35 authored commands, quoted semicolon/comment/empty delimiter cases and capacity32->64 growth',
    '38 whole enqueue image predictions per run, full populated cleanup/final CRT image oracle, every backing byte; signed delay ordering and wait-disabled literal retention',
    'no retained temporary allocations; actual cleanup retires all five backing owners; CRT retirement balanced; guard/poison/RX code checks'],
  unverified=['wait-enabled mode/cumulative text overflow/null input/allocator failure/concurrent cases','command executor and file loading','editor integration'],
  boundary='atexit registration captured exactly as accepted lifecycle fixture; actual captured cleanup executes')
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
