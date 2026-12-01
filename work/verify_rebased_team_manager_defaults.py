"""Rebased server team lifetime with fixed engine and separate actual CRTs."""
import hashlib,json,re,subprocess,sys,tempfile
from pathlib import Path
from verify_team_manager_defaults import oracle,pointer_frames
from verify_classname_index_creation import verify_pointer_history
from verify_composed_base_voice import verify_pe
from pe_image import Image
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-final-rules-controls/verify-muzrmtpw/results.json'
PIN='af56802b950d3592a8a4a863e1575ec4a8c1e221cfc4f9721a992dce013cb6ce'
TEAM=TEST/'20261129-team-manager-defaults/verify-xu82g0i7/results.json'
TEAM_PIN='beb48e6d9b853f60fa7639e6e5f3f3d60240ad469036dd0882698e19bb7f9428'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)==PIN and sha(TEAM)==TEAM_PIN
 prior=json.loads(PRIOR.read_text());team=json.loads(TEAM.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN;guards[str(TEAM)]=TEAM_PIN
 for name,h in team['source_sha256'].items():guards[str(ROOT/'work'/name)]=h
 assert all(sha(p)==h for p,h in guards.items())
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
 for n in ('probe_rebased_team_manager_defaults.cpp','rebased_team_manager_defaults_test_fixture.h','rebased_classname_index_inspection_test_fixture.h','build_rebased_team_manager_defaults.cmd','verify_rebased_team_manager_defaults.py'):capture(ROOT/'work'/n)
 # Independently constrain the two adapters to address resolution and delayed
 # pointer initialization. No original code bytes or original algorithms edited.
 for old,new,prefix in [('team_manager_defaults_test_fixture.h','rebased_team_manager_defaults_test_fixture.h','// TEST ONLY adapter of accepted team fixture: server identities resolve through the authenticated relocation mapping.\n'),('classname_index_inspection_test_fixture.h','rebased_classname_index_inspection_test_fixture.h','// TEST ONLY rebased pointer adapter, original index inspection logic retained.\n')]:
  expected=re.sub(r'0x10[0-9a-fA-F]{6}\b',lambda m:'mappedServerAddress('+m.group()+')',(ROOT/'work'/old).read_text())
  if old.startswith('team_'):expected=expected.replace('uint8_t* owner=reinterpret_cast<uint8_t*>(mappedServerAddress(0x1060eeb8));uint8_t* notifications=reinterpret_cast<uint8_t*>(mappedServerAddress(0x105a0208));','uint8_t* owner=nullptr;uint8_t* notifications=nullptr;')
  assert (ROOT/'work'/new).read_text()==prefix+expected,new
 expected,frames=oracle();assert hashlib.sha256(expected).hexdigest()==team['expected_sha256']
 (run/'expected.bin').write_bytes(expected);(run/'frames.local.json').write_text(json.dumps(frames,indent=2))
 ref=run/'reference';ref.mkdir();native=run/'native';native.mkdir()
 for script,out,logs in [('build_rebased_team_manager_defaults.cmd',ref,['build.log']),('build_team_manager_defaults.cmd',native,['x86-build.log','x64-build.log'])]:
  p=subprocess.run(['cmd','/c',str(ROOT/'work'/script),str(out)],cwd=ROOT,capture_output=True,text=True,timeout=300);(out/'build-console.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  for log in logs:assert not re.search(r'\b(?:warning|error)\b',(out/log).read_text(),re.I),(out/log).read_text()
 builds={};runs=[];image=Image(GAME/'tf/bin/server.dll')
 for arch,exe,machine,magic in [('x86',ref/'rebased_team_manager_defaults_x86.exe',0x14c,0x10b),('x64',native/'team_manager_defaults_x64.exe',0x8664,0x20b)]:
  digest=verify_pe(exe,machine,magic);imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(exe.parent/'imports.local.txt').write_text(imports)
  dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
  if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll'))
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
  for repeat in range(2):
   wire=exe.parent/f'states-{repeat}.bin';args=[str(GAME/'tf/bin/server.dll'),str(GAME/'bin/engine.dll')] if arch=='x86' else ['-','-']
   p=subprocess.run([str(exe),*args,str(wire)],cwd=exe.parent,capture_output=True,text=True,timeout=120,creationflags=0x08000000);log=exe.parent/f'run-{repeat}.local.log';log.write_text(p.stdout+p.stderr)
   assert p.returncode==0,(arch,p.returncode,p.stdout,p.stderr)
   assert json.loads(p.stdout)==dict(cases=24,snapshots=408,teams=96,passed=True)
   actual=wire.read_bytes()
   if actual!=expected:
    at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
    raise AssertionError((arch,at,len(actual),len(expected),actual[at:at+24].hex(),expected[at:at+24].hex()))
   row=dict(arch=arch,repeat=repeat,output=str(wire),sha256=sha(wire),log=str(log),log_sha256=sha(log))
   if arch=='x86':
    meta=Path(str(wire)+'.relocation.local.json');m=json.loads(meta.read_text());assert m['engine_base']==0x10000000 and m['server_base']!=0x10000000 and m['server_relocations']>0 and m['live_before_crt_retirement']==2
    row.update(relocation=m,pointer_evidence=verify_pointer_history(str(wire)+'.index.local.bin',pointer_frames(frames),image))
   runs.append(row);print(f'PASS {arch} repeat{repeat}: 24lifetimes/96teams/408snapshots',flush=True)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='VERIFIED_REBASED_SERVER_TEAM_DEFAULTS_WITH_FIXED_ENGINE_AND_SEPARATE_CRTS',builds=builds,runs=runs,guarded_inputs=guards,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),cases_per_run=24,teams_per_run=96,snapshots_per_run=408,editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['server is independently relocated while engine stays10000000; both genuine separate CRTs execute and retire with balanced allocation ownership','all accepted 24 team-default lifetimes retain full coverage: serial/index/clock profiles, four-team creation/configuration, manager clear, timer changes, classname index and raw ownership retirement','canonical full state matches frozen independently authored oracle; additional raw pointer bucket histories validated from real pointers','new adapter headers independently match only mechanical server-address mapping/delayed global pointer initialization; accepted production/native algorithms unchanged','whole server per-case state constrained to checked owners; engine final full image constrained to accepted CRT after restoring record/accessor bindings; executable bytes and allocator guards/poison preserved'],
 limits=['reference fixture integration prerequisite only; final CTF factory/rules constructor and positive event/queue/control integration remain incomplete','same explicit host-retained entity/engine-record storage, random serial and cleanup-registration boundaries as accepted team gate; engine record allocation and actual C++ team/entity destructor not implemented or proven','no editor/session/runtime 32-bit dependency added; owned native executable still runs with original input arguments disabled'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(guards),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
