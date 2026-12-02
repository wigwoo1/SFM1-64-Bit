"""Registered genuine CModelLoader lifetime and fixed opaque native64 storage."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from collections import deque
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer,pointer_refs
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-process-environment2/verify-an1xc5ih/results.json'
PIN='2b15de18fc0fff4384eef3d36d50ed344a1052c9e919408e134dff36624d5ce2'
FILES=('source_model_loader_pool_candidate.h','probe_model_loader_pool.cpp','build_model_loader_pool.cmd','verify_model_loader_pool.py')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    out=bytearray();counts=[];free=deque();links=[];written=set();active=peak=phase=allocations=0
    def put(*values):out.extend(struct.pack('<'+'I'*len(values),*values))
    def grow():
        count=(len(counts)+1)*1024;first=len(links)+1;counts.append(count)
        free.extend(range(first,first+count));links.extend(range(first+1,first+count));links.append(0)
    def borrow():
        nonlocal active,peak,allocations
        if not free:grow()
        identity=free.popleft();written.add(identity);active+=1;peak=max(peak,active);allocations+=1;return identity
    def release(identity):
        nonlocal active
        links[identity-1]=free[0] if free else 0;free.appendleft(identity);active-=1
    def clear():
        nonlocal active
        counts.clear();free.clear();links.clear();written.clear();active=0
    def snapshot():
        nonlocal phase
        put(phase,len(counts),active,peak,len(links),len(free));put(*free)
        for identity,link in enumerate(links,1):
            put(link)
            out.extend(bytes(((identity*37+byte*13)^(identity>>5))&255 for byte in range(8,324)) if identity in written else b'\xa5'*316)
        phase+=1
    grow();snapshot()
    for count in (0,1,1024,1025,3072,3073):
        for _ in range(count):borrow()
        snapshot();clear();snapshot()
    first=borrow();second=borrow();assert (first,second)==(1,2);snapshot();release(first);snapshot();assert borrow()==first;snapshot();release(second);release(first);snapshot();assert active==0;clear();snapshot()
    assert (phase,allocations,peak)==(18,8198,3073)
    return bytes(out)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for build in prior['builds'].values():protected[build['executable']]=build['sha256']
    for row in prior['runs']:
        protected[row['output']]=row['sha256'];protected[row['report']]=row['report_sha256']
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.cpp','.h'):
            for include in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/include)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(module+'.py')).exists():visit(path.parent/(module+'.py'))
    for name in FILES:visit(ROOT/'work'/name)
    for path,digest in protected.items():assert sha(path)==digest,path
    im,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-model-lifetime.local.txt',[
        ('whole registered model initializer',0x10309b80,0x10309b96),('whole model constructor',0x100e7eb0,0x100e7f0e),
        ('whole actual registered cleanup',0x10315db0,0x10315dce),('whole nested empty vector destructor',0x10002120,0x10002181),
        ('whole nested pool constructor',0x10256290,0x10256303),('whole linear pool growth',0x102561b0,0x10256239),
        ('whole no-argument pool allocation',0x10256310,0x1025634e),('whole pool free',0x10256160,0x10256179),
        ('whole pool clear',0x10256120,0x10256160),('whole pool destructor',0x10256180,0x102561a7),
        ('whole model tree destructor',0x100e76b0,0x100e7714),('whole model tree clear',0x100e6940,0x100e69ef)])
    assert im.word(0x10401484)==0x105ce600 and im.word(0x10342b8c+19*4)==0x100e66a0
    assert im.string(0x10342b68)=='CModelLoader::m_ModelPool'
    for at,target in [(0x10309b85,0x100e7eb0),(0x10309b8f,0x102de494),(0x100e7ef5,0x10256290),(0x10315db5,0x10002120),(0x10315dbf,0x10256180),(0x10315dc9,0x100e76b0),(0x100e76b4,0x100e6940),(0x102561a2,0x10256120)]:transfer(im,at,target)
    initializer_refs=pointer_refs(im,0x10309b80);assert initializer_refs
    # Whole cache bodies authenticated STATIC ONLY. Their transitive service
    # owners are not manufactured/zeroed to let this pool-only test call them.
    _,cache_spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-model-cache-static.local.txt',[
        ('whole model virtual19 invalidation,not executed',0x100e66a0,0x100e6787)])
    material,material_spans=verify_installed_ranges(BIN/'materialsystem.dll',run/'whole-material-cache-static.local.txt',[
        ('whole material virtual71 invalidation,not executed',0x1000fed0,0x1000ff6a)])
    slots={str(i):hex(material.word(0x100984cc+i*4)) for i in (40,71,78,79,80,106,107)}
    assert slots=={'40':'0x1000e3c0','71':'0x1000fed0','78':'0x10010b20','79':'0x10010b30','80':'0x1000e950','106':'0x1000ede0','107':'0x1000e5d0'}
    assert material.word(0x1000ff4e)==0x10101a84 and material.b[material.offset(0x1000ff57):material.offset(0x1000ff57)+2]==b'\xff\xd0'
    inputs=run/'inputs';inputs.mkdir();engine=inputs/'engine.dll';shutil.copyfile(BIN/'engine.dll',engine);protected[str(engine)]=sha(engine)
    expected=oracle();(run/'expected.bin').write_bytes(expected)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_model_loader_pool.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'model_loader_pool_{arch}.exe';digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(imports)
        dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(name not in exe.read_bytes().lower() for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'materialsystem.dll'))
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';process=subprocess.run([str(exe),str(engine) if arch=='x86' else '-',str(wire)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(process.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(process.stderr)
            assert process.returncode==0,(arch,repeat,process.returncode,process.stdout,process.stderr)
            assert json.loads(process.stdout)==dict(passed=True,snapshots=18,allocations=8198,peak=3073),process.stdout
            actual=wire.read_bytes();assert actual==expected,(arch,repeat,len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
            runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),sha256=sha(wire),snapshots=18,allocations=8198));print(f'PASS {arch} repeat{repeat}:18states,8198allocations,3linear slabs,whole backing,retained peak,reset/reuse/cleanup',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    for build in builds.values():assert sha(build['executable'])==build['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_MODEL_LOADER_REGISTERED_LIFETIME_AND_OPAQUE_NATIVE_POOL',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,model_lifetime_spans=spans,static_model_cache_spans=cache_spans,static_material_cache_spans=material_spans,static_material_slots=slots,model_initializer_refs=[hex(p) for p in initializer_refs],expected=dict(bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest(),snapshots=18,allocations=8198,peak=3073),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['genuine global model initializer constructs actual BSS receiver105CE600,installs genuine vtable10342B8C and comparator,constructs actual324byte/1024cell/growth1/alignment1 pool and eagerly allocates first slab;one exact captured exit registration10315DB0,not fabricated vtable/count/state',
        '18states:counts0/1/1024/1025/3072/3073,three linear growth slabs1024/2048/3072,whole free-chain/link/header/payload/unused/tail-poison bytes checked independently,bulk clear invalidates borrows and resets capacity/active while retaining peak3073;freed cell reused,all final borrows returned',
        'actual registered cleanup executes complete nested vector/pool/tree destructors,real guarded allocator retires model backing,whole CRT retirement completes;entire private engine image equals independently predicted state plus explicit frozen CRT OS critical-section allowance;original code bytes preserved',
        'owned64 opaque storage uses native-width links via memcpy,distinct fixed profile,exclusive ownership/no native model_t ABI claim;explicit clear/close and actual native scope destructor retire backing;strict0warning builds,four process runs,all logical output bytes equal independent Python'],
        static_findings=['whole material virtual71 body1000FED0..1000FF69 invokes material virtual106/40/78/80/79/107 plus per-material virtual60 and unconditional global10101A84 virtual13;actual dependencies require genuine readiness before runtime execution',
        'whole model virtual19 remains authenticated static only;pool initialization alone does not satisfy actual static-prop/cache service lifetimes or populated model records'],
        boundaries=['guarded host alloc/realloc/free and authenticated OS CRT services are declared fixture services;atexit registration alone is captured then exact captured genuine cleanup explicitly executes,no full original exit-registry/DllMain claim',
        '324byte cells are opaque storage;native links consume8bytes rather than4,not original32 ABI reinterpretation or serialization;model tree/vector genuinely empty from actual constructor,not forced counts;pool raw borrow payload begins at byte8'],
        limitations=['pool lifetime/storage only,no model asset loading/model-record construction or whole cache invalidation;material/static-prop owner lifetimes,full addon/search/engine startup remain incomplete',
        'selected successful allocator profile and at most3slabs tested;original allocation failure/leak diagnostics,extreme counts,concurrency and populated nested tree/vector behavior unverified',
        'new standalone component not integrated into editor;no editor dependency changes/rebuild,new user feature or full native SFM compatibility claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
