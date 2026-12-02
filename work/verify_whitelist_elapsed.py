"""Actual conversion and real private clock samples;whole map helper still pending."""
import hashlib,json,math,os,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whole-outer-startup11/verify-91tgm5tp/results.json';PIN='b7ca848f70c696246ff1ca5fd50f8cb3b3d72b668886293d66b6d37a3f748b36'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for row in prior['runs']:
  for field in ('wire','report','cache_wire'):guard[row[field]]=row[field+'_sha256']
 def visit(p):
  p=Path(p).resolve();key=str(p)
  if key in guard:return
  guard[key]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
  if p.suffix=='.py':
   for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
    if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
 for name in ('source_whitelist_elapsed_candidate.h','probe_whitelist_elapsed.cpp','build_whitelist_elapsed.cmd','verify_whitelist_elapsed.py'):visit(ROOT/'work'/name)
 for p,h in guard.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(BIN/'engine.dll',run/'arithmetic-reference.local.txt',[('complete map-name caller static only',0x1011cf50,0x1011d1af),('complete original conversion entry and fallback',0x102ded50,0x102dedfb)])
 assert imported_service(im,0x1031a530)['symbol']=='Plat_FloatTime'
 pairs=[]
 for begin in (0.,0.1,1.,1024.1,65536.003,16777215.,16777217.,100000000.,100000003.):
  for delta in (0.,1e-8,0.1,0.9,1.,1.1,1.999999,2.,17.5):pairs.append((begin,begin+delta))
 for n in range(1000):pairs.append((float(n)+.123456789,float(n)+.123456789+(n%7)*.49999))
 query=run/'controlled.bin';query.write_bytes(struct.pack('<I',len(pairs))+b''.join(struct.pack('<dd',*v) for v in pairs));guard[str(query)]=sha(query)
 libs=run/'providers';libs.mkdir()
 for name in ('engine.dll','tier0.dll','vstdlib.dll'):shutil.copyfile(BIN/name,libs/name);guard[str(BIN/name)]=guard[str(libs/name)]=sha(libs/name)
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whitelist_elapsed.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
  exe=run/('whitelist_elapsed_'+arch+'.exe');builds[arch]=dict(executable=str(exe),sha256=verify_pe(exe,machine,magic),warnings=0)
 for repeat in range(2):
  original=run/f'original-{repeat}.bin';p=subprocess.run([builds['x86']['executable'],str(libs/'engine.dll'),str(libs),str(query),str(original)],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'original-{repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  raw=original.read_bytes();count=struct.unpack_from('<I',raw)[0];assert count==len(pairs)+16 and len(raw)==4+count*20
  replay=bytearray(struct.pack('<I',count))
  for i in range(count):
   begin,end,actual=struct.unpack_from('<ddi',raw,4+i*20);stored=struct.unpack('<f',struct.pack('<f',begin))[0];assert math.isfinite(begin) and end>=begin>=0 and actual==int(end-stored),(i,begin,end,actual)
   if i<len(pairs):assert (begin,end)==pairs[i]
   replay.extend(struct.pack('<dd',begin,end))
  replay_file=run/f'replay-{repeat}.bin';replay_file.write_bytes(replay);owned=run/f'native-{repeat}.bin';p=subprocess.run([builds['x64']['executable'],'-','-',str(replay_file),str(owned)],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'native-{repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);assert owned.read_bytes()==raw
  runs.append(dict(repeat=repeat,cases=count,real_clock_pairs=16,reference=str(original),reference_sha256=sha(original),native=str(owned),native_sha256=sha(owned),replay=str(replay_file),replay_sha256=sha(replay_file)));print(f'PASS repeat{repeat}:{count} reporting cases including16genuine clock pairs',flush=True)
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_BOUNDED_WHITELIST_ELAPSED_ARITHMETIC',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,builds=builds,runs=runs,spans=spans,editor_dependencies_unchanged=543,editor_rebuilt=False,boundaries=['Original whole map-name body authenticated STATIC ONLY;not executed. Actual original conversion executes with untouched CPU-feature state and genuine CRT;normally loaded private tier0 timer supplies16real pairs per reference run. No clock return substitution.', 'Native arithmetic consumes supplied samples;this is not a native clock backend. Finite nonnegative monotonic samples and signed32 result range only;no NaN/overflow/other rounding-mode claim. Whole map/whitelist/filesystem/server/editor composition pending.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
