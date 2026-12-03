"""Whole enabled-tracking map whitelist with actual mounted provider services.

The disabled-tracking reference failure remains explicit and uncorrected.
Native borrows a prepared directory-mount plan,not a full application filesystem.
"""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile,zlib
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from audit_map_whitelist_composition import decode,check_noncache,check_registry_absent
from verify_whitelist_path_id_enumeration import plan,predict,cleanup_registry
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=v.ROOT;TEST=v.TEST
PRIOR=TEST/'20261202-whitelist-path-id2/verify-td43y8v3/results.json';PIN='067a15ca9861772d61efa39843b434306aa7538c36a0caa26669c2894056aabd'
FILES=('source_pure_whitelist_mounted_crc_candidate.h','probe_map_whitelist_mounted_native.cpp','build_map_whitelist_mounted.cmd','verify_map_whitelist_mounted.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def check_cache(rows,paths):
 events=predict(paths);physical={};records={};ordinal=0;summary=[]
 for i,(state,row) in enumerate(zip(v.STEPS,rows)):
  clients,mode,_,_,_=state;enabled=clients>1 and mode!=0;candidates=[];calls=[];hashes=0
  if enabled:
   ordinal+=1
   for event in events:
    if event[1]!=ordinal:continue
    if event[0]==0 and event[2]==0:calls.append((event[3],event[4]))
    if event[0]!=2:continue
    _,_,_,filename,id,accepted=event;candidates.append(filename)
    if not accepted:continue
    matches=[(root/filename).resolve() for root in paths[id] if (root/filename).is_file()];assert len(matches)==1,('one physical source per candidate/ID in admitted fixture',id,filename,matches)
    key=str(matches[0]).lower()
    if key not in physical:physical[key]=zlib.crc32(matches[0].read_bytes());hashes+=1
    records[id.lower(),filename.lower()]=physical[key]
  assert row['calls']==calls and row['candidates']==sorted(candidates) and row['hashes']==hashes,(i,'enumeration/hash effects',row['hashes'],hashes)
  for filename in v.QUERIES:
   crc=records.get(('game',filename.replace('/','\\').lower()));want=(int(crc is not None),crc if crc is not None else 0x9e3779b9);assert row['queries'][filename]==want,(i,filename,row['queries'][filename],want)
  summary.append(dict(step=i,enabled=enabled,physical_checksums=len(physical),alias_records=len(records),hashes=hashes,callbacks=len(candidates),requests=len(calls)))
 assert ordinal==6;return summary
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['runs']:
  for field in ('report','reference','native','mount_plan'):guard[row[field]]=row[field+'_sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());libs=run/'providers';libs.mkdir()
 for p in Path(execution['args'][2]).glob('*.dll'):shutil.copyfile(p,libs/p.name);guard[str(p)]=guard[str(libs/p.name)]=sha(p)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_map_whitelist_mounted.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={}
 for arch,name,log in [('x86','whole_map_whitelist_reference_x86.exe','build.log'),('x64','map_whitelist_mounted_native_x64.exe','native-build.log')]:
  exe=run/name;content=(run/log).read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I),content;digest=verify_pe(exe,0x14c if arch=='x86' else 0x8664,0x10b if arch=='x86' else 0x20b);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(run/(arch+'-imports.local.txt')).write_text(listing);imports={s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)};assert imports==({'kernel32.dll','advapi32.dll'} if arch=='x86' else {'kernel32.dll'});builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=sorted(imports))
 assert not any(name in Path(builds['x64']['executable']).read_bytes().lower() for name in (b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
 runs=[]
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source,game=v.fixtures(root,1);combined=v.map_fixtures(root,expected,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined);paths=plan(root);(current/'mounts.bin').write_bytes(v.u(len(paths))+b''.join(v.text(id)+v.u(len(roots))+b''.join(v.text(str(p)) for p in roots) for id,roots in paths.items()))
  env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[key+'='+value for key,value in env.items()];(current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries));report=current/'actual.local.json';args=list(execution['args']);args[0]=builds['x86']['executable'];args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[10]=str(current/'combined.bin')
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr[-3000:]);data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired'];check_registry_absent(report);assert v.file_tree(root)==expected;v.check_wire(Path(str(report)+'.wire.bin'),root,1,current,source,game)
  reference=Path(str(report)+'.map.bin');rows,replay=decode(reference);check_noncache(rows);summary=check_cache(rows,paths);(current/'clock-replay.bin').write_bytes(replay)
  natives=[]
  for native_repeat in range(2):
   output=current/f'native{native_repeat}.bin';p=subprocess.run([builds['x64']['executable'],str(root/'game/mod'),'1',str(current/'clock-replay.bin'),str(output),str(current/'mounts.bin')],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(current/f'native{native_repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);owned,_=decode(output);check_noncache(owned);check_cache(owned,paths);assert output.read_bytes()==reference.read_bytes(),(repeat,native_repeat,'complete mounted map wire mismatch');natives.append(dict(path=str(output),sha256=sha(output)))
  runs.append(dict(repeat=repeat,report=str(report),report_sha256=sha(report),reference=str(reference),reference_sha256=sha(reference),natives=natives,mount_plan=str(current/'mounts.bin'),mount_plan_sha256=sha(current/'mounts.bin'),clock_replay=str(current/'clock-replay.bin'),clock_replay_sha256=sha(current/'clock-replay.bin'),states=summary));print('PASS original repeat',repeat,'and two native repeats;10whole map states',flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_ENABLED_TRACKING_MOUNTED_MAP_WHITELIST',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=guard,editor_dependencies_unchanged=543,editor_rebuilt=False,verified=['Genuine original whole startup/registered controls/server/whole map/cache/timers/cleanup with full private image prediction. Independent x64 orchestration/rules/real-file checksums and Python mounted enumeration/cache predictions match complete declared wire.', 'Original first populated state hashes2physical files;root-dot callback spellings reject top-level exact rules as observed. Per-ID alias records share physical CRCs;replacement and all-files/skip paths retain cached checksums.'],boundaries=['ENABLED tracking and prepared ordinary ASCII directory mounts only. Disabled-tracking private reference still crashes at filesystem RVA1BA27;this passing profile does not resolve or silently remove that evidence. Full all-profile verifier remains unaccepted.', 'No full native filesystem/bootstrap/CGameServer/editor integration;real clock samples replayed,not a native clock backend. Original environment normal destruction and successful Steam/language routes remain unverified.', 'One physical candidate source per ID in this corpus;generic duplicate precedence,VPK/archive,concurrency/reparse/failure policy not established. Original engine/provider executable bytes unchanged. No original SFM process/control/install writes.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,guarded=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
