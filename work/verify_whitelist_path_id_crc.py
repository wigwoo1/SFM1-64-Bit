"""Cached-CRC query coverage for all configured IDs in the accepted mount profile.

New test extensions only. Production/native cache semantics remain unchanged.
The disabled-tracking reference failure and broader filesystem domains stay open.
"""
import hashlib,json,os,re,shutil,subprocess,sys,tempfile,zlib
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from audit_map_whitelist_composition import decode,check_noncache,check_registry_absent
from verify_map_whitelist_mounted import check_cache
from verify_whitelist_path_id_enumeration import plan,predict,cleanup_registry
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=v.ROOT;TEST=v.TEST
PRIOR=TEST/'20261202-whitelist-tracking-failure4/verify-bqwp3483/results.json';PIN='0a646f9d18edcda588f33d10cadc52c5f309d03541d1f3130d5c4ab4d0c18d95'
FILES=('whitelist_path_id_crc_query_test_fixture.h','probe_whitelist_path_id_crc_reference.cpp','probe_whitelist_path_id_crc_native.cpp','build_whitelist_path_id_crc.cmd','verify_whitelist_path_id_crc.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def query_prediction(paths):
 ids=sorted(paths);assert len(ids)==9;events=predict(paths);records={};physical={};ordinal=0
 wire=bytearray(v.u(len(v.STEPS))+v.u(len(ids))+b''.join(v.text(id) for id in ids)+v.u(len(v.QUERIES))+b''.join(v.text(name) for name in v.QUERIES));rows=[]
 for step,(clients,mode,_,_,_) in enumerate(v.STEPS):
  if clients>1 and mode!=0:
   ordinal+=1
   for event in events:
    if event[0]!=2 or event[1]!=ordinal or not event[5]:continue
    _,_,_,filename,id,_=event;matches=[(root/filename).resolve() for root in paths[id] if (root/filename).is_file()];assert len(matches)==1,('admitted unique physical candidate',id,filename,matches);key=str(matches[0]).lower()
    if key not in physical:physical[key]=zlib.crc32(matches[0].read_bytes())
    records[id.lower(),filename.lower()]=physical[key]
  wire+=v.u(step)
  for id in ids:
   for filename in v.QUERIES:
    crc=records.get((id.lower(),filename.replace('/','\\').lower()));row=(step,id,filename,int(crc is not None),crc if crc is not None else 0x9e3779b9);rows.append(row);wire+=v.u(row[3])+v.u(row[4])
 assert ordinal==6 and len(rows)==810;return bytes(wire),rows
def read_queries(path,paths):
 r=v.Reader(path);assert r.u()==len(v.STEPS);ids=[r.text() for _ in range(r.u())];assert ids==sorted(paths);names=[r.text() for _ in range(r.u())];assert names==v.QUERIES;rows=[]
 for step in range(len(v.STEPS)):
  assert r.u()==step
  for id in ids:
   for name in names:rows.append((step,id,name,r.u(),r.u()))
 assert r.at==len(r.b) and len(rows)==810;return rows
def check_queries(path,expected,expected_wire,paths):
 actual=read_queries(path,paths)
 if actual!=expected:
  first=next((i,a,b) for i,(a,b) in enumerate(zip(actual,expected)) if a!=b);raise AssertionError(('cached-CRC query mismatch: index,actual,independent expectation',first))
 assert path.read_bytes()==expected_wire
 return dict(queries=len(actual),hits=sum(row[3] for row in actual),misses=sum(not row[3] for row in actual),configured_ids=len(paths),files=len(v.QUERIES),states=len(v.STEPS))
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['runs']:
  for field in ('wire','stderr'):guard[row[field]]=row[field+'_sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());libs=run/'providers';libs.mkdir()
 for p in Path(execution['args'][2]).glob('*.dll'):shutil.copyfile(p,libs/p.name);guard[str(p)]=guard[str(libs/p.name)]=sha(p)
 im,spans=verify_installed_ranges(libs/'filesystem_stdio.dll',run/'query-reference.local.txt',[
  ('whole public cached-CRC query adapter',0x100019d0,0x100019df),('whole cached-CRC read/query',0x1001b6b0,0x1001b6e0)])
 assert im.word(0x10048074+0x188)==0x100019d0
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whitelist_path_id_crc.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={}
 for arch,name,log in [('x86','whitelist_path_id_crc_reference_x86.exe','build.log'),('x64','whitelist_path_id_crc_native_x64.exe','native-build.log')]:
  exe=run/name;content=(run/log).read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I),content;digest=verify_pe(exe,0x14c if arch=='x86' else 0x8664,0x10b if arch=='x86' else 0x20b);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(run/(arch+'-imports.local.txt')).write_text(listing);imports={name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)};assert imports==({'kernel32.dll','advapi32.dll'} if arch=='x86' else {'kernel32.dll'});builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=sorted(imports))
 assert not any(name in Path(builds['x64']['executable']).read_bytes().lower() for name in (b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
 runs=[]
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source,game=v.fixtures(root,1);combined=v.map_fixtures(root,expected,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined);paths=plan(root);(current/'mounts.bin').write_bytes(v.u(len(paths))+b''.join(v.text(id)+v.u(len(roots))+b''.join(v.text(str(p)) for p in roots) for id,roots in paths.items()));ids_file=current/'query-ids.bin';ids_file.write_bytes(v.u(len(paths))+b''.join(v.text(id) for id in sorted(paths)))
  expected_queries,expected_rows=query_prediction(paths);expected_file=current/'expected-query-matrix.bin';expected_file.write_bytes(expected_queries)
  env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+value for k,value in env.items()];(current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries));report=current/'actual.local.json';args=list(execution['args']);args[0]=builds['x86']['executable'];args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[10]=str(current/'combined.bin');args.append(str(ids_file))
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr[-3000:]);data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired'];check_registry_absent(report);assert v.file_tree(root)==expected;v.check_wire(Path(str(report)+'.wire.bin'),root,1,current,source,game)
  reference=Path(str(report)+'.map.bin');rows,replay=decode(reference);check_noncache(rows);states=check_cache(rows,paths);(current/'clock-replay.bin').write_bytes(replay);reference_queries=Path(str(reference)+'.path-ids');query_summary=check_queries(reference_queries,expected_rows,expected_queries,paths)
  natives=[]
  for native_repeat in range(2):
   output=current/f'native{native_repeat}.bin';p=subprocess.run([builds['x64']['executable'],str(root/'game/mod'),'1',str(current/'clock-replay.bin'),str(output),str(current/'mounts.bin'),str(ids_file)],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(current/f'native{native_repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);owned,_=decode(output);check_noncache(owned);check_cache(owned,paths);assert output.read_bytes()==reference.read_bytes(),(repeat,native_repeat,'whole owner/effect wire mismatch');queries=Path(str(output)+'.path-ids');assert check_queries(queries,expected_rows,expected_queries,paths)==query_summary;assert queries.read_bytes()==reference_queries.read_bytes();natives.append(dict(path=str(output),sha256=sha(output),queries=str(queries),queries_sha256=sha(queries)))
  runs.append(dict(repeat=repeat,report=str(report),report_sha256=sha(report),reference=str(reference),reference_sha256=sha(reference),reference_queries=str(reference_queries),reference_queries_sha256=sha(reference_queries),expected_queries=str(expected_file),expected_queries_sha256=sha(expected_file),query_ids=str(ids_file),query_ids_sha256=sha(ids_file),natives=natives,mount_plan=str(current/'mounts.bin'),mount_plan_sha256=sha(current/'mounts.bin'),clock_replay=str(current/'clock-replay.bin'),clock_replay_sha256=sha(current/'clock-replay.bin'),states=states,query_summary=query_summary));print('PASS repeat',repeat,query_summary,'and two native repetitions',flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_CONFIGURED_PATH_ID_CRC_QUERIES',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=guard,spans=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,production_logic_changed=False,verified=['Actual original cached-CRC query adapter for all9configured IDs after each of10whole map states;810queries per run and complete previous owner/effect wire equal independent native x64 and Python predictions.', 'Prefix/suffix output guards and miss sentinel preserved;every selected live allocation unchanged by each query. Native actual alias-record map unchanged. Original whole private retired engine image and provider executable sections checked,private image unmapped and exclusively owned registry retired.'],boundaries=['Enabled-tracking prepared ordinary ASCII directory-mount profile,unique physical source per candidate/ID. No null/invalid IDs,new case-normalization domain,VPK/duplicate precedence/concurrency/reparse/failure policy claim.', 'No full native filesystem/bootstrap/CGameServer/editor integration or rendering improvement. Clock samples replay genuine returns,not a native clock backend. Disabled-tracking reference failure remains separate and uncorrected;normal caller invariants unverified.', 'No production/native cache logic or frozen checkpoint changed;test coverage only. Original application not launched/controlled,installation/sessions read-only.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
