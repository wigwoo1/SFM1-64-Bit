"""Whole original normal-limit call with real startup/game/SourceTV services.

Only admitted mod/TF2 profiles; not whole map/bootstrap/editor acceptance.
"""
import json,sys,struct,tempfile,subprocess,re,shutil,os
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from audit_game_service_player_limits import ROOT,TEST,sha,SERVER
from verify_composed_base_voice import verify_pe
from verify_whitelist_path_id_enumeration import cleanup_registry
from audit_map_whitelist_composition import check_registry_absent
PRIOR=TEST/'20261203-normal-dispatch-audit1/audit-er2m15bl/results.json'
PIN='8a733da1910c05159dad048c9cd485ede648a0752ab784583c1f6ffb86f3bd50'
FILES=('derived_normal_player_limit_reference_fixture.h','probe_derived_normal_player_limit_reference.cpp','build_derived_normal_player_limit_reference.cmd','verify_derived_normal_player_limit_reference.py','source_derived_normal_player_limits_candidate.h','probe_derived_normal_player_limit_native.cpp')
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 # Rejected reference evidence inherited by guarded_inputs; no passing runs.
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 libs=run/'providers';libs.mkdir();source=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers'
 for path in [*source.glob('*.dll'),SERVER]:
  dest=libs/path.name;shutil.copyfile(path,dest);guard[str(dest)]=sha(path)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_derived_normal_player_limit_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={}
 for arch,name,log,machine,magic in [('x86','derived_normal_player_limit_reference_x86.exe','build.log',0x14c,0x10b),('x64','normal_player_limit_native_x64.exe','native-build.log',0x8664,0x20b)]:
  content=(run/log).read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I),content;exe=run/name;builds[arch]=dict(executable=str(exe),sha256=verify_pe(exe,machine,magic),warnings=0)
 execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());runs=[]
 cases=[(tv,n) for tv in (0,1) for n in (-1,0,1,2,24,32,64,2147483647)]+[(0,32)]
 want=struct.pack('<I',17);native_input=struct.pack('<I',17);effect=struct.pack('<I',17)
 for i,(tv,n) in enumerate(cases):
  argument=((n+tv+2**31)%2**32)-2**31;upper=32+tv if argument<1 else max(2,min(argument,32));chosen=max(2,min(24 if argument<1 else argument,upper));want+=struct.pack('<4i',0,2,upper,chosen);native_input+=struct.pack('<9i',1,2,32,24,n,tv,0,0,0)
  repetitions=2 if tv else 1;effect+=struct.pack('<5I',i,1,repetitions,repetitions,repetitions)
  message='maxplayers set to %i (extra slot was added for SourceTV)\n' if tv else 'maxplayers set to %i\n'
  effect+=(v.text(message)+struct.pack('<i',chosen))*repetitions
 (run/'expected.bin').write_bytes(want);(run/'expected-effects.bin').write_bytes(effect);(run/'native-input.bin').write_bytes(native_input)
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source_info,game=v.fixtures(root,1);(current/'parser.bin').write_bytes(parser);(current/'unused.bin').write_bytes(b'')
  env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+value for k,value in env.items()];(current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries))
  report=current/'actual.local.json';args=list(execution['args']);args[0]=builds['x86']['executable'];args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[10]=str(current/'unused.bin')
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);(current/'execution.local.json').write_text(json.dumps(dict(args=args,returncode=p.returncode),indent=2)+'\n');assert p.returncode==0,(p.returncode,p.stdout,p.stderr[-3500:])
  data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired'];check_registry_absent(report);assert v.file_tree(root)==expected;v.check_wire(Path(str(report)+'.wire.bin'),root,1,current,source_info,game)
  reference=Path(str(report)+'.normal.bin');events=Path(str(reference)+'.events');assert reference.read_bytes()==want,('original normal-limit mismatch',reference);assert events.read_bytes()==effect,('original callback/effect mismatch',events)
  natives=[]
  for k in range(2):
   output=current/f'native{k}.bin';p=subprocess.run([builds['x64']['executable'],str(run/'native-input.bin'),str(output)],capture_output=True,text=True,timeout=45);(current/f'native{k}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);assert output.read_bytes()==want and output.read_bytes()==reference.read_bytes();assert Path(str(output)+'.events').read_bytes()==effect;natives.append(dict(path=str(output),sha256=sha(output)))
  runs.append(dict(report=str(report),report_sha256=sha(report),reference=str(reference),reference_sha256=sha(reference),events=str(events),events_sha256=sha(events),natives=natives));print('PASS complete original normal-limit repeat',repeat,flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_ORIGINAL_NORMAL_PLAYER_LIMIT_VALUES_AND_CALLBACK_EFFECTS',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,builds=builds,runs=runs,cases=17,editor_dependencies_unchanged=543,editor_rebuilt=False,limitations=['Admitted genuine mod context/TF2 provider,not every hl2/portal/provider absence/invalid service profile from broader typed-policy tests.','Native reproduces normal limit values using delegated service/control inputs;does not yet implement full SourceTV callback/registry/game module acquisition or command-line parser.','Original startup and normal call use genuine services,with explicit borrowed actual game-client binding boundary rather than full engine game-DLL acquisition. No whole map/editor/rendering test or disabled-tracking repair.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
