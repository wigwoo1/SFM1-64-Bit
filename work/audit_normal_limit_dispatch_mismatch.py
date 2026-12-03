"""Preserve rejected composition and authenticate the missing derived contract.

NOT a successful normal-initializer runtime comparison. Never loads DLLs.
"""
import json,sys,re,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,ENGINE,sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_map_whitelist_composition import check_registry_absent
PRIOR=TEST/'20261203-game-client-provider2/verify-gxlomdvi/results.json'
PIN='a1155fc5ba116f25818377ce3b98a93ac19279574993e368ca999487e0d764d1'
FAILED=TEST/'20261203-normal-composition1/verify-z0x32cs7'
FILES=('normal_player_limit_reference_fixture.h','probe_normal_player_limit_reference.cpp','build_normal_player_limit_reference.cmd','verify_normal_player_limit_reference.py','audit_normal_limit_dispatch_mismatch.py')
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);out=Path(tempfile.mkdtemp(prefix='audit-',dir=directory))
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 failed=json.loads((FAILED/'repeat0/execution.local.json').read_text());stderr=(FAILED/'repeat0/stderr.local.txt').read_text();assert failed['returncode']!=0 and 'WHOLE_OUTER_FAILED: actual derived mode/client setter dispatch' in stderr
 assert not (FAILED/'repeat0/actual.local.json').exists() and not (FAILED/'repeat0/actual.local.json.normal.bin').exists()
 check_registry_absent(FAILED/'repeat0/actual.local.json')
 builds={}
 for arch,name,log,machine,magic in [('x86','normal_player_limit_reference_x86.exe','build.log',0x14c,0x10b),('x64','normal_player_limit_native_x64.exe','native-build.log',0x8664,0x20b)]:
  content=(FAILED/log).read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I);exe=FAILED/name;builds[arch]=dict(executable=str(exe),sha256=verify_pe(exe,machine,magic),warnings=0,run_status='rejected_before_initializer' if arch=='x86' else 'not_run_in_failed_comparison')
 im,spans=verify_installed_ranges(ENGINE,out/'derived-dispatch.local.txt',[
  ('derived constructor dispatch publication prefix',0x1011f930,0x1011f942),
  ('whole actual derived client setter',0x1011de00,0x1011de63),
  ('whole different lower-level setter',0x1012da80,0x1012daae),
  ('whole borrowed control integer setter trampoline',0x10198a80,0x10198a8e)])
 assert im.word(0x10348664+0x98)==0x1011de00 and im.word(0x1034c104+0x98)==0x1012da80
 instructions={row['address']:row['instruction'] for span in spans for row in span['instructions']}
 for va,text in [(0x1011de50,'mov         ecx,10645AC8h'),(0x1011de59,'call        10198A80'),(0x10198a83,'mov         ecx,dword ptr [ecx+4]'),(0x10198a88,'mov         eax,dword ptr [eax+38h]')]:assert instructions[va]==text
 for path in [FAILED/'repeat0/execution.local.json',FAILED/'repeat0/stderr.local.txt',FAILED/'repeat0/stdout.local.txt']:
  guard[str(path)]=sha(path)
 for b in builds.values():guard[b['executable']]=b['sha256']
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='PARTIALLY_VERIFIED_COMPOSITION_REJECTED_DERIVED_CONTRACT_MISSING',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,builds=builds,failed_execution=failed,source_ranges=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,
  verified=['Fresh strict x86/x64 builds zero warnings. Real startup/server constructor/provider load reached the explicit dispatch assertion;no SourceTV constructor or whole normal initializer call was made by the new fixture. Failed child independently created registry branch verified retired.',
   'Derived CGameServer vtable10348664+98 is1011DE00,not base1034C104+98=1012DA80. Derived method clamps using stored min/max,emits diagnostics,and calls borrowed control reference10645AC8 through10198A80;trampoline dereferences reference+4 then virtual38.'],
  missing=['Exact control identity,binding routine,construction and retirement for reference10645AC8/+4. Its runtime value was not observed;no claim of a null dereference or live SFM crash.',
   'Native candidate delegates to base-style controls.setMaxClients and does not yet reproduce the complete derived diagnostic/control-effect contract. Existing static-derived candidate tests remain partial;no numeric runtime mismatch has been measured.'],
  attempts='One genuine composed execution rejected before initializer;one evidence-based static diagnosis. Not two failed semantic repair strategies. Escalation recommended proactively for service-contract/ownership review.',
  limitations=['No successful whole initializer/native comparison or full private-image retirement prediction for failed child;normal cleanup cannot be claimed. No original SFM control or installation/session writes.',
   'All older accepted and failing checkpoints preserved. No production candidate or editor dependency changed in this attempt.'])
 receipt=out/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(guard),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
