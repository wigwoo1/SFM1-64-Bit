"""Strict real whole-map enumeration trace versus owned x64 and Python model.

Prepared ordinary directory mounts;not a complete filesystem or checksum cache.
The earlier disabled-tracking reference crash is not bypassed or marked fixed.
"""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile,winreg
from pathlib import Path
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=v.ROOT;TEST=v.TEST
PRIOR=TEST/'20261202-map-composition-audit1/results.json';PIN='b6b8d984db8c49874b5d3888ecc9ea647c62f20371dc6bd3f1e19a4f9532de4a'
FILES=('whitelist_mounted_directory_test_fixture.h','source_whitelist_path_id_enumeration_candidate.h','mounted_whitelist_observation_reference_fixture.h','probe_mounted_whitelist_observation_reference.cpp','probe_whitelist_path_id_enumeration_native.cpp','build_mounted_whitelist_observation_reference.cmd','verify_whitelist_path_id_enumeration.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def cleanup_registry(report):
 p=Path(str(report)+'.registry-name.local.txt')
 if not p.exists():return
 name=p.read_text();assert re.fullmatch(r'Software\\SFM64DisposableOuter_\d+_\d+',name)
 def remove(parent,leaf):
  try:key=winreg.OpenKey(parent,leaf,0,winreg.KEY_ALL_ACCESS|winreg.KEY_WOW64_32KEY)
  except FileNotFoundError:return
  while True:
   try:child=winreg.EnumKey(key,0)
   except OSError:break
   remove(key,child)
  winreg.CloseKey(key);winreg.DeleteKeyEx(parent,leaf,winreg.KEY_WOW64_32KEY,0)
 remove(winreg.HKEY_CURRENT_USER,name)
 try:
  with winreg.OpenKey(winreg.HKEY_CURRENT_USER,name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('disposable registry branch retained')
 except FileNotFoundError:pass
def plan(root):
 _,paths,_=v.search_oracle(root,0);paths['LOGDIR']=[str(root/'game/mod')];paths['SKIN']=[str(root/'game/platform/skins/owned-skin')];return {k:[Path(p) for p in rows] for k,rows in sorted(paths.items()) if rows}
def decode(path):
 r=v.Reader(path);events=[]
 while r.at<len(r.b):
  tag,step,depth=r.u(),r.u(),r.u();name=r.text()
  if tag==0:mode=r.u();events.append((tag,step,depth,name,mode,[r.text() for _ in range(r.u())]))
  elif tag==1:events.append((tag,step,depth,name,r.text()))
  else:assert tag==2;events.append((tag,step,depth,name,r.text(),r.u()))
 assert r.at==len(r.b);return events
def predict(paths):
 ids=sorted(paths);events=[]
 for step,(mode,map_name) in enumerate([(1,'bench'),(1,'second'),(2,'bench'),(1,'missing'),(1,'bench.bsp'),(1,'bench')],1):
  rules=[]
  if mode==1:
   for filename in ['pure_server_whitelist.txt','maps/'+map_name+'_whitelist.txt']:
    for key,value in v.RULES.get(filename,[]):
     category=1 if key.endswith('...') else 2 if key.endswith('*.*') else 0;rules.append(dict(category=category,key=(key[:-3] if category else key).replace('/','\\'),sequence=len(rules),crc='check_crc' in value))
  def policy(name):
   choices=[]
   for r in rules:
    if (r['category']==0 and r['key']==name) or (r['category']==1 and name.startswith(r['key'])) or (r['category']==2 and name.startswith(r['key']) and '\\' not in name[len(r['key']):]):choices.append(r)
   return int(max(choices,key=lambda r:r['sequence'])['crc']) if choices else 0
  def walk(name,mode,depth=0):
   pattern=name if mode==0 else name.rstrip('\\')+'\\*.*';parent,_,base=pattern.rpartition('\\');prefix=parent+'\\' if parent else '.\\';events.append((0,step,depth,name,mode,ids))
   for id in ids:
    events.append((1,step,depth,pattern,id));seen=set()
    for root in paths[id]:
     directory=root/parent
     if not directory.is_dir():continue
     for item in os.scandir(directory):
      filename=item.name
      if base!='*.*' and filename.lower()!=base.lower():continue
      if filename.lower() in seen:continue
      seen.add(filename.lower())
      if filename.startswith('.'):continue
      child=prefix+filename
      if item.is_dir():
       if mode==2:walk(child,mode,depth+1)
      else:events.append((2,step,depth,child,id,policy(child)))
  for r in sorted(rules,key=lambda r:({0:0,2:1,1:2}[r['category']],r['key'])):
   if r['crc']:walk(r['key'],{0:0,2:1,1:2}[r['category']])
 return events
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['original_runs']:
  for field in ('report','map_wire'):guard[row[field]]=row[field+'_sha256']
 for name in FILES:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 source_execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());provider=Path(source_execution['args'][2]);libs=run/'providers';libs.mkdir()
 for p in provider.glob('*.dll'):shutil.copyfile(p,libs/p.name);guard[str(p)]=guard[str(libs/p.name)]=sha(p)
 _,spans=verify_installed_ranges(libs/'filesystem_stdio.dll',run/'enumeration-reference.local.txt',[
  ('whole public ID collection and cache entry',0x10011010,0x100111b9),('whole recursive worker',0x10010ca0,0x10010feb),('whole parent-directory fallback',0x10025440,0x100254ea),('whole tracking open admission',0x100017a0,0x10001860),('whole CRC refresh open',0x1001b6e0,0x1001b790)])
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_mounted_whitelist_observation_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
 builds={}
 for arch,name,log in [('x86','mounted_whitelist_observation_reference_x86.exe','build.log'),('x64','whitelist_path_id_enumeration_native_x64.exe','native-build.log')]:
  exe=run/name;text=(run/log).read_text();assert not re.search(r'\b(?:warning|error)\b',text,re.I),text;digest=verify_pe(exe,0x14c if arch=='x86' else 0x8664,0x10b if arch=='x86' else 0x20b);builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0)
 runs=[]
 for repeat in range(2):
  current=run/f'repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source,game=v.fixtures(root,1);combined=v.map_fixtures(root,expected,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined);paths=plan(root);mounts=v.u(len(paths))+b''.join(v.text(id)+v.u(len(rows))+b''.join(v.text(str(p)) for p in rows) for id,rows in paths.items());(current/'mounts.bin').write_bytes(mounts)
  env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+s for k,s in env.items()];(current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries));report=current/'actual.local.json';args=list(source_execution['args']);args[0]=builds['x86']['executable'];args[1:5]=[str(libs/'engine.dll'),str(libs),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[10]=str(current/'combined.bin')
  try:p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  finally:cleanup_registry(report)
  (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr[-4000:]);assert v.file_tree(root)==expected;v.check_wire(Path(str(report)+'.wire.bin'),root,1,current,source,game);data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped']
  reference=Path(str(report)+'.map.bin.enumeration');observed=decode(reference);prediction=predict(paths);(current/'prediction.local.json').write_text(json.dumps(prediction,indent=2));assert observed==prediction,next(((i,a,b) for i,(a,b) in enumerate(zip(observed,prediction)) if a!=b),(len(observed),len(prediction)))
  native=current/'native.bin';p=subprocess.run([builds['x64']['executable'],str(root/'game/mod'),str(current/'mounts.bin'),str(native)],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(current/'native.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);assert native.read_bytes()==reference.read_bytes()
  runs.append(dict(repeat=repeat,report=str(report),report_sha256=sha(report),reference=str(reference),reference_sha256=sha(reference),native=str(native),native_sha256=sha(native),mount_plan=str(current/'mounts.bin'),mount_plan_sha256=sha(current/'mounts.bin'),events=len(observed),workers=sum(x[0]==0 for x in observed),finds=sum(x[0]==1 for x in observed),callbacks=sum(x[0]==2 for x in observed),path_ids=len(paths)));print('PASS repeat',repeat,'events',len(observed),flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_PATH_ID_ENUMERATION',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=guard,spans=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,boundaries=['Actual whole startup/map reference;native prepared directory mount plan and parsed existing rule authorities;not full native bootstrap or filesystem. No checksum cache implementation/equality claim.', 'Exact chronological worker/find/policy-return stream checked for ordinary ASCII fixture paths with one source of each target per ID. General VPK/duplicate-file precedence/concurrency/reparse semantics not proved.', 'Earlier disabled-tracking private reference crash and complete map checksum comparison remain unresolved. No original runtime/control/install writes. Native owns no original object layout or runtime dependency.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
