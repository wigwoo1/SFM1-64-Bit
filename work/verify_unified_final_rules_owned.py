"""Compare newly composed native x64 final rules with fresh original x86 gate."""
import hashlib,json,re,struct,subprocess,sys,tempfile
from pathlib import Path
from unified_final_rules_test_oracle import oracle,service_oracle
from verify_team_manager_defaults import oracle as team_oracle
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261201-unified-final-rules/verify-s49axxj9/results.json'
PIN='45af3d1d9bbe9f886d7fb6bd2088c6a1f8c3737698d1660091b192b1a396d1ad'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def compare(path,want):
 actual=Path(path).read_bytes()
 if actual!=want:
  at=next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),min(len(actual),len(want)))
  raise AssertionError((str(path),at,len(actual),len(want),actual[at:at+24].hex(),want[at:at+24].hex()))
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
 assert all(sha(p)==h for p,h in guards.items())
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
 for name in ('source_final_rules_candidate.h','probe_unified_final_rules_owned.cpp','unified_final_owned_team_test_fixture.h','build_unified_final_rules_owned.cmd','verify_unified_final_rules_owned.py'):capture(ROOT/'work'/name)
 promoted='// TEST ONLY promoted accepted native team support; original functions unchanged.\n'+(ROOT/'work/probe_team_manager_defaults.cpp').read_text().split('int main(',1)[0]
 assert (ROOT/'work/unified_final_owned_team_test_fixture.h').read_text()==promoted
 reference=run/'reference-gate';reference.mkdir()
 p=subprocess.run([sys.executable,str(ROOT/'work/verify_unified_final_rules_reference.py'),str(reference)],cwd=ROOT,capture_output=True,text=True,timeout=1200)
 (run/'reference.stdout.txt').write_text(p.stdout);(run/'reference.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 found=re.search(r'"receipt":\s*"([^"]+)"',p.stdout);assert found,p.stdout
 reference_receipt=Path(found.group(1));ref=json.loads(reference_receipt.read_text())
 assert sha(ref['executable'])==ref['executable_sha256'] and ref['warnings']==0 and len(ref['runs'])==2
 primary,_=oracle();service=service_oracle();whole,_=team_oracle();mark=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
 start=whole.find(mark(1));end=whole.find(mark(2));assert whole.count(mark(1))==whole.count(mark(2))==1;teams=whole[start:end]
 assert hashlib.sha256(primary).hexdigest()=='360f72f9117412d820fb46bdb98b116274ab0e29cf84fddd9d66de3bfe904102'
 assert hashlib.sha256(service).hexdigest()=='92c76d772b52b8f1da6fa213e77015b733c58dac18ec9564a619c362fbc08ce3'
 assert hashlib.sha256(teams).hexdigest()=='2cfb901698ae02af913298b405c4442b1cf08061065a6e3e6c3625ec0f97e466'
 for n,b in [('expected-primary.bin',primary),('expected-services.bin',service),('expected-teams.bin',teams)]:(run/n).write_bytes(b)
 out=run/'owned';out.mkdir();build=subprocess.run(['cmd','/c',str(ROOT/'work/build_unified_final_rules_owned.cmd'),str(out)],cwd=ROOT,capture_output=True,text=True,timeout=300)
 (out/'build-console.txt').write_text(build.stdout+build.stderr);log=(out/'build.log').read_text();assert build.returncode==0,(build.returncode,log)
 assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=out/'unified_final_rules_owned_x64.exe';digest=verify_pe(exe,0x8664,0x20b)
 imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(out/'imports.local.txt').write_text(imports)
 dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll']
 assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
 runs=[]
 for repeat in range(2):
  wire=out/f'states-{repeat}.bin';p=subprocess.run([str(exe),'-','-',str(reference_receipt.parent/'files'),str(wire)],cwd=out,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  (out/f'run-{repeat}.stdout.txt').write_text(p.stdout);(out/f'run-{repeat}.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  result=json.loads(p.stdout);native_size=result.pop('native_owner_bytes');assert native_size>0
  assert result==dict(passed=True,reference_owner_wire_bytes=2316,teams=4,subscriptions=5,commands_dispatched=4,config_opens=3,recorder_calls=7,unsupported_rejections=10),result
  compare(wire,primary);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',teams)
  runs.append(dict(repeat=repeat,result=result,native_owner_bytes=native_size,output=str(wire),primary_sha256=sha(wire),services_sha256=sha(str(wire)+'.services.bin'),teams_sha256=sha(str(wire)+'.teams.bin')))
  print(f'PASS native x64 repeat{repeat}: exact three independent streams,fullwidth owner,10pre-mutation refusals,balanced retirement',flush=True)
 assert all(sha(p)==h for p,h in guards.items())
 receipt=dict(status='VERIFIED_BOUNDED_NATIVE64_UNIFIED_FINAL_RULES_PROFILE',reference=dict(receipt=str(reference_receipt),sha256=sha(reference_receipt),executable=ref['executable'],executable_sha256=ref['executable_sha256']),native=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls),runs=runs,guarded_inputs=guards,editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['fresh whole original x86 and native x64 builds,each run twice; owner/control-event/team streams match independently authored expected10193/961/3020388bytes','native final owner and inherited root publication identify the same actual fullwidth object; typed listener/descriptor/voice/team/record/timer/event storage retain full pointer width','explicit backed free-edict1 lookup and nonempty map prestart construction; frozen null-edict/map-empty helper preconditions not changed or fed false input','accepted typed team factory/manager/index/timer and event-schema parser/listener/dispatch/control leaves compose inside final lifecycle; actual missing-event creates twice and five real typed subscriptions','final deletion removes listener and tracking while external teams/timers remain; inherited voice/root cleanup executes once; explicit remaining timer/index/record/raw-host-storage retirement balances owned allocations','ten unsupported clocks/client/record/proxy/map/teamlist/schema/control/retired-root/occupied-membership domains refuse before queue/history/file/root/team/event/voice mutation; premature service retirement refuses before consuming live controls','only direct KERNEL32 import,PE32+,asInvoker,8MiB;no original runtime DLL inputs;all protected sources and543editor dependencies unchanged'],
 limits=['one verified prestart clock0/tick120/mapowned_map/maxClients1/free-edict1/authored cfg-voice-5schema/default controls/inactive recorder profile only','native final prestart glue explicitly composes accepted leaf state for new map/free-edict inputs; not original C++ABI or general live server initialization','same host-retained record/entity storage boundary as reference; actual full engine record allocator/team C++ destructor/general callbacks/concurrency/allocation failure not implemented or claimed','no editor integration/full SFM compatibility/open-edit-savecopy benchmark workflow claim from this isolated native factory milestone'])
 result=run/'results.json';result.write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(result),sha256=sha(result),native_executable=str(exe),native_sha256=digest,protected=len(guards)),indent=2))
if __name__=='__main__':main(sys.argv[1])
