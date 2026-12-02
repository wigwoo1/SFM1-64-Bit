"""Whole explicit gameinfo sections under real public nonfatal log policy."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-gameinfo-crt2/verify-6hrnglap/results.json';PIN='3e62fbe105ee6c69a62b8d566c20ac8ce485445dad5987e61849689fc6d863fa'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*values):return struct.pack('<'+'I'*len(values),*values)
def text(s):b=s.encode('ascii');return u(len(b))+b
def node(key,*children,value=None):return dict(key=key,children=list(children),value=value)
def tree(n):return text(n['key'])+u(int(n['value'] is not None))+(text(n['value']) if n['value'] is not None else b'')+u(len(n['children']))+b''.join(tree(c) for c in n['children'])
def render(n):return '"'+n['key']+'" '+('"'+n['value']+'"' if n['value'] is not None else '{ '+' '.join(render(c) for c in n['children'])+' }')
def first(n,key):return next((c for c in n['children'] if c['key'].lower()==key.lower()),None)
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
 for arch,b in r['builds'].items():
  protected[b['executable']]=b['sha256']
  for repeat in range(2):protected[str(PRIOR.parent/f'{arch}-{repeat}.bin')]=r['expected']['sha256']
 def visit(path):
  p=Path(path).resolve()
  if str(p) in protected:return
  protected[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
  if p.suffix=='.py':
   for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
    if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
 for n in ['source_gameinfo_sections_candidate.h','probe_gameinfo_sections.cpp','build_gameinfo_sections.cmd','verify_gameinfo_sections.py']:visit(ROOT/'work'/n)
 for p,h in protected.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-sections.local.txt',[
  ('whole section loader',0x101720d0,0x101721f4),('whole error reporter',0x10171e80,0x10171f08),('whole explicit reader',0x10171fc0,0x101720c7),
  ('whole bounded path copy',0x10250760,0x10250786),('whole path append slash',0x102510f0,0x1025113c),('whole path concatenate',0x102508b0,0x1025090d),('whole path slash conversion',0x10250dc0,0x10250de6),('whole diagnostic format',0x10250830,0x1025085c),('whole parser diagnostic reporter',0x10252220,0x102522b1)])
 for at,target in [(0x101720ff,0x10250760),(0x10172110,0x102510f0),(0x10172128,0x102508b0),(0x10172136,0x10250dc0),(0x10172142,0x10171fc0),(0x10172160,0x10171e80),(0x10172182,0x102531f0),(0x1017218f,0x10253a70),(0x101721a4,0x10171e80),(0x101721c6,0x102531f0),(0x101721d3,0x10253a70),(0x10171e95,0x10250830)]:transfer(im,at,target)
 assert im.word(0x104080d8)==1 and im.string(0x10354cd4)=='-NoVConfig' and im.string(0x1031c670)=='%s\n'
 assert im.string(0x10354d08)=='%s is missing.' and im.string(0x10354cec)=='%s is not a valid format.'
 assert im.string(0x103b7430)=='LoadFromBuffer: missing {' and im.string(0x103b71c0)=='KeyValues Error: %s in file %s\n' and im.string(0x1031c674)=='\n'
 for iat,symbol in [(0x1031a4d0,'CommandLine'),(0x1031a4dc,'Error'),(0x1031a4e4,'Warning')]:assert imported_service(im,iat)['symbol']==symbol
 tier,tier_spans=verify_installed_ranges(GAME/'tier0.dll',run/'whole-log-policy.local.txt',[
  ('whole public command-line getter',0x10001b50,0x10001b56),('whole actual argc/argv creation',0x10001c90,0x10001d56),('whole FindParm',0x10001f10,0x10001f53),
  ('whole genuine Error',0x10004570,0x10004633),('whole logging response dispatcher',0x100072a0,0x10007460),('whole public listener registration',0x100067f0,0x10006841),('whole public response setter',0x10006850,0x100068a1),('whole public logging push',0x100068b0,0x10006905),('whole public logging pop',0x10006910,0x10006961),('whole actual response owner setter',0x100066f0,0x100067a0)])
 assert tier.word(0x1003a050)==0x1002f434 and tier.word(0x1002f434)==0x10001c90 and tier.word(0x1002f434+10*4)==0x10001f10
 libs=run/'providers';libs.mkdir()
 for n in ['engine.dll','tier0.dll','vstdlib.dll']:shutil.copyfile(GAME/n,libs/n);protected[str(GAME/n)]=protected[str(libs/n)]=sha(GAME/n)
 pe=im.u32(60);at=im.offset(im.base+im.u32(pe+24+104));imports=[]
 while im.u32(at+12):
  module=im.string(im.base+im.u32(at+12));first_thunk=im.u32(at+16);original=im.u32(at);i=0
  while im.word(im.base+original+i*4):
   if module.lower()=='kernel32.dll':imports.append(imported_service(im,im.base+first_thunk+i*4))
   i+=1
  at+=20
 import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(r["iat_va"],16):x} {r["symbol"]}\n' for r in imports));protected[str(import_file)]=sha(import_file)
 paths=node('SearchPaths',node('Game',value='|gameinfo_path|.'));fs=node('FileSystem',paths)
 cases=[('populated',node('GameInfo',fs),None),('empty-sections',node('GameInfo',node('FileSystem',node('SearchPaths'))),None),
  ('case-fold',node('GameInfo',node('filesystem',node('sEaRcHpAtHs',node('Game',value='test')))),None),
  ('duplicate-valid-first',node('GameInfo',fs,node('FileSystem',node('Ignored'))),None),
  ('scalar-paths',node('GameInfo',node('FileSystem',node('SearchPaths',value='marker'))),None),
  ('missing-filesystem',node('GameInfo',node('Name',value='test')),None),
  ('missing-searchpaths',node('GameInfo',node('FileSystem',node('App',value='TF'))),None),
  ('duplicate-invalid-first',node('GameInfo',node('FileSystem'),fs),None),
  ('empty',node(''),''),('header',node('OnlyHeader'),'OnlyHeader'),('missing',None,None),('other-root',node('Other',fs),None)]
 rows=[];expected=b''
 for label,root,raw in cases:
  folder=run/'files'/label;folder.mkdir(parents=True)
  if root is not None:
   p=folder/'gameinfo.txt';p.write_bytes((render(root) if raw is None else raw).encode('ascii'));protected[str(p)]=sha(p)
  for style in range(4):
   directory_arg=str(folder).replace('\\','/')
   if style==1:directory_arg=directory_arg.replace('/','\\')+'\\'
   elif style==2:directory_arg+='/'
   elif style==3:directory_arg=directory_arg.replace('/files/','\\files/')
   assert len(directory_arg)<=240
   filesystem=first(root,'FileSystem') if root is not None else None;search=first(filesystem,'SearchPaths') if filesystem is not None else None
   status=1 if root is None else 2 if search is None else 0
   parser_warnings=2 if raw=='OnlyHeader' else 0
   rows.append(dict(directory=directory_arg,status=status,label=label,style=style,parser_warnings=parser_warnings))
   expected+=u(len(rows)-1,status,int(status==0))
   if not status:expected+=tree(root)+tree(filesystem)+tree(search)
   selected=directory_arg.rstrip('/\\')+'\\gameinfo.txt';selected=selected.replace('/','\\')
   message=selected+(' is missing.\n' if status==1 else ' is not a valid format.\n')
   expected+=u((2 if status else 0)+parser_warnings)
   if parser_warnings:expected+=u(1)+text('KeyValues Error: LoadFromBuffer: missing { in file '+selected+'\n')+u(1)+text('\n')
   if status:expected+=u(1)+text(message)+u(3)+text(message)
 row_file=run/'rows.bin';row_file.write_bytes(u(len(rows))+b''.join(text(row['directory'])+u(row['status']) for row in rows));protected[str(row_file)]=sha(row_file)
 (run/'expected.bin').write_bytes(expected);(run/'cases.local.json').write_text(json.dumps(rows,indent=2)+'\n')
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_gameinfo_sections.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
  exe=run/f'gameinfo_sections_{arch}.exe';digest=verify_pe(exe,machine,magic);dump=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(dump);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',dump,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
  if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll'])
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
  for repeat in range(2):
   wire=run/f'{arch}-{repeat}.bin';report=run/f'{arch}-{repeat}.report.local.json';args=[str(exe),str(libs/'engine.dll'),str(libs),str(import_file)] if arch=='x86' else [str(exe),'-','-','-'];args += [str(row_file),str(wire),str(report)]
   p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout[-1500:],p.stderr[-1500:])
   assert json.loads(p.stdout.strip().splitlines()[-1])==dict(passed=True,cases=len(rows));data=json.loads(report.read_text());assert data['passed'] and data['cases']==len(rows)
   if arch=='x86':
    assert len(data['io'])==len(rows)
    for row,io in zip(rows,data['io']):assert 1<=io[0]<=2 and io[2]==int(row['status']!=1) and io[3]==(2 if row['status'] else 0)+row['parser_warnings']
   else:assert data['io']==[]
   actual=wire.read_bytes();assert actual==expected,(arch,repeat,len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
   runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),sha256=sha(wire),report=str(report),report_sha256=sha(report)));print(f'PASS {arch} repeat{repeat}:{len(rows)} whole-loader cases',flush=True)
 for p,h in protected.items():assert sha(p)==h,p
 for b in builds.values():assert sha(b['executable'])==b['sha256']
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_WHOLE_GAMEINFO_SECTIONS_NONFATAL_POLICY',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,spans=spans,tier_spans=tier_spans,expected=dict(cases=len(rows),bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['whole original101720D0 path construction,real ordered CRT I/O,real owner/borrow lookup and retirement;missing-file and missing-section status/output-cell semantics with exact guarded leak checks and genuine diagnostics',
 'actual public tier0 CommandLine argc/argv creation and FindParm(-NoVConfig),public logging push/register-listener/set-response/pop;actual Warning,Error,logging dispatcher execute with borrowed listener/policy;nonfatal test response0,real severity1 then3 and formatted text',
 '48cases:12documents with4path separator/trailing variants;case-insensitive first-match sections,duplicates,empty/scalar SearchPaths,alternate root,empty/header-only/missing files;owned64 carrier reuses frozen parser/find,retains live sections after move and exposes no retired failure borrows;fresh strict builds0warnings,two runs each,independent Python outputs'],
 limitations=['explicit nonfatal host logging policy ONLY;default fatal/VConfig/application behavior not tested or claimed,original engine error-mode global stays1',
 'ASCII directory<=240,ordinary small files and admitted parser grammar;relative/empty/truncated/overlong/Unicode paths,write failures,short reads/concurrency and general malformed/directive/peer grammar unverified',
 'selected guarded CRT/document ownership and unchanged engine/provider TEXT,not full writable-image prediction or instrumentation of all provider heaps;search setup,second-read tracking,whole map/server/world/editor compatibility remain incomplete'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
