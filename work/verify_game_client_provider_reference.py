"""Real copied game-provider load/factory/leaf lifetime prerequisite.

No full engine Init/map or native-runtime compatibility claim.
"""
import json,sys,tempfile,subprocess,re,struct,shutil
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,sha,SERVER
from verify_composed_base_voice import verify_pe
PRIOR=TEST/'20261203-normal-command-reference3/verify-ejkivmg1/results.json'
PIN='cbc5cbd5c36445dac42d2af48b485a04a440fe37310a3623037d067c10b11b86'
FILES=('probe_game_client_provider_reference.cpp','build_game_client_provider_reference.cmd','verify_game_client_provider_reference.py')
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['runs']:guard[row['path']]=row['sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 libs=run/'providers';libs.mkdir();source=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers'
 for path in [SERVER,*[source/name for name in ('tier0.dll','vstdlib.dll','steam_api.dll')]]:
  destination=libs/path.name;shutil.copyfile(path,destination);guard[str(destination)]=sha(path)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_game_client_provider_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=180);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=run/'game_client_provider_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);runs=[];want=struct.pack('<I',16)+struct.pack('<3I',2,32,24)*16
 for repeat in range(2):
  output=run/f'actual{repeat}.bin';p=subprocess.run([str(exe),str(libs),str(output)],cwd=run,capture_output=True,text=True,timeout=60,creationflags=0x08000000);(run/f'run{repeat}.local.txt').write_text(p.stdout+p.stderr)
  (run/f'execution{repeat}.local.json').write_text(json.dumps(dict(args=p.args,returncode=p.returncode,stdout=p.stdout,stderr=p.stderr),indent=2)+'\n')
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  assert output.read_bytes()==want;runs.append(dict(path=str(output),sha256=sha(output)))
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_GENUINE_GAME_CLIENT_PROVIDER_LIFETIME',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0)),runs=runs,queries_per_run=16,editor_dependencies_unchanged=543,editor_rebuilt=False,
  verified=['Named Providers/ConnectModule helpers normally load actual isolated copied tier0/vstdlib/server DLLs. Actual module paths,CreateInterface status,004 singleton,vtable/slot0 identity checked. No fake provider answer or original instruction patch.',
   'Two independent processes each obtain actual2/32/24 outputs16times with caller guards and observed singleton vptr preserved. Complete selected game-provider executable sections checked before normal FreeLibrary,foundational providers checked before their own retirement.'],
  limitations=['Only real provider load/factory/player-limit leaf and local module lifetime. No full CEngineAPI game DLL acquisition,game Init/Shutdown callback protocol or full original normal-limit execution.',
   'No native provider implementation/parser/editor integration,rendering or disabled-tracking repair. Original installation and live SFM not modified or controlled.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=result['builds'],protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
