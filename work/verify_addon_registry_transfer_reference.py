"""Actual registry-selected addon transfer,isolated real registry/physical files.

Original x86 reference only. No VPK parsing/mounting,whole addon maintenance or
native64 destructive-transfer policy is implemented or claimed here.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile,winreg
from datetime import datetime,timezone
from pathlib import Path
from verify_engine_connect_reference import authenticate,MODULES
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-engine-cache-lifetime1/verify-rqezmeex/results.json'
PIN='33fd0a79943318fac5775cb844d2f34447170a7d8264c6a268a482a40417fa81'
FILES=('addon_registry_transfer_reference_fixture.h','probe_addon_registry_transfer_reference.cpp','build_addon_registry_transfer_reference.cmd','verify_addon_registry_transfer_reference.py')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def put(*v):return struct.pack('<'+'I'*len(v),*v)
def text(v):
    if isinstance(v,str):v=v.encode('ascii')
    return put(len(v))+v

def fixtures(root):
    initial={};expected={};out=bytearray()
    for index in (0,1,2,3,5,6):
        folder=root/f'case{index}';(folder/'staging/addons/215').mkdir(parents=True);(folder/'mod/addons').mkdir(parents=True)
        files={'staging/addons/215/guard.txt':b'owned source non-vpk guard\n','mod/addons/guard.keep':b'owned destination guard\n'}
        if index==3:files.update({'staging/addons/215/a.vpk':b'owned opaque specimen A new\n','staging/addons/215/b.vpk':b'owned opaque specimen B new\n','mod/addons/a.vpk':b'owned disposable A old\n'})
        if index>=5:files.update({'staging/addons/215/locked.vpk':b'owned opaque locked source new\n','mod/addons/locked.vpk':b'owned disposable locked destination old\n'})
        for path,data in files.items():(folder/path).write_bytes(data)
        initial[index]=dict(files);after=dict(files)
        if index==3:
            for name in ('a.vpk','b.vpk'):after['mod/addons/'+name]=after.pop('staging/addons/215/'+name)
        if index==5:del after['mod/addons/locked.vpk']
        expected[index]=after
    for index in range(7):
        files=expected[3 if index==4 else index];names=['a.vpk','b.vpk'] if index==3 else ['locked.vpk'] if index>=5 else []
        out+=put(index,1,int(index>0),len(names))
        for name in names:out+=text(name)
        out+=put(len(files))
        for path,data in sorted(files.items()):out+=text(path)+text(data)
    return initial,expected,bytes(out)

def tree(root):return {p.relative_to(root).as_posix():p.read_bytes() for p in root.rglob('*') if p.is_file()}

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for build in prior['builds'].values():protected[build['executable']]=build['sha256']
    for row in prior['runs']:protected[row['report']]=row['sha256'];protected[row['wire']]=row['wire_sha256']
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
    connection=authenticate(run)
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-registry-transfer.local.txt',[
        ('whole actual registry addon discovery and transfer',0x101705f0,0x101708cc),('whole actual app-id selector',0x10184230,0x1018426a),
        ('whole server Steam-context singleton accessor',0x10083920,0x10083926),('whole client Steam-context singleton accessor',0x101276d0,0x101276d6)])
    assert [engine.string(p) for p in (0x103236d8,0x103549c8,0x103549c0,0x103549b8,0x103549a8,0x1035499c)]==['Software\\Valve\\Steam','SourceModInstallPath','*.vpk','addons','%s%c%s%c%i%c%s','%s%s%c%s']
    for at,target in [(0x10170694,0x10184230),(0x101706e5,0x10184230),(0x10184230,0x10083920),(0x1018424a,0x101276d0)]:transfer(engine,at,target)
    registry_imports=[imported_service(engine,p) for p in (0x1031a008,0x1031a004,0x1031a014)]
    assert [p['symbol'] for p in registry_imports]==['RegOpenKeyExA','RegQueryValueExA','RegCloseKey'] and all(p['module'].lower()=='advapi32.dll' for p in registry_imports)
    fs,fs_spans=verify_installed_ranges(BIN/'filesystem_stdio.dll',run/'whole-destructive-filesystem-methods.local.txt',[
        ('whole actual RemoveFile virtual18',0x10006890,0x1000697c),('whole actual RenameFile virtual19',0x10006980,0x10006b40)])
    assert fs.word(0x10048074+18*4)==0x10006890 and fs.word(0x10048074+19*4)==0x10006980
    # Complete maintenance remains STATIC here. Its no-entry cleanup really is
    # the same RemoveFile method,not an innocuous query. No whole-helper claim.
    _,maintenance_spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-maintenance-static.local.txt',[
        ('whole addon list maintenance,not executed',0x101708d0,0x1017114c),('whole outer addon adjustment,not executed',0x10171150,0x1017158a)])
    libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll'];copied=[];seen=set()
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        destination=libs/name;shutil.copyfile(source,destination);protected[str(source)]=protected[str(destination)]=sha(source);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout
        pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    process=subprocess.run(['cmd','/c',str(ROOT/'work/build_addon_registry_transfer_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(process.stdout+process.stderr);assert process.returncode==0,(process.returncode,process.stdout,process.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'addon_registry_transfer_reference_x86.exe';exe_hash=verify_pe(exe,0x14c,0x10b);runs=[]
    for repeat in range(2):
        folder=run/f'repeat{repeat}';folder.mkdir();fixture=folder/'fixtures';initial,expected,wanted=fixtures(fixture)
        immutable=folder/'initial-fixtures.local.json';immutable.write_text(json.dumps({str(i):{p:hashlib.sha256(b).hexdigest() for p,b in files.items()} for i,files in initial.items()},indent=2)+'\n');protected[str(immutable)]=sha(immutable)
        (folder/'expected-addon.bin').write_bytes(wanted);report=folder/'run.local.json'
        process=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report),str(fixture)],cwd=folder,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (folder/'stdout.local.txt').write_text(process.stdout);(folder/'stderr.local.txt').write_text(process.stderr)
        assert process.returncode==0,(repeat,process.returncode,process.stdout,process.stderr)
        data=json.loads(report.read_text());assert data['passed'] and data['engine_connect'] and data['engine_disconnect'] and data['original_code_unchanged'] and data['registry_fixture_retired'] and data['addon_registry_cases']==7 and data['cache_cycles']==4 and not data['init_or_device_called']
        assert data['bound_cells']==29 and len(data['queries'])==61
        # The genuine filesystem emits warnings even for predeleting a missing
        # destination. This copied-provider console route emits each twice.
        # Authenticate every warning;do not silently discard arbitrary output.
        warnings=[f'Unable to remove {fixture/"case3/mod/addons/b.vpk"}!',
            f'Unable to rename {fixture/"case5/staging/addons/215/locked.vpk"} to {fixture/"case5/mod/addons/locked.vpk"}!',
            f'Unable to remove {fixture/"case6/mod/addons/locked.vpk"}!',
            f'Unable to rename {fixture/"case6/staging/addons/215/locked.vpk"} to {fixture/"case6/mod/addons/locked.vpk"}!']
        lines=process.stdout.splitlines();assert lines[:-1]==warnings*2,(lines[:-1],warnings*2)
        assert json.loads(lines[-1])==dict(passed=True,bound_cells=29)
        wire=Path(str(report)+'.addon.bin');actual=wire.read_bytes();assert actual==wanted,(repeat,len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None))
        for index,files in expected.items():assert tree(fixture/f'case{index}')==files,(repeat,index)
        registry_name=Path(str(wire)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableAddon_\d+_\d+',registry_name)
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER,registry_name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned registry fixture still exists')
        except FileNotFoundError:pass
        runs.append(dict(report=str(report),sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),registry_fixture_retired=True,fixture=str(fixture),cases=7,expected_filesystem_warning_lines=8));print(f'PASS original repeat{repeat}:7registry/physical-transfer cases,actual delete/move/locks,D-only mutations,owned registry retired,prior4cache pairs/full engine image preserved',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    assert sha(exe)==exe_hash
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_REGISTRY_ADDON_TRANSFER_WITH_REAL_PROCESS_LOCAL_REGISTRY_FIXTURE',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=exe_hash,warnings=0)),runs=runs,guarded_inputs=protected,connection_evidence=connection,transfer_spans=spans,filesystem_spans=fs_spans,static_maintenance_spans=maintenance_spans,real_registry_imports=registry_imports,copied_import_closure=sorted(copied),expected=dict(bytes=len(wanted),sha256=hashlib.sha256(wanted).hexdigest(),cases=7),registry_isolation_documentation='https://learn.microsoft.com/en-us/windows/win32/api/winreg/nf-winreg-regoverridepredefkey',editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['whole genuine101705F0 executes against actual RegOpenKeyExA/RegQueryValueExA/RegCloseKey;actual Windows process-only HKCU override maps to fresh exclusively owned volatile test key,real SourceModInstallPath points only into disposableD;test restores mapping and deletes/verifies absence of its own unique registry branch,never reads/modifies real Steam registry data',
        'actual installed app-id selector10184230 uses genuinely absent Steam context interfaces and returns its215fallback,not forced app ID;real FS FindFirst/Next/Close enumerate *.vpk filenames,whole RemoveFile18/RenameFile19 execute,all mutation entries constrained to declared owned source/destination directories/filenames',
        'seven cases:missing registry key,missing value,no matches,two successful transfers with existing destination replacement,repeat after consumed source,actual locked source preventing move after destination deletion,and locked destination refusing both deletion/move;all file bytes/guards and canonicalized actual operation traces match independent Python',
        'genuine4model/material cache pairs,actual owner construction/registered cleanup,whole Connect/Disconnect and entire private engine image prediction retained;temporary engine strings/vectors balance,all original executable bytes preserved;fresh strict0warning x86 build,two runs'],
        important_finding='Original addon discovery unconditionally deletes same-name destination BEFORE attempting move and ignores the move failure:locked-source case preserves source but loses old destination. This is demonstrated only on disposable owned files;do not blindly expose this behavior to original/user assets in native startup.',
        limitations=['ORIGINAL X86 REFERENCE ONLY;native64 addon/file transfer implementation not added,editor behavior unchanged;original successful destructive behavior is evidence,not authorization for native unrestricted user-file deletion',
        'opaque owned files named.vpk only;no VPK archive validation/mounting,addonlist KeyValues maintenance or whole10171150/10172200/outer10152880 executed;full native filesystem/cache/search/server/world/editor startup incomplete',
        'registry-root override is an explicit genuine OS test input;does not prove live real-Steam registry/app-ID configurations or all registry/provider side effects;selected allocator/text/whole engine image checks do not instrument provider heaps or GPU readiness'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=exe_hash,protected=len(protected),expected=result['expected'],finding=result['important_finding']),indent=2))
if __name__=='__main__':main(sys.argv[1])
