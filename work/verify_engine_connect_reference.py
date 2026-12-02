"""Whole original engine Connect/Disconnect with real private providers only.

This is an original x86 reference gate. No native x64 startup or application
compatibility is established here. Original installation is read-only.
"""
import hashlib,json,re,shutil,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-interface-bindings2/verify-qog8jfly/results.json'
PIN='bb0e64ae1c82cddcb27d9ab49144cdd719547202a8b1a5c44e162fce184a93ca'
MODULES=['tier0.dll','vstdlib.dll','filesystem_stdio.dll','shaderapidx9.dll','materialsystem.dll','studiorender.dll','datacache.dll','vphysics.dll','inputsystem.dll','vguimatsurface.dll','soundemittersystem.dll','valve_avi.dll','video_services.dll']
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def authenticate(run):
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-engine-connect.local.txt',[
      ('whole compiled singleton accessor',0x101cbf60,0x101cbf66),('whole CEngineAPI Connect',0x101cdfc0,0x101ce0f7),
      ('whole CEngineAPI Disconnect',0x101ce100,0x101ce13c),('whole material adapter/proxy setup',0x100d06e0,0x100d07a1),
      ('whole model notification install',0x100e0bf0,0x100e0c03),('whole model notification removal',0x100e0c10,0x100e0c20)])
    group,group_spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-appgroup-query.local.txt',[
      ('whole app-system group lookup',0x101f9b90,0x101f9c4c),('whole app-system group factory',0x101f9d60,0x101f9d84)])
    surface,surface_spans=verify_installed_ranges(GAME/'vguimatsurface.dll',run/'whole-surface-query.local.txt',[
      ('whole surface QueryInterface',0x100075e0,0x10007661)])
    assert surface.word(0x100c8f84+8)==0x100075e0
    assert surface.string(0x100c8a58)=='MatSystemSurface006' and surface.string(0x100c8a48)=='VGUI_Surface031'
    transfer(group,0x101f9d6d,0x101f9b90)
    cache,cache_spans=verify_installed_ranges(GAME/'datacache.dll',run/'whole-precache-methods.local.txt',[
      ('whole actual handler registration',0x1000f940,0x1000f996),('whole precache Connect',0x1000fac0,0x1000faeb),('whole precache Disconnect',0x1000fb00,0x1000fb0a)])
    _,precache_spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-precache-helper.local.txt',[
      ('whole resource/precache connection helper',0x10269670,0x102696ba),('whole resource teardown helper',0x102696c0,0x102696e7),('whole five-slot precache registration',0x10269950,0x1026997e)])
    assert cache.word(0x1002b318)==0x1000fac0 and cache.word(0x1002b31c)==0x1000fb00 and cache.word(0x1002b318+40)==0x1000f940
    transfer(im,0x10269682,0x10269950)
    assert im.word(0x101cbf61)==0x1040b8a4 and im.word(0x1040b8a4)==0x103616ec
    v=0x103616ec;assert im.word(v)==0x101cdfc0 and im.word(v+4)==0x101ce100
    classes={}
    for address in [0x1040b8a4,0x104010f8,0x10401488]:
        table=im.word(address);col=im.word(table-4);classes[hex(address)]=im.string(im.word(col+12)+8)
    assert list(classes.values())==['.?AVCEngineAPI@@','.?AVCMaterialProxyFactory@@','.?AVCMDLCacheNotify@@']
    for at,target in [(0x101ce02a,0x100d06e0),(0x101ce0d4,0x100e0bf0),(0x101ce101,0x100e0c10)]:transfer(im,at,target)
    imports={hex(at):imported_service(im,at) for at in [0x1031a4d0,0x1031a4dc,0x1031a4e4]}
    assert [v['symbol'] for v in imports.values()]==['CommandLine','Error','Warning']
    return dict(spans=spans,group_spans=group_spans,surface_spans=surface_spans,cache_spans=cache_spans,precache_spans=precache_spans,compiled_classes=classes,actual_imports=imports,scope='whole original Connect/Disconnect with real selected providers,actual surface QueryInterface and five genuine empty-handler registrations;host factory is explicit,not a complete original app-system group;no engine DLL entry/full static initialization,populated handlers,Init/device/render/native startup claim')
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in prior['builds'].values():protected[b['executable']]=b['sha256']
    def visit(p):
        p=Path(p).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.cpp','.h'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['probe_engine_connect_reference.cpp','build_engine_connect_reference.cmd','verify_engine_connect_reference.py']:visit(ROOT/'work'/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll'];copied=[];seen=set()
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=GAME/name
        if not source.exists():continue # Windows/system imports remain OS services.
        p=libs/name;shutil.copyfile(source,p);protected[str(source)]=protected[str(p)]=sha(source);copied.append(name)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout
        pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I))
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_engine_connect_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'engine_connect_reference_x86.exe';exe_hash=verify_pe(exe,0x14c,0x10b);runs=[]
    for repeat in range(2):
        report=run/f'run-{repeat}.local.json';p=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(repeat,p.returncode,p.stdout,p.stderr)
        result=json.loads(report.read_text());assert result['passed'] and result['engine_connect'] and result['engine_disconnect'] and result['original_code_unchanged'] and not result['init_or_device_called']
        assert result['precache_registrations']==5 and result['precache_handler_profile']=='unmodified empty static slots' and result['resource_present'] is False
        assert result['bound_cells']>10 and len(result['queries'])>=56;assert json.loads(p.stdout)==dict(passed=True,bound_cells=result['bound_cells'])
        if runs:assert result==json.loads(Path(runs[0]['report']).read_text()),'normalized real query/provider history must repeat exactly'
        runs.append(dict(report=str(report),sha256=sha(report),bound_cells=result['bound_cells'],queries=len(result['queries'])));print(f'PASS reference repeat{repeat}: whole Connect/Disconnect, {result["bound_cells"]} actual aliases',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    assert sha(exe)==exe_hash
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    receipt=run/'results.json';result=dict(status='VERIFIED_BOUNDED_ORIGINAL_ENGINE_CONNECT_REFERENCE_ONLY',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=exe_hash,warnings=0)),runs=runs,guarded_inputs=protected,evidence=evidence,copied_import_closure=sorted(copied),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['real copied providers,console/filesystem/material/data/model Connect ordering,default SetShaderAPI selection,whole actual CEngineAPI singleton Connect and Disconnect succeed;actual factory results,CommandLine/Warning/Error exports and hardware/material/model services are consumed without fake provider answers or direct runtime filesystem field writes',
      'all56 alias identities equal genuine preflight factory results;engine publishes runtime filesystem itself,installs actual CMaterialProxyFactory and CMDLCacheNotify,then clears model/runtime/alias bindings on real Disconnect;persistent history and three retained video globals predicted from whole instructions;all other engine bytes preserved',
      'additional explicit real material proxy API unbind ensures borrowed PRIVATE engine object lifetime before provider teardown;all code unchanged and selected guarded allocations balanced;fresh strict x86 build zero warnings,reference runs twice,original installation read-only,543editor dependencies unchanged'],
      limitations=['ORIGINAL X86 REFERENCE ONLY,no native x64 Connect implementation or completed app/server/world startup;no engine DLL entry/full static initialization/Init/Shutdown/device/render tests;other provider interfaces queried/held but their full lifetimes/readiness not established',
      'ResourceSystem004 genuinely absent;VPrecacheSystem001 is real datacache provider and receives five unchanged empty-handler registrations;populated callbacks,full static initialization and resource listener behavior remain unverified;full map-name/helper/native startup and workflow still pending'])
    receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=exe_hash,protected=len(protected),runs=runs),indent=2))
if __name__=='__main__':main(sys.argv[1])
