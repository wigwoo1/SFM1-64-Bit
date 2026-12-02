"""Actual process-base/low-violence selectors versus owned64,real OS fixtures.

No base-mode flag injection;VProject mode remains unverified. No original SFM
launch or real user registry values. Only disposableD child processes/outputs.
"""
import hashlib,json,ntpath,os,re,shutil,struct,subprocess,sys,tempfile,winreg
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import pointer_refs,transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whole-addon-adjustment2/verify-d6s8l4i3/results.json';PIN='29e194079e8764be1abaa6ad07b3396182665dd3bfd2a55e1b5b25e9c9cbf1ad'
FILES=('source_search_startup_selectors_candidate.h','probe_search_startup_selectors.cpp','build_search_startup_selectors.cmd','verify_search_startup_selectors.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return u(len(b))+b
def expected(has_bin):
    answers=[(0,1,0,0),(0,1,2,1),(0,1,2,1),(1,1,1,1),(1,1,2,1),(1,1,2,1),(1,1,2,1),(1,1,1,1),(0,1,2,1),(1,0,0,0),(1,0,0,0),(0,1,2,1)];wire=bytearray()
    for index,(low,opens,queries,closes) in enumerate(answers):wire+=u(index,low,has_bin,opens,queries,closes)+b''.join(text(name) for name in ['User Token 2','User Token 3'][:queries])
    return bytes(wire)
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in r['builds'].values():protected[b['executable']]=b['sha256']
    for row in r['runs']:protected[row['report']]=row['sha256'];protected[row['wire']]=row['wire_sha256']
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
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-selectors.local.txt',[
        ('whole actual base-directory selector',0x10171ca0,0x10171de6),('whole actual low-violence selector',0x101719f0,0x10171ad3),
        ('whole strip filename',0x10250d80,0x10250db9)])
    assert [engine.string(a) for a in (0x10354c34,0x10354c14,0x10354c04,0x10354bf4,0x10354be8,0x10350fc0,0x10354cb0,0x10354ca4)]==['-lv','Software\\Valve\\Source\\Settings','User Token 2','User Token 3','-vproject','-game','VProject','%s%c..%cbin']
    transfer(engine,0x10171d68,0x10250d80);assert pointer_refs(engine,0x10644328)==[0x10171cb5]
    region_refs={f'{a:08x}':[f'{v:08x}' for v in pointer_refs(engine,a)] for a in range(0x10644318,0x10644339) if pointer_refs(engine,a)}
    assert region_refs=={'10644328':['10171cb5']}
    services=[imported_service(engine,a) for a in (0x1031a1dc,0x1031a1e0,0x1031a008,0x1031a004,0x1031a014)];assert [s['symbol'] for s in services]==['GetModuleHandleA','GetModuleFileNameA','RegOpenKeyExA','RegQueryValueExA','RegCloseKey']
    libs=run/'providers';libs.mkdir()
    for name in ('engine.dll','tier0.dll','vstdlib.dll'):
        dest=libs/name;shutil.copyfile(BIN/name,dest);protected[str(BIN/name)]=protected[str(dest)]=sha(dest)
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            if module.lower()=='kernel32.dll':imports.append(imported_service(engine,engine.base+first+i*4))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(p["iat_va"],16):x} {p["symbol"]}\n' for p in imports));protected[str(import_file)]=sha(import_file)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_search_startup_selectors.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[];profiles={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'search_startup_selectors_{arch}.exe';digest=verify_pe(exe,machine,magic);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(listing);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(dlls)=={'kernel32.dll','advapi32.dll'},dlls
        if arch=='x64':assert b'engine.dll' not in exe.read_bytes().lower()
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for layout,name in enumerate(('ordinary','bin','BIN','Robin','BinExtra')):
            launch=run/'launch'/arch/f'layout{layout}'/name;launch.mkdir(parents=True);copied=launch/'selector.exe';shutil.copyfile(exe,copied);assert sha(copied)==digest;protected[str(copied)]=digest
            for repeat in range(2):
                current=run/f'{arch}-layout{layout}-repeat{repeat}';current.mkdir();fixture=current/'fixtures';fixture.mkdir();(fixture/'unused-game').mkdir();(fixture/'unused-project').mkdir();cwd=current/'different-working-directory';cwd.mkdir();wire=current/'actual.bin';report=current/'actual-base.bin';has_bin=name.lower()=='bin';wanted=expected(has_bin);(current/'expected.bin').write_bytes(wanted)
                environment={k:os.environ[k] for k in ('SystemRoot','TEMP','TMP') if k in os.environ};environment['VProject']=str(fixture/'unused-environment-project')
                args=[str(copied),str(libs/'engine.dll'),str(libs),str(import_file)] if arch=='x86' else [str(copied),'-','-','-'];args.extend([str(fixture),str(wire),str(report)])
                p=subprocess.run(args,cwd=cwd,env=environment,capture_output=True,text=True,input='',timeout=75,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,layout,repeat,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(passed=True,cases=12) and not p.stderr
                assert wire.read_bytes()==wanted,(arch,layout,repeat,len(wire.read_bytes()),len(wanted),next((i for i,(a,b) in enumerate(zip(wire.read_bytes(),wanted)) if a!=b),None))
                wanted_base=str(launch) if has_bin else ntpath.join(str(launch),'bin');assert report.read_bytes()==text(wanted_base)*12,(arch,layout,repeat)
                key_name=Path(str(report)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableSelectors_\d+_\d+',key_name)
                try:
                    with winreg.OpenKey(winreg.HKEY_CURRENT_USER,key_name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned selector registry still present')
                except FileNotFoundError:pass
                assert not any(fixture.rglob('*.*')) and list(cwd.iterdir())==[]
                runs.append(dict(architecture=arch,layout=name,repeat=repeat,executable=str(copied),executable_sha256=digest,wire=str(wire),wire_sha256=sha(wire),base_report=str(report),base_sha256=sha(report),cases=12,registry_fixture_retired=True))
            profiles[str(has_bin)]=dict(bytes=len(wanted),sha256=hashlib.sha256(wanted).hexdigest());print(f'PASS{arch} layout{name}:2runs x12actual base/registry selector cases',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_ACTUAL_PROCESS_BASE_AND_REGISTRY_LOW_VIOLENCE_SELECTORS_WITH_NATIVE64_POLICY',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,selector_spans=spans,actual_imports=services,base_mode_region_direct_refs=region_refs,expected_profiles=profiles,editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['whole10171CA0 uses genuine untouched zero-mode flag,actual current-process module/filename and complete original path operations;5actual launch directories exercise ordinary/bin/BIN/Robin/BinExtra,unrelated CWD and conflicting configured -game/-vproject/OS VProject;real branch calls neither CommandLine nor getenv,entire output buffer history/guards predicted,mode never overwritten',
        'whole101719F0 actual tier0 command-line flag plus genuine RegOpenKeyExA/RegQueryValueExA/RegCloseKey against exclusively owned process-isolated registry fixture;12missing/empty/nonempty/63byte/oversized/fallback/-lv cases with exact query order/63byte input and key-close observations;native RAII key uses real same APIs and matches independent Python',
        '2architectures x5launch layouts x2repeats x12cases,fresh strict0warning builds;native direct kernel32/advapi32 only,original CRT selected owners balance and entire private engine image matches predicted genuine CRT retirement,code intact;all registry fixtures restored/retired/independently absent and CWD unchanged'],
        boundaries=['base mode flag only directly referenced by one read in inspected neighborhood;no direct producer found,NOT proof no indirect/external writer exists;no injected flag and VProject-mode branch remains unexecuted/unverified',
        'native base component explicitly implements process-executable branch;low-violence policy takes explicit command flag/real registry owner and is not a complete command-line parser or whole native startup implementation'],
        limitations=['bounded ordinary ASCII process paths and null-terminated REG_SZ fixtures only;truncation/API failure/non-string/malformed registry data/Unicode/other registry views unverified',
        'VProject base-mode producer,normal original environment shutdown and symbol-search-path setter lifetime,whole10172200/outer10152880/native filesystem/cache/search/editor integration/full SFM remain incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),runs=len(runs),cases=sum(r['cases'] for r in runs),expected=profiles),indent=2))
if __name__=='__main__':main(sys.argv[1])
