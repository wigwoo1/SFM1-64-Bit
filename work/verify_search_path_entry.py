"""Whole real entry expansion/context extent vs owned64, not whole startup."""
import hashlib,itertools,json,ntpath,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-gameinfo-sections2/verify-cqiwjib7/results.json';PIN='ebdd8b84e949732c525e6f9e672a8e0003c5abb3f130ed38c303074f9e17b483'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):b=s.encode('ascii');return u(len(b))+b
def oracle(base,path,identifier,language,first,low,temporary):
 absolute=ntpath.normpath(ntpath.join(base,path));calls=[];mod='';flag=first
 def add(p,id):calls.append(dict(path=p,id=id,position=1))
 if identifier.lower()=='game':
  if language:
   add(absolute+'_'+language,'GAME');at=absolute.lower().find('\\game\\')
   if at>=0:add(absolute[:at]+'\\localization\\'+absolute[at+6:]+'_'+language,'GAME')
  if low:add(absolute+'_lv',identifier)
  if temporary:add(absolute+'_tempcontent',identifier)
  if first:flag=0;mod=absolute;add(absolute,'MOD')
  add(absolute+'\\bin','GAMEBIN')
 add(absolute,identifier)
 return dict(flag=flag,mod=mod,calls=calls)
def check_physical(data,rows):
 at=0
 def scalar():
  nonlocal at
  assert at+4<=len(data);n=struct.unpack_from('<I',data,at)[0];at+=4;return n
 def string():
  nonlocal at
  n=scalar();assert at+n<=len(data);s=data[at:at+n].decode('ascii');at+=n;return s
 def canonical(path):return ntpath.normpath(path).lower()
 for i,row in enumerate(rows):
  assert scalar()==i
  for key in ['GAME','MOD','GAMEBIN']:
   assert string()==key;actual=[canonical(p) for p in string().split(';') if p]
   expected=[]
   for call in row['expected']['calls']:
    if call['id'].lower()==key.lower():
     path=canonical(call['path'])
     if path not in expected:expected.append(path)
   assert actual==expected,(i,key,actual,expected)
 assert at==len(data)
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
 for b in r['builds'].values():protected[b['executable']]=b['sha256']
 for row in r['runs']:protected[row['output']]=row['sha256'];protected[row['report']]=row['report_sha256']
 def visit(path):
  p=Path(path).resolve()
  if str(p) in protected:return
  protected[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
  if p.suffix=='.py':
   for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
    if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
 for n in ['source_search_path_entry_candidate.h','probe_search_path_entry.cpp','build_search_path_entry.cmd','verify_search_path_entry.py']:visit(ROOT/'work'/n)
 for p,h in protected.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(GAME/'engine.dll',run/'entry-context.local.txt',[
  ('whole context constructor',0x101718b0,0x101718bd),('whole language entry helper',0x101718c0,0x101719a7),('whole search-entry helper',0x10171ae0,0x10171c93),
  ('whole explicit-base MakeAbsolutePath',0x102518f0,0x10251a97),('whole RemoveDotSlashes',0x10250fa0,0x102510e2),('whole V_strncpy',0x10250760,0x10250786),
  ('whole process-executable base directory',0x10171ca0,0x10171de6),('whole low-violence selection',0x101719f0,0x10171ad3)])
 # Caller local bounds plus real copy512 prove a524-byte object,not a16-byte
 # flag carrier: context starts EBP-720,following language buffer EBP-196.
 assert im.word(0x1015289a)==0xfffffd30 and im.word(0x101528aa)==0xffffff3c
 assert (0xffffff3c-0xfffffd30)==524 and im.word(0x10171c1d)==512
 for at,target in [(0x10171b08,0x102518f0),(0x10171b16,0x10250dc0),(0x10171b24,0x10250fa0),(0x10171b6e,0x101718c0),(0x10171c2c,0x10250760)]:transfer(im,at,target)
 strings={hex(a):im.string(a) for a in [0x10324800,0x10354c48,0x10354c38,0x10322774,0x10354be0,0x1031c4c8,0x10325f14,0x10354bd0,0x10354bd8,0x10354bb8,0x1031c694]}
 assert list(strings.values())==['game','%s_lv','%s_tempcontent','-tempcontent','%s%cbin','MOD','GAMEBIN','\\game\\','%s_%s','%s%clocalization%c%s_%s','GAME']
 fs,fs_spans=verify_installed_ranges(GAME/'filesystem_stdio.dll',run/'filesystem-facets.local.txt',[('whole real stdio IsSteam',0x10012020,0x10012023)])
 assert fs.word(0x10048094)==0x10012020 and fs.word(0x1004809c)==0x1000ea40 and fs.word(0x100480a4)==0x1000b190 and fs.word(0x100480b4)==0x1000b6a0
 libs=run/'providers';libs.mkdir()
 for n in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:shutil.copyfile(GAME/n,libs/n);protected[str(GAME/n)]=protected[str(libs/n)]=sha(GAME/n)
 pe=im.u32(60);at=im.offset(im.base+im.u32(pe+24+104));imports=[]
 while im.u32(at+12):
  module=im.string(im.base+im.u32(at+12));original=im.u32(at);first=im.u32(at+16);i=0
  while im.word(im.base+original+i*4):
   if module.lower()=='kernel32.dll':imports.append(imported_service(im,im.base+first+i*4))
   i+=1
  at+=20
 import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(row["iat_va"],16):x} {row["symbol"]}\n' for row in imports));protected[str(import_file)]=sha(import_file)
 base=run/'fixture-root';base.mkdir();rows=[];expected=b''
 for path,id,language,first,low,temporary in itertools.product(['tf','assets/addons',str(base/'game/tf')],['GAME','GaMe','MOD'],['','french'],[0,1],[0,1],[0,1]):
  answer=oracle(str(base),path,id,language,first,low,temporary);row=dict(base=str(base),path=path,id=id,language=language,first=first,low=low,temporary=temporary,expected=answer);rows.append(row)
  expected+=u(len(rows)-1,answer['flag'])+text(answer['mod'])+u(len(answer['calls']))
  for call in answer['calls']:
   folder=Path(call['path']);assert folder.resolve().is_relative_to(run);folder.mkdir(parents=True,exist_ok=True)
   expected+=text(call['path'])+text(call['id'])+u(call['position'])
 assert len(rows)==144
 input_file=run/'rows.bin';input_file.write_bytes(u(len(rows))+b''.join(text(row['base'])+text(row['path'])+text(row['id'])+text(row['language'])+u(row['first'],row['low'],row['temporary']) for row in rows));protected[str(input_file)]=sha(input_file)
 (run/'expected.bin').write_bytes(expected);(run/'cases.local.json').write_text(json.dumps(rows,indent=2)+'\n')
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_search_path_entry.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
  exe=run/f'search_path_entry_{arch}.exe';digest=verify_pe(exe,machine,magic);dump=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(dump);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',dump,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
  if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'])
  builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
  for repeat in range(2):
   wire=run/f'{arch}-{repeat}.bin';physical=run/f'{arch}-{repeat}.physical.local.bin';args=[str(exe),str(libs/'engine.dll'),str(libs),str(import_file)] if arch=='x86' else [str(exe),'-','-','-'];args += [str(input_file),str(wire),str(physical)]
   p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout[-1800:],p.stderr[-1800:])
   assert json.loads(p.stdout.strip().splitlines()[-1])==dict(passed=True,cases=len(rows));actual=wire.read_bytes();assert actual==expected,(arch,repeat,len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
   if arch=='x86':check_physical(physical.read_bytes(),rows)
   else:assert physical.stat().st_size==0
   runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),sha256=sha(wire),physical=str(physical),physical_sha256=sha(physical)));print(f'PASS {arch} repeat{repeat}:{len(rows)} whole-entry/context cases',flush=True)
 for p,h in protected.items():assert sha(p)==h,p
 for b in builds.values():assert sha(b['executable'])==b['sha256']
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_WHOLE_ENTRY_AND_CORRECT_CONTEXT_EXTENT',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,spans=spans,filesystem_spans=fs_spans,strings=strings,expected=dict(cases=len(rows),bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['corrected original32context is524bytes:three borrowed pointers plus512byte mod-path at+C;whole constructor only clears directory/language and first output byte,leaves filesystem and remaining output bytes untouched;full original context/guards compared per row,native pointers fullwidth and536byte owned carrier',
 'whole10171AE0 and language helper execute unpatched with actual original register/stack ABI,genuine stdio filesystem AddSearchPath/IsSteam operations and actual CommandLine -tempcontent;all calls observed/resumed,real mount queries independently checked after every row,all mounts removed through real API',
 '144states with relative/absolute inputs,GAME/mixed-case/MOD IDs,language,firstGame,low-violence/temp flags;firstGame cleared/captured only for first GAME;native shares semantic caller behavior through explicit test mount sink,not original binary ABI or a native filesystem backend;fresh strict0warning x86/x64,two runs each,independent Python calls/mod-path/flags match'],
 corrections=['supersedes prior handoffs/static-audit description of context+C as flag;it is512byte mod-path output and16byte contexts would overflow;the first-game one-byte flag is separate caller storage',
 'existing gameinfo_mounts_candidate.h is a comments-derived restricted plan,not evidence of this exact helper/full startup compatibility;kept unchanged pending controlled integration'],
 limitations=['isolated whole entry helper with actual supplied filesystem provider;not whole10172200/outer10152880 or proof of engine Connect integration on this route,second gameinfo identity,registry-derived low-violence selection,default paths/environment/symbol-server effects',
 'native mount sink verifies requested operations,not implementation of filesystem provider;ASCII small no-dot-component paths only;general dot/parent/trailing/Unicode/wildcard/truncation and Steam=true branch unverified',
 'selected guarded engine CRT storage and unchanged engine/provider/filesystem TEXT,not full writable-image prediction or all provider heap instrumentation;full native SFM editor workflow remains incomplete'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
