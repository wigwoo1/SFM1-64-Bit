"""Actual engine auxiliary pool and engine cleanup versus independent native64."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from collections import deque
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import pointer_refs,transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
PRIOR=TEST/'20261202-standard-entity-audit4/audit-h5foje2u/results.json'
PIN='f38d605394e49fc0ec26064c9de11e31ebef9eb37590f010e874cb32cc687bdc'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    out=bytearray();metadata=bytearray();free=deque(range(1,8193));slabs=1;active=peak=0;written=set()
    def put(*v):out.extend(struct.pack('<'+'I'*len(v),*v))
    def snapshot(phase):
        put(phase,128,8192,2,128,slabs,active,peak,len(free));put(*free)
        for identity in (1,2,3,8192,8193,8194,16384):
            present=identity<=slabs*8192;put(int(present))
            if present:out.extend(bytes(((identity*37+j*13)^(identity>>5))&255 for j in range(8,128)) if identity in written else b'\xa5'*120)
    def allocate():
        nonlocal slabs,active,peak
        if not free:free.extend(range(slabs*8192+1,(slabs+1)*8192+1));slabs+=1
        identity=free.popleft();active+=1;peak=max(peak,active);written.add(identity);return identity
    def release(identity):
        nonlocal active
        free.appendleft(identity);active-=1
    def list_state(phase,first,count,pointer):metadata.extend(struct.pack('<7I',phase,first,count&0xffff,pointer,0x11223344,0x55667788,active))
    snapshot(0)
    for i in range(8194):
        assert allocate()==i+1
        if i==0:snapshot(1)
        if i==8191:snapshot(2)
    snapshot(3)
    released=(1,2,3,8192,8193,8194)
    for i,(identity,count) in enumerate(zip(released,(5,6,8,16,32,64))):
        list_state(4*i,0x120+i,count,identity);release(identity);list_state(4*i+1,0x120+i,0,0);list_state(4*i+2,0x120+i,0,0)
    snapshot(4)
    for i,count in enumerate((0,1,4,-1,-32768)):
        list_state(30+2*i,0x220+i,count,0xf0000001);list_state(31+2*i,0x220+i,count,0xf0000001)
    snapshot(5)
    for identity in range(8194,0,-1):
        if identity not in released:release(identity)
    snapshot(6);borrowed=[allocate() for _ in range(3)];assert borrowed==[4,5,6];snapshot(7)
    for identity in reversed(borrowed):release(identity)
    snapshot(8);assert active==0;slabs=0;free.clear();snapshot(9)
    return {'pool':bytes(out),'lists':bytes(metadata)}

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);assert sha(PRIOR)==PIN
    prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                dependency=path.parent/(module+'.py')
                if dependency.exists():visit(dependency)
    for name in ('source_network_auxiliary_pool_candidate.h','probe_network_auxiliary_pool.cpp','build_network_auxiliary_pool.cmd','verify_network_auxiliary_pool.py'):visit(ROOT/'work'/name)
    im,spans=verify_installed_ranges(ENGINE,run/'complete-pool-services.local.txt',[
      ('whole actual installed pool initializer',0x1030c030,0x1030c05c),('whole captured actual cleanup',0x10316c40,0x10316c4a),
      ('whole pool construction',0x10256290,0x10256303),('whole pool growth',0x102561b0,0x10256239),
      ('whole no-argument allocation',0x10256310,0x1025634e),('whole free',0x10256160,0x10256179),
      ('whole clear',0x10256120,0x10256160),('whole destructor',0x10256180,0x102561a7),
      ('whole engine virtual18C network cleanup',0x1012a300,0x1012a32e)])
    assert im.word(im.word(0x10402a1c)+0x18c)==0x1012a300 and im.string(0x1034bb3c)=='pvsinfopool'
    transfer(im,0x1030c04b,0x10256290);transfer(im,0x10316c45,0x10256180);transfer(im,0x1012a317,0x10256160)
    refs=pointer_refs(im,0x1030c030);assert refs==[0x1031b284] and im.word(0x1031b284)==0x1030c030,[hex(p) for p in refs]
    allocator=imported_service(im,0x1031a4e8);assert allocator['module']=='tier0.dll' and 'g_pMemAlloc' in allocator['symbol']
    inputs=run/'inputs';inputs.mkdir();engine=inputs/'engine.dll';shutil.copyfile(ENGINE,engine);protected[str(engine)]=sha(ENGINE)
    expected=oracle()
    for name,value in expected.items():(run/f'expected-{name}.bin').write_bytes(value)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_network_auxiliary_pool.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'network_auxiliary_pool_{arch}.exe';executable_digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(imports)
        dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(name not in exe.read_bytes().lower() for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll'))
        builds[arch]=dict(executable=str(exe),sha256=executable_digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(engine) if arch=='x86' else '-',str(wire)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(passed=True,cells_allocated=8194,dynamic_cleanups=6,small_metadata_cases=5,snapshots=10),p.stdout
            for name,wanted in expected.items():
                actual=(wire if name=='pool' else Path(str(wire)+'.lists.bin')).read_bytes()
                if actual!=wanted:raise AssertionError((arch,repeat,name,len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None)))
            runs.append(dict(architecture=arch,repeat=repeat,pool_sha256=sha(wire),lists_sha256=sha(str(wire)+'.lists.bin')));print(f'PASS {arch} repeat{repeat}: actual8194cells,2slabs,6dynamic cleanups,full free-chain/payload/retirement checks',flush=True)
    # Rebuild/repeat the last composed lifecycle gate, not merely its old
    # receipt. This new standalone pool does not claim editor integration.
    regression=subprocess.run([sys.executable,str(ROOT/'work/verify_level_map_owned.py'),str(run/'map-regression')],cwd=ROOT,capture_output=True,text=True,timeout=420)
    (run/'map-regression-console.local.txt').write_text(regression.stdout+regression.stderr);assert regression.returncode==0,(regression.returncode,regression.stdout,regression.stderr)
    match=re.search(r'\{\s*"receipt"\s*:',regression.stdout);assert match;report=json.loads(regression.stdout[match.start():]);regression_receipt=Path(report['receipt']);assert sha(regression_receipt)==report['sha256'];reg=json.loads(regression_receipt.read_text())
    for path,digest in protected.items():assert sha(path)==digest,path
    for path,digest in reg['guarded_inputs'].items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    for profile in builds.values():assert sha(profile['executable'])==profile['sha256']
    result=dict(status='VERIFIED_BOUNDED_ACTUAL_AUXILIARY_POOL_AND_NATIVE64_STORAGE_CLEANUP',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,
      spans=spans,allocator=allocator,expected={name:dict(bytes=len(value),sha256=hashlib.sha256(value).hexdigest()) for name,value in expected.items()},map_regression=dict(receipt=str(regression_receipt),sha256=sha(regression_receipt),native=reg['native'],reference=reg['reference']),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['actual original global initializer1030C030/constructor/growth/free/allocate/destructor/Clear;128byte cells,8192per constant-growth slab,128alignment,two real guarded slabs;actual initializer-supplied cleanup invoked','six real pooled data pointers/count5,6,8,16,32,64 consumed through original engine virtual18C;caller word0/trailing words/redzones retained,pointer/count cleared and repeated cleanup inactive;five backed inline metadata cases including signed negative counts unchanged','independent native64 owned pool has actual fullwidth slab/cell/intrusive free pointers,typed native caller fields and native ownership refusal checks;no original inputs/imports/runtime in owned exe','independent free-order/metadata/sample payload oracle;every non-link payload tail byte of every cell also checked against authored client bytes at every snapshot;all selected allocator redzones/retirement poison checked','fresh strict x86/x64 zero warnings,two runs each;latest actual map/rules original and native lifecycle freshly rebuilt and repeated with all9streams unchanged'],
      limitations=['standalone auxiliary storage service only;not yet composed into full base/network entity destruction or CGameServer edict allocation/free/ServerGameEnts lifecycle;full original world/editor/workflow remains incomplete','original CRT initialized genuinely;initializer exit-registration request is a declared captured host registration boundary,then its actual destructor callback executes;original CRT atexit list implementation is not verified here','explicitly backed guarded underlying allocation/free service and dedicated copied engine image;no original DllMain/application launch. Native storage header sizes and metadata representation differ;normalized observation wire is not original C++ABI','original arbitrary growth modes,allocation failure,overflow/thread safety,invalid/double free and live-client pool destruction outside successful tested contract;native rejects invalid ownership and close with active clients;native entire heap parity is not claimed','list metadata inputs are controlled backed callers,including real pool ownership for allocated cases;the actual world cluster-list producer and its geometric selection are not executed by this gate'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,guarded=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
