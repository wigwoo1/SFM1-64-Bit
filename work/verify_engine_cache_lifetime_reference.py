"""Complete genuine model/material invalidation on real constructed empty owners.

Original x86 reference only. No native cache implementation or whole addon /
search startup claim. All original installation inputs remain read-only.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_engine_connect_reference import authenticate,MODULES
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer,pointer_refs

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-model-loader-pool1/verify-l1fg7phf/results.json'
PIN='3ce17d2ea85f296c8528eabea71103fc9c53daad883ac5f6de0e2dda1b45c2b5'
FILES=('engine_cache_lifetime_reference_fixture.h','probe_engine_cache_lifetime_reference.cpp','build_engine_cache_lifetime_reference.cmd','verify_engine_cache_lifetime_reference.py')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for build in prior['builds'].values():protected[build['executable']]=build['sha256']
    for row in prior['runs']:protected[row['output']]=row['sha256']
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
    connected_evidence=authenticate(run)
    engine,engine_spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-cache-engine-owners.local.txt',[
        ('whole registered render-owner initializer',0x10308e70,0x10308e86),('whole registered render-owner cleanup',0x103158b0,0x103158ba),
        ('whole CModelRender constructor',0x100d8d80,0x100d8e0c),('whole embedded render-buffer reset',0x100d7220,0x100d72a0),
        ('whole render-owner destructor',0x100d8e10,0x100d8ed8),('whole render virtual10',0x100d6fc0,0x100d6ffd),('whole render virtual14',0x100d8f10,0x100d8f9d),
        ('whole nested render dictionary retirement',0x100d8070,0x100d80b3),('whole nested render dictionary head',0x100d4e80,0x100d4f19),
        ('whole nested render dictionary clear',0x100d7500,0x100d75bd),('whole nested render dictionary destructor',0x100d7dd0,0x100d7e30),('whole nested render records clear',0x100d4b70,0x100d4be6),
        ('whole registered model-loader initializer',0x10309b80,0x10309b96),('whole model-loader constructor',0x100e7eb0,0x100e7f0e),('whole registered loader cleanup',0x10315db0,0x10315dce),
        ('whole model virtual19 invalidation',0x100e66a0,0x100e6787)])
    assert engine.word(0x10401178)==0x105cb978 and engine.word(0x1034086c+40)==0x100d6fc0 and engine.word(0x1034086c+56)==0x100d8f10
    assert engine.string(engine.word(engine.word(0x10340868)+12)+8)=='.?AVCModelRender@@'
    for at,target in [(0x10308e75,0x100d8d80),(0x10308e7f,0x102de494),(0x103158b5,0x100d8e10),(0x100d8e03,0x100d7220),(0x100d8e43,0x100d7220),(0x100d8e52,0x100d8070),(0x100d8e5a,0x100d7dd0),(0x100d8e62,0x100d4b70)]:transfer(engine,at,target)
    render_initializer_refs=pointer_refs(engine,0x10308e70);assert render_initializer_refs
    material,material_spans=verify_installed_ranges(BIN/'materialsystem.dll',run/'whole-material-cache-services.local.txt',[
        ('whole registered texture manager initializer,normal DLL initialization',0x10094310,0x10094326),('whole texture manager constructor',0x10041e00,0x10041eea),
        ('whole material virtual71 invalidation',0x1000fed0,0x1000ff6a),('whole material context lock106',0x1000ede0,0x1000eebe),('whole material context unlock107',0x1000e5d0,0x1000e656),
        ('whole material context flush40 adapter',0x1000e3c0,0x1000e3e6),('whole actual hardware context Flush',0x10026130,0x1002615d),
        ('whole material FirstMaterial adapter',0x10010b20,0x10010b2b),('whole material NextMaterial adapter',0x10010b30,0x10010b3f),('whole material InvalidMaterial',0x1000e950,0x1000e956),
        ('whole texture manager virtual13 unused retirement',0x10042490,0x1004254e)])
    assert material.word(0x10101a84)==0x1011b370 and material.word(0x1009cc74+52)==0x10042490
    assert material.string(material.word(material.word(0x1009cc70)+12)+8)=='.?AVCTextureManager@@'
    assert material.string(material.word(material.word(0x1009a6a8)+12)+8)=='.?AVCMatRenderContext@@'
    assert material.word(0x1009a6ac+16)==0x10026130
    for slot,target in [(40,0x1000e3c0),(71,0x1000fed0),(78,0x10010b20),(80,0x1000e950),(106,0x1000ede0),(107,0x1000e5d0)]:assert material.word(0x100984cc+4*slot)==target
    transfer(material,0x10094315,0x10041e00);texture_initializer_refs=pointer_refs(material,0x10094310);assert texture_initializer_refs
    imports=[imported_service(material,p) for p in (0x100951a4,0x10095134,0x100950a0)]
    assert 'Get@CThreadLocalBase' in imports[0]['symbol'] and 'Set@CThreadLocalBase' in imports[1]['symbol'] and imports[2]['symbol']=='GetCurrentThreadId'
    shader,shader_spans=verify_installed_ranges(BIN/'shaderapidx9.dll',run/'whole-shader-cache-services.local.txt',[
        ('whole ShaderApi030 material flush84',0x10019a10,0x10019a54),('whole actual shader lock193 and unlock194 RET',0x100063f0,0x100063f1)])
    assert shader.word(0x100fcedc+84*4)==0x10019a10 and shader.word(0x100fcedc+193*4)==shader.word(0x100fcedc+194*4)==0x100063f0
    cache,cache_spans=verify_installed_ranges(BIN/'datacache.dll',run/'whole-mdl-cache-flush.local.txt',[
        ('whole actual MDLCache virtual26 flush',0x1000c400,0x1000c44b)])
    assert cache.word(0x1002acbc+26*4)==0x1000c400
    libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll'];copied=[];seen=set()
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        destination=libs/name;shutil.copyfile(source,destination);protected[str(source)]=protected[str(destination)]=sha(source);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout
        pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    expected=b''.join(struct.pack('<13I',i,1,1,1,1,int(i>=2),1,1 if i<2 else 2,1,1 if i<2 else 2,1,0,0xffff) for i in range(4));(run/'expected-cache.bin').write_bytes(expected)
    process=subprocess.run(['cmd','/c',str(ROOT/'work/build_engine_cache_lifetime_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(process.stdout+process.stderr);assert process.returncode==0,(process.returncode,process.stdout,process.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'engine_cache_lifetime_reference_x86.exe';exe_hash=verify_pe(exe,0x14c,0x10b);runs=[]
    for repeat in range(2):
        report=run/f'run-{repeat}.local.json';process=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(process.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(process.stderr)
        assert process.returncode==0,(repeat,process.returncode,process.stdout,process.stderr)
        data=json.loads(report.read_text());assert data['passed'] and data['engine_connect'] and data['engine_disconnect'] and data['original_code_unchanged'] and not data['init_or_device_called']
        assert data['cache_cycles']==4 and data['model_render_constructor_and_cleanup'] and data['complete_model_and_material_cache_pair']
        assert data['precache_registrations']==5 and data['precache_handler_profile']=='unmodified empty static slots' and data['resource_present'] is False
        assert data['bound_cells']==29 and len(data['queries'])==61;assert json.loads(process.stdout)==dict(passed=True,bound_cells=29)
        wire=Path(str(report)+'.cache.bin');actual=wire.read_bytes();assert actual==expected,(repeat,len(actual),len(expected),actual.hex(),expected.hex())
        if runs:assert data==json.loads(Path(runs[0]['report']).read_text()),'exact normalized real connection provenance repeats'
        runs.append(dict(report=str(report),sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),cache_cycles=4,bound_cells=29,queries=61));print(f'PASS original repeat{repeat}:4whole model/material invalidations,genuine owners,real locks/context/shader flushes,registered cleanup,whole engine image prediction',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    assert sha(exe)==exe_hash
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_EMPTY_MODEL_MATERIAL_CACHE_LIFETIME_REFERENCE_ONLY',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=exe_hash,warnings=0)),runs=runs,guarded_inputs=protected,connected_evidence=connected_evidence,engine_owner_spans=engine_spans,material_spans=material_spans,shader_spans=shader_spans,cache_spans=cache_spans,render_initializer_refs=[hex(p) for p in render_initializer_refs],texture_initializer_refs=[hex(p) for p in texture_initializer_refs],real_tls_imports=imports,copied_import_closure=sorted(copied),expected=dict(bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest(),cycles=4),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['actual registered engine CModelRender and CModelLoader initialization/registered cleanup,exact constructor BSS receiver windows and entire eager pool backing predicted;actual normal private material DLL initialization gives constructor-predicted CTextureManager and real embedded hardware context,RTTI/vtables/CRT references authenticated',
        'accepted real-provider console/filesystem/material/data/model/precache and whole engine Connect/Disconnect preserved;whole model virtual19 actually dispatches real render virtual10/14 and actual MDLCache26 mask7FFFFFFB,four times;empty state comes from genuine constructors,not forced counts or replacement services',
        'whole material virtual71 executes four times;real material TLS/recursive lock106/unlock107 and texture manager13 observed twice;further two cycles observe actual hardware Flush(true),two genuine ShaderAPI84 calls and actual shader193/194 lock/unlock methods,which are real RET bodies;all normal material lock counters return0 and genuine default context remains in TLS',
        'normalized actual observation counts/context/lock/material handle results match independent Python208byte oracle;model/texture/MDL owner windows and complete pool bytes preserved;registered retirement and CRT cleanup balance selected allocator,entire private engine image matches independent expected owner/sentinel/history changes and frozen OS critical-section allowance;all provider executable bytes preserved'],
        boundaries=['ORIGINAL X86 REFERENCE ONLY;real private providers run normal DLL initialization while private engine image runs selected genuine constructors/CRT,not full engine DllMain/static startup',
        'atexit registrations for two selected engine owners captured at declared boundary and exact genuine callbacks explicitly run in reverse;allocator and real OS CRT imports are acknowledged fixture services',
        'actual normal provider factory search is the accepted explicit host,not full original application group;no forced optional-service absence,installed ready counts,selected vptrs or successful cache/context/lock shims'],
        limitations=['genuinely empty direct-thread cache profile only;no model/texture/material records or GPU resources loaded,MDL section Init/Shutdown not exercised here,populated resource release and device/draw behavior remain unverified',
        'ShaderAPI84 entry/return and installed code integrity verified;complete downstream mesh/device state and provider heaps not independently predicted/instrumented;no rendering/GPU readiness claim',
        'native64 cache integration,whole addon adjustment with actual disposable file writes,whole filesystem search setup/second gameinfo read and full engine/server/world/editor compatibility remain incomplete;new files outside editor dependency closure,no editor rebuild or feature claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=exe_hash,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
