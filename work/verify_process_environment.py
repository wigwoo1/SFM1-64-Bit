"""Genuine CRT environment snapshot vs owned64; static remaining startup audit."""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer,pointer_refs
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-search-entry2/verify-i0wnzf64/results.json';PIN='aec37ce0366f917aefece0823e47d1070585bed90549802ead5522c2f2385176'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):b=s.encode('ascii');return u(len(b))+b
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
 for b in r['builds'].values():protected[b['executable']]=b['sha256']
 for row in r['runs']:protected[row['output']]=row['sha256'];protected[row['physical']]=row['physical_sha256']
 def visit(path):
  p=Path(path).resolve()
  if str(p) in protected:return
  protected[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
  if p.suffix=='.py':
   for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
    if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
 for n in ['source_process_environment_snapshot_candidate.h','probe_process_environment.cpp','build_process_environment.cmd','verify_process_environment.py']:visit(ROOT/'work'/n)
 for p,h in protected.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-environment.local.txt',[
  ('whole OS environment acquisition',0x102f7994,0x102f7a2b),('whole CRT environment constructor',0x102f7663,0x102f773f),
  ('whole getenv helper',0x102e2618,0x102e269f),('whole public getenv',0x102e269f,0x102e2710),('whole getenv unlock',0x102e2710,0x102e2719),
  ('whole multibyte startup',0x102ee95f,0x102ee97d),('whole code-page owner update',0x102ee7c5,0x102ee95f)])
 transfer(im,0x102e4492,0x102f7994);assert im.word(0x102e4498)==0x106c0470;transfer(im,0x102e44b5,0x102f7663);transfer(im,0x102e26f2,0x102e2618);transfer(im,0x102f766c,0x102ee95f)
 os_imports=[imported_service(im,a) for a in [0x1031a098,0x1031a094,0x1031a148]];assert [row['symbol'] for row in os_imports]==['GetEnvironmentStringsW','FreeEnvironmentStringsW','WideCharToMultiByte']
 # Newly closed whole STATIC paths,not executed by this environment gate.
 _,startup_spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-adjustment-static.local.txt',[
  ('whole post-entry addon adjustment',0x10171150,0x1017158a),('whole registry addon discovery',0x101705f0,0x101708cc),('whole addon list maintenance',0x101708d0,0x1017114c),
  ('whole KeyValues save callee',0x10254410,0x1025448e),('whole model loader flush',0x100e66a0,0x100e6787),('whole model loader registered initializer',0x10309b80,0x10309b96)])
 for at,target in [(0x101712ef,0x101705f0),(0x101712fc,0x101708d0),(0x10171021,0x10254410),(0x10309b85,0x100e7eb0),(0x10309b8f,0x102de494)]:transfer(im,at,target)
 assert im.string(0x1035498c)=='addonlist.txt' and im.string(0x103549b8)=='addons' and im.string(0x10322308)=='wb'
 assert im.word(0x10401484)==0x105ce600 and im.word(0x10342b8c+19*4)==0x100e66a0
 assert [(im.string(im.word(0x1040e8e8+i*8)),im.word(0x1040e8ec+i*8)) for i in range(56) if im.word(0x1040e8ec+i*8)==0x1069417c]==[('VMaterialSystem080',0x1069417c)]
 initializer_refs=pointer_refs(im,0x10309b80);assert initializer_refs
 libs=run/'reference';libs.mkdir();engine=libs/'engine.dll';shutil.copyfile(GAME/'engine.dll',engine);protected[str(engine)]=sha(engine)
 pe=im.u32(60);at=im.offset(im.base+im.u32(pe+24+104));imports=[]
 while im.u32(at+12):
  module=im.string(im.base+im.u32(at+12));original=im.u32(at);first=im.u32(at+16);i=0
  while im.word(im.base+original+i*4):
   if module.lower()=='kernel32.dll':imports.append(imported_service(im,im.base+first+i*4))
   i+=1
  at+=20
 import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(row["iat_va"],16):x} {row["symbol"]}\n' for row in imports));protected[str(import_file)]=sha(import_file)
 keys=['VMOD','vmod','VMOD_extra','VGame','VGAME','vcontent','VProject','EMPTY','WITH_EQUALS','WITH_EQUALS=part','MISSING','SystemRoot','']
 query_file=run/'queries.bin';query_file.write_bytes(u(len(keys))+b''.join(text(k) for k in keys));protected[str(query_file)]=sha(query_file)
 profiles=[]
 for index in range(2):
  folder=run/f'profile{index}';folder.mkdir();env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(folder),'TMP':str(folder),'EMPTY':'','WITH_EQUALS':'part=two'}
  if index:env.update(VMOD=str(folder/'mod'),VGame=str(folder/'game'),VContent=str(folder/'content'),VProject=str(folder/'project'))
  # Explicit child-only environment;no inherited private values/logged secrets.
  entries=[key+'='+value for key,value in env.items()];expected=b''
  for phase in range(2):
   expected+=u(phase,len(keys))
   for key in keys:
    match=next((entry[len(key)+1:] for entry in entries if len(entry)>len(key) and entry[len(key)]=='=' and entry[:len(key)].lower()==key.lower()),None)
    expected+=u(int(match is not None))+(text(match) if match is not None else b'')
  (folder/'expected.bin').write_bytes(expected);profiles.append((folder,env,expected))
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_process_environment.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
  exe=run/f'process_environment_{arch}.exe';digest=verify_pe(exe,machine,magic);dump=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(dump);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',dump,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
  if arch=='x64':assert b'engine.dll' not in exe.read_bytes().lower()
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
  for profile,(folder,env,expected) in enumerate(profiles):
   for repeat in range(2):
    wire=folder/f'{arch}-{repeat}.bin';report=folder/f'{arch}-{repeat}.report.local.json';args=[str(exe),str(engine),str(import_file)] if arch=='x86' else [str(exe),'-','-'];args += [str(query_file),str(wire),str(report)]
    p=subprocess.run(args,cwd=folder,env=env,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(folder/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(folder/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout[-1000:],p.stderr[-1000:])
    assert json.loads(p.stdout.strip().splitlines()[-1])==dict(passed=True,queries=len(keys));data=json.loads(report.read_text());assert data==dict(passed=True,queries=len(keys),entries=len(env),process_owners_at_thread_retirement=len(env)+2 if arch=='x86' else 0,original_environment_shutdown_verified=False)
    actual=wire.read_bytes();assert actual==expected,(arch,profile,repeat,len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
    runs.append(dict(architecture=arch,profile=profile,repeat=repeat,output=str(wire),sha256=sha(wire),report=str(report),report_sha256=sha(report)));print(f'PASS {arch} profile{profile} repeat{repeat}:13queries before/after OS mutation',flush=True)
 for p,h in protected.items():assert sha(p)==h,p
 for b in builds.values():assert sha(b['executable'])==b['sha256']
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_ENVIRONMENT_CAPTURE_AND_QUERY_WITH_EXPLICIT_FIXTURE_TEARDOWN',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,environment_spans=spans,static_startup_spans=startup_spans,os_imports=os_imports,model_initializer_refs=[hex(a) for a in initializer_refs],expected=[dict(profile=i,queries=len(keys),phases=2,bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest()) for i,(_,_,expected) in enumerate(profiles)],editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['genuine GetEnvironmentStringsW acquisition,ACP length/copy conversion and FreeEnvironmentStringsW observed/resumed;actual acquired block publication mirrors original caller,whole CRT environment initialization consumes it,publishes owned null-terminated table and readiness,no fabricated environment table',
 'not-ready genuine getenv returns null;initialized case-insensitive exact delimiter/prefix and empty/missing/value-with-equals queries match independent Python and owned64 on2explicit child environment profiles,before/after real child OS update;all original value pointers borrow inside retained exact string owners,contents immutable',
 'whole genuine thread retirement leaves precisely all environment entries/table and one544byte code-page owner with refcount1;these remain live through private image retirement,THEN host test allocator disposes exact retained storage;not claimed as original environment shutdown',
 'native captures actual ANSI OS block,copies owned immutable entries,releases OS block and queries moved owner with fullwidth borrowed views;no original runtime inputs/imports;fresh strict0warning builds,eight process runs total'],
 static_findings=['whole10171150 additionally reads addonlist.txt,removes/adds loose and VPK mounts,invokes registry/addon-discovery and addon-maintenance helpers;whole101708D0 calls whole KeyValues save10254410 with actual wb mode,so this is not read-only setup and all future roots must be disposableD',
 'adjustment tail unconditionally calls engine model loader105CE600 virtual19=100E66A0 through10401484,then material system alias1069417C virtual71;genuine model loader initializer10309B80 calls100E7EB0 and registers10315DB0;accepted engine Connect profile alone does not run that complete owner lifetime or prove material invalidation readiness'],
 limitations=['ASCII sanitized explicit child environments;Unicode/code-page conversion beyond admitted ASCII,mutation through legacy CRT setters,concurrency/invalid null-name behavior and normal original process/environment shutdown remain unverified',
 'host fixture cleanup after discarding private image is explicit,not a bypass proving genuine environment teardown;no full writable-image prediction or all-OS allocator instrumentation',
 'STATIC addon/model/material paths were not executed;complete transitive model/material lifecycle,whole search startup,second gameinfo read/native filesystem backend/editor workflows remain incomplete'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
