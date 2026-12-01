"""Fresh pending final-rule controls: original x86 versus owned x64."""
import hashlib,json,re,struct,subprocess,sys,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-final-rules-composition/audit-9wxydwkr/results.json'
PIN='53fb1c01571d48c43980dc5cdf7eea1c4cee49aec708a24fbe3fca516d5f8df1'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def oracle():
 values=[bytearray(b'0\0'),bytearray(b'RED\0'),bytearray(b'BLU\0')];numeric=[0,0,0];result=bytearray()
 def set_value(i,b):
  n=len(b)+1
  if n>len(values[i]):values[i]=bytearray([0xa5])*n
  values[i][:n]=b+b'\0'
 for step in range(6):
  if step==1:set_value(0,b'1');numeric[0]=1
  if step==2:set_value(1,b'custom_red_team');set_value(2,b'custom_blue_team')
  if step in (3,4):set_value(1,b'RED');set_value(2,b'BLU')
  result.extend(struct.pack('<I',step))
  for i in range(3):
   result.extend(struct.pack('<IIfiI',2 if step==5 else 1,len(values[i]),float(numeric[i]),numeric[i],0 if step==5 else len(values[i])))
   if step!=5:result.extend(values[i])
 return bytes(result)
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
 assert all(sha(p)==h for p,h in guards.items())
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
 for name in ('probe_final_rules_controls.cpp','build_final_rules_controls_reference.cmd','build_final_rules_controls_owned.cmd','verify_final_rules_controls.py'):capture(ROOT/'work'/name)
 im,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'control-paths.local.txt',[
 ('turbo initializer',0x104216b0,0x104216da),('red initializer',0x1042bf30,0x1042bf55),('blue initializer',0x1042bf60,0x1042bf85),
 ('short initializer',0x10387050,0x103870b7),('help initializer',0x103870c0,0x1038712a),('common initializer',0x10386d70,0x10386ee4),
 ('integer secondary thunk',0x10386700,0x1038670e),('string secondary thunk',0x103866d0,0x103866de),('restore default',0x10386730,0x10386743),
 ('integer setter',0x103865a0,0x1038668a),('string setter',0x10386310,0x10386456),('clamp',0x10386460,0x1038649a),('string cache/callback update',0x103869c0,0x10386b0c),
 ('control destructor',0x10386cc0,0x10386cf7)])
 assert all(span['instructions'][-1]['instruction'].strip().split()[0] in ('ret','jmp') for span in spans)
 assert im.word(0x10529000+12)==0x103866d0 and im.word(0x10529024+0x38)==0x103865a0 and im.word(0x10529024+0x30)==0x10386310
 expected=oracle();(run/'expected.bin').write_bytes(expected)
 builds={};runs=[]
 for arch,builder,machine,magic in [('x86','reference',0x14c,0x10b),('x64','owned',0x8664,0x20b)]:
  out=run/arch;out.mkdir()
  b=subprocess.run(['cmd','/c',str(ROOT/f'work/build_final_rules_controls_{builder}.cmd'),str(out)],cwd=ROOT,capture_output=True,text=True,timeout=300)
  (out/'build-console.txt').write_text(b.stdout+b.stderr);log=(out/'build.log').read_text();assert b.returncode==0,(b.returncode,log)
  assert not re.search(r'\b(?:warning|error)\s+[A-Z]?\d+',log,re.I),log
  exe=out/f'final_rules_controls_{arch}.exe';digest=verify_pe(exe,machine,magic)
  imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(out/'imports.local.txt').write_text(imports)
  dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
  if arch=='x64':assert all(n.encode().lower() not in exe.read_bytes().lower() for n in ('engine.dll','server.dll','tier0.dll','vstdlib.dll'))
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
  for repeat in range(2):
   wire=out/f'states-{repeat}.bin';args=[str(GAME/'bin/engine.dll'),str(GAME/'tf/bin/server.dll')] if arch=='x86' else ['-','-']
   p=subprocess.run([str(exe),*args,str(wire)],cwd=out,capture_output=True,text=True,timeout=60,creationflags=0x08000000)
   (out/f'run-{repeat}.stdout.txt').write_text(p.stdout);(out/f'run-{repeat}.stderr.txt').write_text(p.stderr)
   assert p.returncode==0,(arch,p.returncode,p.stdout,p.stderr)
   assert json.loads(p.stdout)==dict(passed=True,snapshots=6,controls=3,pending_only=True)
   actual=wire.read_bytes()
   if actual!=expected:
    at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
    raise AssertionError((arch,at,len(actual),len(expected),actual[at:at+24].hex(),expected[at:at+24].hex()))
   runs.append(dict(arch=arch,repeat=repeat,output=str(wire),sha256=sha(wire)))
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_BOUNDED_PENDING_FINAL_CONTROLS',builds=builds,runs=runs,guarded_inputs=guards,spans=spans,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),snapshots_per_run=6,
 editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['original initialized all three actual final rules controls and captured genuine cleanup registrations','real embedded secondary integer setter enabled turbo; real string setter changed names; real restore helper restored RED/BLU, repeated operations passed','all88original control bytes, capacity/string tails/parent/vtable/pending links/caches and no callbacks checked at every step; exact3strings retired before CRT','whole server final image constrained to checked controls and pending head; original engine image constrained to CRT; original executable pages and allocator guards preserved','native x64 uses accepted pending-string type with fullwidth string storage and no original runtime inputs; independently authored Python oracle matched both architectures twice'],
 limits=['pending/unregistered controls with null ICvar service and no callbacks/bounds only; not registered queue/network/thread/callback behavior','no full final factory or rules constructor execution, positive event/team integration, or editor integration claimed'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
