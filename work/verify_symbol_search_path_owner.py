"""Genuine normally loaded tier0 stored-path lifetime and independent owned64.

No SFM process, patched code/callbacks, initialized DbgHelp or symbol-server use.
"""
import hashlib,json,ntpath,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-search-startup-selectors1/verify-34_56wat/results.json';PIN='d48518a30832efe2401fc3e1a5fd43752a49d33efb000966da2a76da60c06546'
FILES=('source_symbol_search_path_owner_candidate.h','probe_symbol_search_path_owner.cpp','build_symbol_search_path_owner.cmd','verify_symbol_search_path_owner.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return u(len(b))+b
def expected(root):
    a=ntpath.join(str(root),'symbol-path-A');b=ntpath.join(str(root),'symbol-path-B');wire=bytearray()
    for profile in range(2):
        values=[None,None,a,a,b,'',None,None,b,None if profile==0 else a]
        for stage,value in enumerate(values):wire+=u(profile,stage,int(value is not None),int(stage>=2))+text(value or '')
    return bytes(wire)
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for row in r['builds'].values():protected[row['executable']]=row['sha256']
    for row in r['runs']:
        protected[row['executable']]=row['executable_sha256'];protected[row['wire']]=row['wire_sha256'];protected[row['base_report']]=row['base_sha256']
    def visit(path):
        path=Path(path).resolve();key=str(path)
        if key in protected:return
        protected[key]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/name)
        if path.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(name+'.py')).exists():visit(path.parent/(name+'.py'))
    for name in FILES:visit(ROOT/'work'/name)
    for path,digest in protected.items():assert sha(path)==digest,path
    tier,spans=verify_installed_ranges(BIN/'tier0.dll',run/'whole-symbol-path.local.txt',[
        ('whole exported setter',0x1000f380,0x1000f393),('whole locked owner setter',0x1000e780,0x1000e824),
        ('whole normal global initializer',0x1002ded0,0x1002df7a),('whole registered cleanup',0x1002e410,0x1002e43d),
        ('whole compiled unavailable search callback',0x10007a40,0x10007a45),('whole compiled cleanup callback',0x100081e0,0x100081e8),
        ('whole alloc wrapper',0x1001e482,0x1001e48d),('whole free wrapper',0x1001e4d9,0x1001e4e4),
        ('whole intermediate free thunk',0x1001b026,0x1001b031),('whole throwing allocation relay',0x1001b324,0x1001b3a4),('whole actual CRT heap allocation',0x1001c5cf,0x1001c663),
        ('whole actual CRT heap free',0x1001c663,0x1001c69d)])
    for call,target in [(0x1000e7c1,0x1001e4d9),(0x1000e7e6,0x1001e482),(0x1000e7f6,0x1001ba20),(0x1002df73,0x1001c41d),(0x1002e436,0x1001e4d9),(0x1001e4df,0x1001b026),(0x1001b02c,0x1001c663),(0x1001e488,0x1001b324),(0x1001b33e,0x1001c5cf)]:transfer(tier,call,target)
    services=[imported_service(tier,p) for p in (0x1002f040,0x1002f0b8,0x1002f0b0,0x1002f0e0)];assert [s['symbol'] for s in services]==['GetCurrentThreadId','HeapAlloc','HeapFree','FreeLibrary']
    assert tier.word(0x1002ded2+1)==0x1002e410
    libs=run/'providers';libs.mkdir();private=libs/'tier0.dll';shutil.copyfile(BIN/'tier0.dll',private);protected[str(BIN/'tier0.dll')]=protected[str(private)]=sha(private)
    fixture=run/'fixture';fixture.mkdir();wanted=expected(fixture);(run/'expected.bin').write_bytes(wanted)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_symbol_search_path_owner.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'symbol_search_path_owner_{arch}.exe';digest=verify_pe(exe,machine,magic);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(listing);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(dlls)=={'kernel32.dll'},dlls
        if arch=='x64':assert b'tier0.dll' not in exe.read_bytes().lower()
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            current=run/f'{arch}-repeat{repeat}';current.mkdir();wire=current/'actual.bin';lifetime=current/'lifetime.bin';args=[str(exe),str(private) if arch=='x86' else '-',str(fixture),str(wire),str(lifetime)]
            p=subprocess.run(args,cwd=current,capture_output=True,text=True,input='',timeout=75,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(passed=True,profiles=2,states=20) and not p.stderr
            actual=wire.read_bytes();assert actual==wanted,(arch,repeat,len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None))
            expected_lifetime=b''.join(u(profile,n,n,n,n,n,1,1,1) for profile,n in [(0,4),(1,5)]) if arch=='x86' else u(0,1)
            assert lifetime.read_bytes()==expected_lifetime,(arch,repeat,lifetime.read_bytes().hex(),expected_lifetime.hex())
            assert list(fixture.iterdir())==[]
            runs.append(dict(architecture=arch,repeat=repeat,executable=str(exe),executable_sha256=digest,wire=str(wire),wire_sha256=sha(wire),lifetime=str(lifetime),lifetime_sha256=sha(lifetime),states=20,normal_dll_unloads=2 if arch=='x86' else 0))
        print(f'PASS {arch}:2runs x2independent owners x10states',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_NORMAL_SYMBOL_PATH_STORAGE_LIFETIME_AND_NATIVE64_OWNER',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,symbol_spans=spans,actual_imports=services,expected_wire=dict(bytes=len(wanted),sha256=hashlib.sha256(wanted).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['whole original exported setter on genuinely normally initialized copied tier0 owner;entire76byte state independently predicted with real callback pointers,zero ready/DLL/process and unheld real recursive mutex',
        'NULL before/after,owned nonNULL path/caller mutation/replacement/nonNULL empty/repeated NULL,sticky refresh;exact strlen+1 allocations,actual memcpy destination/NUL/backend arguments and held mutex;compiled real unavailable backend returns FALSE,ignored by original setter',
        'normal FreeLibrary triggers genuine registered cleanup and compiled cleanup fallback;each selected original string freed exactly once via actual matching CRT heap and OS HeapFree success;both live-string and NULL end profiles,module unmapped,all executable code intact,no manual destructor/callback replacement/return simulation',
        'independent native64 recursive-mutex/RAII path storage,nonNULL empty distinction,sticky refresh and separate owners;fresh strict0warning PE32/PE32+ builds;native kernel32 only and no original DLL input;4processes x20states match independent Python'],
        boundaries=['original normal unloaded stored-path profile only;default compiled SymSetSearchPath returns FALSE and no real symbol resolution is claimed;native component provides owned storage only,no fake successful backend',
        'normal original cleanup leaves freed path pointer uncleared until module unmap;never read freed bytes or demand fabricated NULL;native RAII uses different physical layout/allocator and safely prepares replacement before releasing old storage'],
        limitations=['initialized DbgHelp/search/lookup,environment shutdown,whole10172200/outer10152880/native filesystem/cache/editor integration remain incomplete',
        'bounded valid terminated caller strings,uncontended owner only;allocation/API failure,aliasing current internal string,concurrent mutation/reentrancy/lock contention unverified;native destructor uses standard unique_ptr RAII,original heap counters are not native allocation instrumentation'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),runs=len(runs),states=sum(row['states'] for row in runs),expected=result['expected_wire']),indent=2))
if __name__=='__main__':main(sys.argv[1])
