"""Genuine registered fps_max lifecycle in the accepted enabled startup context.

Original x86 reference only; no native registry or whole-map equivalence claim.
"""
import json,sys,tempfile,subprocess,re,shutil,os,struct
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from audit_map_whitelist_composition import decode,check_noncache
from verify_map_whitelist_mounted import check_cache
from verify_whitelist_path_id_enumeration import plan
from audit_game_service_player_limits import ROOT,TEST,ENGINE,sha
from verify_composed_base_voice import verify_pe
from verify_whitelist_path_id_enumeration import cleanup_registry
from audit_map_whitelist_composition import check_registry_absent
from verify_sliding_door_spawn import verify_installed_ranges
PRIOR=TEST/'20261203-map-service-schedule1/audit-rbo11ht9/results.json'
PIN='72eba71cf17f430d0989cba5b4bdd840d5f41b91d268426d45c37ab79ab58348'

def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8387
 guard[str(PRIOR)]=PIN
 for name in ('fps_map_composition_reference_fixture.h','probe_fps_map_reference.cpp','build_fps_map_reference.cmd','verify_fps_map_reference.py'):
  p=ROOT/'work'/name;guard[str(p)]=sha(p)
 for p,h in guard.items():assert sha(p)==h,p
 _,spans=verify_installed_ranges(ENGINE,run/'control-registration.local.txt',[
  ('whole public register',0x101ce440,0x101ce45b),('whole public unregister',0x101ce460,0x101ce46f),
  ('whole pending registration',0x1024e470,0x1024e51c),('whole module unregistration',0x1024e520,0x1024e569),
  ('whole common Create',0x1024f990,0x1024fb04),('whole destructor',0x1024f880,0x1024f8b7),
  ('whole string setter',0x1024ea70,0x1024ebb6),('whole reset',0x1024ee80,0x1024ee93),
  ('whole fps constructor',0x10310ae0,0x10310b07),('whole fps cleanup',0x10318a30,0x10318a3a)])
 libs=run/'providers';shutil.copytree(TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers',libs)
 for p in libs.glob('*.dll'):guard[str(p)]=sha(p)
 build=subprocess.run(['cmd','/c',str(ROOT/'work/build_fps_map_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
 (run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=run/'fps_map_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
 execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text())
 expected=struct.pack('<I',5)
 for i,n in enumerate((300,30,30,300,300)):expected+=struct.pack('<Iif',i,n,float(n))+v.text(str(n))
 expected_file=run/'expected-fps.bin';expected_file.write_bytes(expected);guard[str(expected_file)]=sha(expected_file)
 runs=[]
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';tree,parser,source,game=v.fixtures(root,1)
  combined=v.map_fixtures(root,tree,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined)
  env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+val for k,val in env.items()]
  (current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries))
  report=current/'actual.local.json';args=list(execution['args']);args[0]=str(exe);args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[8]='1';args[10]=str(current/'combined.bin')
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr)
  (current/'execution.local.json').write_text(json.dumps(dict(args=args,returncode=p.returncode),indent=2)+'\n')
  assert p.returncode==0,(repeat,p.returncode,p.stdout,p.stderr[-3500:])
  data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired']
  check_registry_absent(report);assert v.file_tree(root)==tree
  wire=Path(str(report)+'.wire.bin');v.check_wire(wire,root,1,current,source,game)
  map_wire=Path(str(report)+'.map.bin');rows,_=decode(map_wire);check_noncache(rows);summary=check_cache(rows,plan(root))
  fps=Path(str(report)+'.fps.bin');assert fps.read_bytes()==expected,('fps mismatch',fps)
  runs.append(dict(report=str(report),report_sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),map_wire=str(map_wire),map_wire_sha256=sha(map_wire),fps_wire=str(fps),fps_wire_sha256=sha(fps),map_states=summary))
  print('PASS original registered fps construction/set30/same/reset/reset/retirement and prior map helper states',repeat,flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_ORIGINAL_REGISTERED_FPS_LIFECYCLE',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,ranges=spans,
  builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0)),runs=runs,expected_wire=str(expected_file),expected_wire_sha256=sha(expected_file),
  original_runs=2,states_per_run=5,editor_dependencies_unchanged=543,editor_rebuilt=False,
  limitations=['Original reference only. No new native registry/control implementation or x64 comparison.','Enabled startup profile1 only; previous admitted whitelist helper exercised,not whole map1011EE10/plugin service.','Static constructor order and this selected genuine registration composition do not establish full application bootstrap/shutdown. Disabled-tracking CRC failure remains unresolved.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(guard),builds=result['builds']),indent=2))
if __name__=='__main__':main(sys.argv[1])
