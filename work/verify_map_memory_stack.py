"""Real OS-backed map allocation lifetime, original x86 versus owned native x64."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import pointer_refs,transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
PRIOR=TEST/'20261202-game-server-global1/verify-b93j3bs7/results.json'
PIN='b688c984b33cf03f0a1f2380f95167a2f2700659d6060c4be66c86c1a9aac4a6'
RESERVE=48*1024*1024;INITIAL=32*1024*1024
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def oracle():
    out=bytearray();events=[];cursor=committed=limit=capacity=gran=initial=0;live=dirty=0
    def event(kind,offset,size,flags,protection=0):events.append((kind,offset,size,flags,protection,1))
    def snapshot(phase):
        out.extend(struct.pack('<11I',phase,cursor,committed,limit,live,dirty,capacity,16,gran,initial,len(events)))
        for row in events:out.extend(struct.pack('<6I',*row))
    def allocate(phase,size):
        nonlocal cursor,committed,dirty
        extent=(size+15)//16*16 if size else 16;end=cursor+extent;target=(end+65535)//65536*65536
        if target>committed:event(2,committed,target-committed,0x1000,4);committed=target;dirty=1
        cursor=end;snapshot(phase)
    snapshot(0);live=dirty=1;limit=capacity=RESERVE;gran=65536;initial=committed=INITIAL
    event(1,0,RESERVE,0x2000,1);event(2,0,INITIAL,0x1000,4);snapshot(1);snapshot(2)
    for phase,size in [(3,0),(4,1),(5,17),(6,32768),(7,8192),(8,33*1024*1024)]:allocate(phase,size)
    event(3,INITIAL,committed-INITIAL,0x4000);committed=INITIAL;cursor=64;snapshot(9)
    allocate(10,17);cursor=0;snapshot(11);allocate(12,1)
    event(3,0,committed,0x4000);cursor=committed=dirty=0;snapshot(13);allocate(14,0)
    event(3,0,committed,0x4000);event(4,0,0,0x8000);cursor=committed=dirty=live=0;snapshot(15)
    assert len(events)==8
    return bytes(out),events

def authenticate(run):
    im,spans=verify_installed_ranges(ENGINE,run/'whole-map-memory-services.local.txt',[
      ('whole memory global initializer',0x10311690,0x103116a6),('whole actual memory cleanup callback',0x10318ea0,0x10318eaa),
      ('whole tracking control initializer',0x103116c0,0x103116e5),('whole actual tracking cleanup callback',0x10318eb0,0x10318eba),
      ('whole memory owner constructor',0x10258450,0x10258473),('whole committed-size getter',0x10258480,0x10258487),
      ('whole memory reset',0x10258490,0x102584d0),('whole reserve and initialize',0x102584d0,0x102585d1),
      ('whole memory shutdown',0x102585e0,0x1025862d),('whole commit change',0x10258630,0x102586ff),
      ('whole allocation point rewind',0x10258700,0x10258777),('whole memory destructor',0x10258780,0x1025878c),
      ('whole outer untracked/tracked allocation',0x101e52a0,0x101e5375),('whole CRT zeroing entry',0x102de530,0x102de5aa),
      ('whole tracking short constructor',0x1024fc70,0x1024fcd7),('whole tracking Create worker',0x1024f990,0x1024fb04),
      ('whole control destructor',0x1024f880,0x1024f8b7),('whole color parse prerequisite',0x1024e9a0,0x1024ea65),
      ('whole buffer cleanup',0x10002120,0x10002181),('whole production map-memory setup',0x101e5170,0x101e5219)])
    assert pointer_refs(im,0x10311690)==[0x1031ba38] and pointer_refs(im,0x103116c0)==[0x1031ba40]
    assert im.word(0x10311691)==0x106702e8 and im.word(0x1031169b)==0x10318ea0
    assert im.word(0x103116d0)==0x10670310 and im.word(0x103116da)==0x10318eb0
    assert im.string(0x10366580)=='hunk_track_allocation_types' and im.string(0x1031ebfc)=='0'
    assert im.string(im.word(0x1041247c))=='' and im.word(0x1041247c)==0x1031c308
    for at,target in [(0x10311695,0x10258450),(0x1031169f,0x102de494),(0x10318ea5,0x10258780),
      (0x103116d4,0x1024fc70),(0x103116de,0x102de494),(0x10318eb5,0x1024f880),
      (0x1024fccb,0x1024f990),(0x101e5330,0x10258630),(0x101e5343,0x102de530),(0x101e5188,0x102584d0)]:transfer(im,at,target)
    api={0x1031a138:'VirtualAlloc',0x1031a13c:'VirtualFree',0x1031a160:'GetSystemInfo'}
    imports=[imported_service(im,a) for a in api]
    assert all(row['module'].lower()=='kernel32.dll' and row['symbol']==api[int(row['iat_va'],16)] for row in imports)
    # Production setup's actual first successful request, not a forced owner.
    assert im.word(0x101e5174)==INITIAL and im.word(0x101e5179)==65536 and im.word(0x101e517e)==RESERVE
    return dict(spans=spans,os_imports=imports,production_setup_executed=False,production_member_init_arguments=dict(maximum=RESERVE,commit=65536,initial=INITIAL,alignment=16),tracking_control=dict(name='hunk_track_allocation_types',default='0',object='0x10670310',genuinely_constructed=True,registered=False))

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    protected[prior['executable']]=prior['executable_sha256']
    for path,digest in protected.items():assert sha(path)==digest,path
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                sibling=path.parent/(module+'.py')
                if sibling.exists():visit(sibling)
    for name in ('source_map_memory_stack_candidate.h','probe_map_memory_stack.cpp','build_map_memory_stack.cmd','verify_map_memory_stack.py'):visit(ROOT/'work'/name)
    evidence=authenticate(run);inputs=run/'inputs';inputs.mkdir();engine=inputs/'engine.dll';shutil.copyfile(ENGINE,engine);protected[str(engine)]=sha(ENGINE)
    expected,events=oracle();(run/'independent-expected.bin').write_bytes(expected)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_map_memory_stack.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240);(run/'build-console.local.txt').write_text(build.stdout+build.stderr)
    assert build.returncode==0,(build.returncode,build.stdout,build.stderr);builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'map_memory_stack_{arch}.exe';executable_digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=executable_digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(engine) if arch=='x86' else '-',str(wire)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr)
            assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr,str(run))
            report=json.loads(p.stdout);assert report==dict(passed=True,snapshots=16,allocations=9,os_calls=8,reserve_bytes=RESERVE,initial_commit_bytes=INITIAL),report
            actual=wire.read_bytes()
            if actual!=expected:raise AssertionError((arch,repeat,'memory/OS oracle mismatch',len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None)))
            runs.append(dict(architecture=arch,repeat=repeat,result=report,bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}:16states,9allocations,real8OSoperations and full committed payload checks',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_AND_NATIVE64_MAP_MEMORY_STACK',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest(),os_events=events),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['actual original global memory initializer and tracking control constructor with real zero default,whole reserve/initialize and actual outer101E52A0 allocations,whole rewind/reset and actual registered cleanup callbacks execute intact','real48MiB OS reserve/32MiB initial commit/64KiB growth/16byte allocation alignment;new OS reservation and each committed/reserved/free region checked with actual VirtualQuery;8observed OS calls delegate actual VirtualAlloc/Free without chosen returned addresses','nine0/1/17/32768/8192/33MiB/later reused requests;full rounded zeroing,uncleared byte retention,authored client bytes,commit growth,rewind retaining initial32MiB,reset retaining pages,full decommit,recommit zero-fill and complete release','all committed payload bytes match separately authored client/retention model at every snapshot,not only sampled endpoints;original full36byte owner/padding and every88byte actual control field checked;surrounding complete engine image and final CRT state checked;code unchanged','independent typed native64 owner uses actual fullwidth OS base plus safe size_t offsets/capacity;above4GiB pointers;no original inputs/runtime/imports/DLL names;16semantic owner/OS histories match original and independent Python prediction twice','fresh strict x86/x64 builds zero warnings,two full runs each,PE32+/asInvoker/8MiB/directKERNEL32only;3native unsupported extent/ownership inputs refuse before effects;protected originals/accepted artifacts/543editor closure unchanged'],
      limitations=['isolated successful untracked map-memory service;not full production setup wrapper101E5170 cache notification,whole map-start caller,edict storage publication/reset/allocation/free,world or editor integration','tracking control genuinely constructed with its real default0 in a pre-console-registration fixture;enabled tracking tree and registered public control mutation/lifetime unverified;native allocator does not implement that registry/control','member initialize uses actual production arguments directly,not generic reserve/commit modes;native initializer accepts only named production configuration;native failure/reinit/thread/general primitive contract differs or remains unverified','original memory-owner raw pointer layout is not native ABI;normalization records relative offsets and scalar state. Original retired raw cursor/end pointers are stale;native owning base cleared and safe offsets/capacity retained','actual OS successful calls observed/delegated;OS failure/allocator OOM callback and original retry/fatal paths not tested or stubbed to success;captured exit registration not original atexit-list implementation;no DllMain/original application interaction','native CGameServer owner,full entity/network destruction and standard Spawn/think/script/physics/cache90/world/workflow compatibility remain incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,guarded=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
