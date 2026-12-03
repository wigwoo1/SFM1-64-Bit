"""Genuine tier0 command integer prerequisite, not whole normal-init parity."""
import json,sys,struct,tempfile,subprocess,re,shutil
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,ENGINE,sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
PRIOR=TEST/'20261203-normal-limits-candidate2/verify-w_jqv1at/results.json'
PIN='834192600a6d07b90b64fb26d9383bbc64420376a7b6b3b7e8cf0c2ddd755a18'
FILES=('probe_normal_limit_command_line_reference.cpp','build_normal_limit_command_line_reference.cmd','verify_normal_limit_command_line_reference.py')
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 source=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers/tier0.dll';libs=run/'providers';libs.mkdir();provider=libs/'tier0.dll';shutil.copyfile(source,provider);guard[str(provider)]=sha(provider)
 im,spans=verify_installed_ranges(provider,run/'command-integer.local.txt',[
  ('whole CommandLine exported singleton getter',0x10001b50,0x10001b56),
  ('whole first matching parameter search',0x10001f10,0x10001f53),
  ('whole integer parameter lookup',0x10002000,0x10002045)])
 assert im.word(0x1003a050)==0x1002f434 and im.word(0x1002f434+28)==0x10002000
 assert im.word(0x1002f434)==0x10001c90 and im.word(0x1002f434+40)==0x10001f10
 _,engine_spans=verify_installed_ranges(ENGINE,run/'tv-service-static.local.txt',[
  ('whole SourceTV static constructor',0x1030b7c0,0x1030b7ef),
  ('whole SourceTV callback',0x1011df00,0x1011df29),
  ('whole SourceTV cleanup trampoline',0x10316960,0x1031696a)])
 cases=[(['owned'],'absent'),(['owned','-maxplayers'],'trailing'),(['owned','-other','4'],'unrelated'),(['-maxplayers','7'],'argv0 excluded')]
 for token in ['0','1','2','24','32','64','2147483647','0002','2tail','abc','-2','-0','+2','+0','-other','+command']:
  for prefix in [[],['-unrelated','8']]:cases.append((['owned',*prefix,'-maxplayers',token],token))
 cases += [(['owned','-maxplayers','2','-maxplayers','32'],'first duplicate'),(['owned','-maxplayers','-other','-maxplayers','24'],'first missing value wins')]
 def oracle(args):
  if '-maxplayers' not in args[1:]:return -1
  i=args.index('-maxplayers',1)
  if i+1==len(args) or args[i+1][0] in '+-':return -1
  match=re.match(r'\d+',args[i+1]);return int(match[0]) if match else 0
 expected=[oracle(args) for args,_ in cases];wire=struct.pack('<I',len(cases))
 for args,_ in cases:
  wire+=struct.pack('<I',len(args))
  for arg in args:raw=arg.encode('ascii');wire+=struct.pack('<I',len(raw))+raw
 input_path=run/'input.bin';input_path.write_bytes(wire);want=struct.pack('<I',len(cases))+struct.pack('<'+'i'*len(expected),*expected)
 (run/'expected.bin').write_bytes(want);(run/'cases.local.json').write_text(json.dumps([dict(argv=args,label=label,expected=value) for (args,label),value in zip(cases,expected)],indent=2)+'\n')
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_normal_limit_command_line_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=180);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=run/'normal_command_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);runs=[]
 for repeat in range(2):
  output=run/f'actual{repeat}.bin';p=subprocess.run([str(exe),str(provider),str(input_path),str(output)],capture_output=True,text=True,timeout=45,creationflags=0x08000000);(run/f'run{repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  actual=output.read_bytes();assert actual==want,(repeat,[(cases[i],a,b) for i,(a,b) in enumerate(zip(struct.unpack('<'+'i'*len(cases),actual[4:]),expected)) if a!=b]);runs.append(dict(path=str(output),sha256=sha(output)))
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_ORIGINAL_COMMAND_INTEGER_PREREQUISITE',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0)),runs=runs,cases=len(cases),query_repeats_per_case=2,input=str(input_path),input_sha256=sha(input_path),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),reference_spans=spans,source_tv_static_spans=engine_spans,editor_dependencies_unchanged=543,editor_rebuilt=False,
  findings=['Real copied tier0 normally initialized;actual export/singleton/vtable/create/slot7 identities verified. Actual input argv submitted,actual integer queries run twice,against independently prepared expectations.','Missing/trailing and plus/minus-leading values return default-1. First matching parameter after argv0 wins; first missing value does not use later duplicate. Admitted decimal prefix and nondigit cases match expectations.','Each query preserves supplied input storage and observed0x810-byte singleton window. All actual provider executable sections unchanged;loaded reference released.','SourceTV full static constructor/cleanup and callback authenticated. Callback checks the referenced control at+30h and calls normal initializer if nonzero. Exact reference-construction semantics and dynamic callback reentrancy remain unverified.'],
  limitations=['This is command-line prerequisite runtime verification,NOT whole normal initializer runtime comparison. SourceTV constructor/callback itself not executed.','No native command-line parser implemented/compared. Neither arbitrary token/quoting/case behavior nor overflow conversion generalized from this corpus.','No original SFM launch/control/install writes,editor build/render test or disabled-tracking repair. Existing candidate gate remains PARTIALLY VERIFIED.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),cases=len(cases),builds=result['builds'],protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
