"""Typed policy tests against an independent static-derived oracle.

Both executables test OWNED candidate logic. Neither executes original code.
Passing does NOT admit complete original normal-initializer runtime parity.
"""
import json,sys,struct,tempfile,subprocess,re,itertools
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,ENGINE,sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
PRIOR=TEST/'20261203-game-player-limits1/audit-go2h4mms/results.json'
PIN='9007c72016518272e1eb09e91277b9ab34033d16522863b4be6d8133f6d21aec'
FILES=('source_normal_player_limits_candidate.h','probe_normal_player_limits_candidate.cpp','build_normal_player_limits_candidate.cmd','verify_normal_player_limits_candidate.py')
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(ENGINE,run/'normal-limit-static.local.txt',[
  ('whole normal initializer',0x1011d500,0x1011d64e),('SourceTV constructor prefix',0x1030b7c0,0x1030b7e3)])
 assert im.string(0x10349344)=='tv_enable' and im.string(0x10349350)=='Activates SourceTV on server.' and im.string(0x1031ebfc)=='0'
 profiles=[(0,0,0,0),(1,2,32,24),(1,1,64,1),(1,4,8,2),(1,0,32,24),(1,2,65,24),(1,8,4,2),(1,2,32,33)]
 rows=[(*profile,n,*flags) for profile in profiles for n in [-2147483648,-2,-1,0,1,2,3,7,8,23,24,31,32,63,64,2147483647] for flags in itertools.product((0,1),repeat=4)]
 expected=[];state=(0,0,0)
 for present,mn,mx,default,n,tv,hl2,portal,mode in rows:
  lo,cap,start=(mn,mx,default) if present else (1,64,1)
  if lo<1 or cap>64 or lo>cap or start<1 or start>cap:expected.append((1,*state));continue
  # Algebraic oracle: branch on incremented signed command result. Physical
  # max cap for explicit argument remains UNaugmented provider max.
  argument=((n+tv+2**31)%2**32)-2**31
  upper=cap+tv if argument<1 else max(lo,min(argument,cap))
  chosen=max(lo,min(start if argument<1 else argument,upper))
  state=(1,1,1) if (hl2 or portal) and not mode else (lo,upper,max(1,min(64,chosen)))
  expected.append((0,*state))
 input_path=run/'input.bin';input_path.write_bytes(struct.pack('<I',len(rows))+b''.join(struct.pack('<9i',*row) for row in rows));want=struct.pack('<I',len(rows))+b''.join(struct.pack('<4i',*row) for row in expected);(run/'expected.bin').write_bytes(want)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_normal_player_limits_candidate.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=180);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={};outputs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  log=(run/f'build-{arch}.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
  exe=run/f'candidate_{arch}.exe';digest=verify_pe(exe,machine,magic)
  imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(run/f'{arch}-imports.local.txt').write_text(imports)
  names={s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)};assert names=={'kernel32.dll'},names
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=sorted(names))
  for repeat in range(2):
   out=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(input_path),str(out)],capture_output=True,text=True,timeout=30);(run/f'{arch}-{repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);assert out.read_bytes()==want,(arch,repeat,'static-oracle mismatch');outputs.append(dict(path=str(out),sha256=sha(out)))
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='PARTIALLY_VERIFIED_TYPED_NORMAL_LIMIT_CANDIDATE_STATIC_ORACLE_ONLY',verified_utc=datetime.now(timezone.utc).isoformat(),cases=len(rows),repeats_per_arch=2,builds=builds,outputs=outputs,input=str(input_path),input_sha256=sha(input_path),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),guarded_inputs=guard,static_spans=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,checks=['Independent static-derived output oracle; provider present/absent,SourceTV,type/mode gates,negative/zero/large/overflowing int32 arguments,valid/nondefault/rejected provider bounds.','Single maxClients authority borrowed from existing controls/storage; persistent bounds owned by new extension;full-width native ownership,allocation guards,unrelated controls unchanged,retired owner rejection.'],limitations=['No original runtime comparison. Both binaries exercise the owned candidate; static oracle is not substituted original execution.','Command-line parsing,SourceTV ConVar construction,game-client acquisition and hl2/portal/server virtual5C services are delegated typed inputs,not native reconstructed services here. Call ordering/diagnostic effects of these services remain unverified.','Invalid service inputs are rejected transactionally as an explicit candidate admission boundary,not a claim of original fatal behavior. No editor/bootstrap/map integration or disabled-tracking repair.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),cases=len(rows),builds=builds,protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
