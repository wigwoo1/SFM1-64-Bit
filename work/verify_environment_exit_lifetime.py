"""Whole original nonterminating CRT exit route with declared retained owners.

This is not full original DLL attach/detach or genuine environment destruction.
Code/image retired BEFORE explicit host fixture storage disposal. No SFM launch.
"""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer,pointer_refs
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-symbol-search-owner2/verify-tz2qdydg/results.json';PIN='8a1b0416f5fcd3a222fc834a3c5955df8a4d33d76c445605af1dabcd5a74e21b'
FILES=('engine_process_environment_lifetime_reference_fixture.h','probe_environment_exit_lifetime.cpp','build_environment_exit_lifetime.cmd','verify_environment_exit_lifetime.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return u(len(b))+b
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for row in r['builds'].values():protected[row['executable']]=row['sha256']
    for row in r['runs']:protected[row['wire']]=row['wire_sha256'];protected[row['lifetime']]=row['lifetime_sha256']
    def visit(path):
        path=Path(path).resolve();key=str(path)
        if key in protected:return
        protected[key]=sha(path)
        if path.suffix in ('.cpp','.h'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/name)
        if path.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(name+'.py')).exists():visit(path.parent/(name+'.py'))
    for name in FILES:visit(ROOT/'work'/name)
    for path,digest in protected.items():assert sha(path)==digest,path
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-exit-lifetime.local.txt',[
        ('whole nonterminating CRT exit entry',0x102e4421,0x102e4430),('whole shared CRT exit driver and cleanup continuations',0x102e42b5,0x102e43f5),
        ('whole pre-stdio terminator',0x10302b89,0x10302ba0),('whole stdio retirement',0x102e2ef6,0x102e2f16),
        ('whole lowIO retirement',0x102f13e7,0x102f143a),('whole thread retirement',0x102ec6b2,0x102ec6ef),
        ('whole env acquisition',0x102f7994,0x102f7a2b),('whole env constructor',0x102f7663,0x102f773f),
        ('whole genuine no-op heap shutdown',0x10043910,0x10043911),('whole empty-range CRT termination callback',0x102f763d,0x102f7663)])
    for call,target in [(0x102e4427,0x102e42b5),(0x102e44fb,0x102e4421),(0x102e4505,0x102f13e7),(0x102e450a,0x102ec6b2),(0x102e450f,0x10043910),(0x102e4492,0x102f7994),(0x102e44b5,0x102f7663)]:transfer(engine,call,target)
    assert [engine.word(p) for p in range(0x1031bd98,0x1031bda4,4)]==[0,0x10302b89,0x102e2ef6]
    assert engine.word(0x10417220)==0xfffffffe
    assert [(i,engine.word(0x10416af0+i*8+4)) for i in (7,8,13)]==[(7,1),(8,1),(13,1)]
    globals_refs={f'{p:08x}':[f'{v:08x}' for v in pointer_refs(engine,p)] for p in (0x106c0448,0x106c0470,0x106c1230,0x10416658)}
    services=[imported_service(engine,p) for p in (0x1031a098,0x1031a094,0x1031a148,0x1031a0e8)];assert [row['symbol'] for row in services]==['GetEnvironmentStringsW','FreeEnvironmentStringsW','WideCharToMultiByte','ExitProcess']
    libs=run/'private';libs.mkdir();copied=libs/'engine.dll';shutil.copyfile(BIN/'engine.dll',copied);protected[str(BIN/'engine.dll')]=protected[str(copied)]=sha(copied)
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            if module.lower()=='kernel32.dll':imports.append(imported_service(engine,engine.base+first+i*4))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(row["iat_va"],16):x} {row["symbol"]}\n' for row in imports));protected[str(import_file)]=sha(import_file)
    keys=['VMOD','vmod','VMOD_extra','VGame','VGAME','vcontent','VProject','EMPTY','WITH_EQUALS','WITH_EQUALS=part','MISSING','SystemRoot',''];profiles=[]
    for profile in range(2):
        folder=run/f'profile{profile}';folder.mkdir();env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(folder),'TMP':str(folder),'EMPTY':'','WITH_EQUALS':'part=two'}
        if profile:env.update(VMOD=str(folder/'mod'),VGame=str(folder/'game'),VContent=str(folder/'content'),VProject=str(folder/'project'))
        entries=[key+'='+value for key,value in env.items()];input_file=folder/'input.bin';input_file.write_bytes(u(len(entries))+b''.join(text(s) for s in entries)+u(len(keys))+b''.join(text(s) for s in keys));protected[str(input_file)]=sha(input_file)
        expected=bytearray()
        for phase in range(3):
            expected+=u(phase,len(keys))
            for key in keys:
                value=next((s[len(key)+1:] for s in entries if len(s)>len(key) and s[len(key)]=='=' and s[:len(key)].lower()==key.lower()),None)
                expected+=u(value is not None)+(text(value) if value is not None else b'')
        (folder/'expected.bin').write_bytes(expected);profiles.append((folder,env,input_file,bytes(expected)))
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_environment_exit_lifetime.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'environment_exit_lifetime_{arch}.exe';digest=verify_pe(exe,machine,magic);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(listing);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(dlls)=={'kernel32.dll'},dlls
        if arch=='x64':assert b'engine.dll' not in exe.read_bytes().lower()
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for profile,(folder,env,input_file,wanted) in enumerate(profiles):
            for repeat in range(2):
                wire=folder/f'{arch}-{repeat}.bin';report=folder/f'{arch}-{repeat}.local.json';args=[str(exe),str(copied),str(import_file)] if arch=='x86' else [str(exe),'-','-'];args += [str(input_file),str(wire),str(report)]
                p=subprocess.run(args,cwd=folder,env=env,capture_output=True,text=True,input='',timeout=90,creationflags=0x08000000);(folder/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(folder/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(passed=True,queries=13,phases=3) and not p.stderr
                assert wire.read_bytes()==wanted,(arch,profile,repeat)
                expected_report=dict(passed=True,queries=13,phases=3,entries=len(env),original_exit_route=arch=='x86',original_retained_owners=len(env)+2 if arch=='x86' else 0,private_image_unmapped_before_fixture_disposal=arch=='x86',normal_original_environment_shutdown_verified=False)
                assert json.loads(report.read_text())==expected_report
                runs.append(dict(architecture=arch,profile=profile,repeat=repeat,wire=str(wire),wire_sha256=sha(wire),report=str(report),report_sha256=sha(report),queries=39))
            print(f'PASS {arch} profile{profile}:2runs x3phases x13queries',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_CRT_EXIT_ROUTE_WITH_EXPLICIT_RETAINED_ENVIRONMENT_LIFETIME',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,exit_spans=spans,actual_imports=services,static_global_refs=globals_refs,expected_profiles=[dict(profile=i,bytes=len(wire),sha256=hashlib.sha256(wire).hexdigest()) for i,(_,_,_,wire) in enumerate(profiles)],editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['genuine OS environment capture/conversion/constructor;every environment entry byte matches independent sanitized child inputs,real pointer table and exclusive string owners,no fabricated table/readiness;all old gates unchanged',
        'whole102E4421->102E42B5 nonterminating CRT exit route with genuine initially empty registered-exit profile;actual built-in10302B89/stdio102E2EF6 callbacks observed and resumed,never ExitProcess;following genuine lowIO/thread cleanup;stdio/lowIO owners gone and original TLS indices retired',
        'all environment pointers/string bytes/ready flag and codepage owner retained across exit callbacks/I/O/thread retirement;after thread retirement exactly entries+2live owners,codepage refcount1;previous borrowed identities remain readable,never call getenv to recreate retired thread',
        'entire private engine image explicitly VirtualFree and VirtualQuery MEM_FREE BEFORE host disposes declared retained environment/table/codepage storage;no dangling image publications or hidden unknown owners;host guards/poison and original code integrity preserved',
        'native64 accepted immutable snapshot matches all independent queries/borrowed identities before/after OS mutation with no original runtime input;fresh zero-warning builds,kernel32 only,8processes x39queries=312'],
        boundaries=['This is complete callable nonterminating CRT exit ROUTE on bounded partial-CRT/empty-registration profile,not full engine DllMain initialization/global destructor graph or normal OS-loaded DLL detach;no attach-count/registration state injection',
        'genuine original environment/process shutdown remains UNVERIFIED;retained storage is explicitly tracked through image retirement and host disposal is NOT original environment destruction;no whole writable-image prediction in this gate',
        'native production snapshot unchanged;new reusable TEST-ONLY lifetime owner and probes,not editor/startup integration'],
        limitations=['Unicode/non-ASCII/codepage failure/legacy environment mutation/concurrency/unbounded strings not covered',
        'whole10172200/outer10152880/native filesystem/cache/editor integration and complete SFM workflows remain pending;next composition can carry explicit process owners without requiring zero live allocation count at thread boundary'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),runs=len(runs),queries=sum(row['queries'] for row in runs),expected=result['expected_profiles']),indent=2))
if __name__=='__main__':main(sys.argv[1])
