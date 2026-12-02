"""Whole successful map setup/reset, real budget inputs/cache/OS, native parity."""
import ctypes,hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from derive_map_memory_setup_fixture import fixture_source
from verify_map_memory_stack import authenticate as authenticate_memory
from verify_cache_budget_reference import authenticate as authenticate_cache
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer,pointer_refs
from audit_source_inline_numbering import DUMP
from pe_image import Image

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261202-native-cache-budget1/verify-4dqgyunt/results.json'
PIN='9d827eec3bc0705ea966ec61e0d977da8915459a22d59eef7ef7811cb6362aa1'
PROFILES=['default','minimum','heap1','heap196608','heap2097152']
MIB=1024*1024
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def oracle(profile,total):
    out=bytearray();callbacks=bytearray();events=[]
    def words(*values):out.extend(struct.pack('<'+'I'*len(values),*values))
    def snapshot(phase):
        used=32768 if phase in (2,3) else 40960 if phase in (4,5) else 0
        committed=32*MIB if 1<=phase<=5 else 0;reserved=48*MIB if phase else 0;alive=0<phase<9
        words(phase,used,committed,reserved,int(alive),int(bool(committed)),reserved,16,65536 if phase else 0,32*MIB if phase else 0,len(events))
        for e in events:words(*e)
        if phase in (2,4):return  # Actual allocation snapshots have no cache suffix.
        if phase<6:
            capacity=32*MIB if phase==0 else (MIB if total&0x80000000 or total<MIB else total)
            words(capacity,96,96,3,16,1,0,1,1,1,0)
        elif phase==6:
            words(0,16,16,1,16,1,0,0,0,1,2,1,0xb001,32,1,0xb002,48)
        else:
            words(0,0,0,0,0,0,1,0,0,0,3,1,0xb001,32,1,0xb002,48,1,0xb003,16)
    snapshot(0);events=[(1,0,48*MIB,0x2000,1,1),(2,0,32*MIB,0x1000,4,1)]
    for phase in range(1,6):snapshot(phase)
    events.append((3,0,32*MIB,0x4000,0,1));snapshot(6);snapshot(7);snapshot(8)
    events.append((4,0,0,0x8000,0,1));snapshot(9)
    for row in [(6,1,0xb001,32,0,0,0,64,96,3,16,1,0),(6,1,0xb002,48,0,0,0,16,64,2,16,1,1),(7,1,0xb003,16,0,0,0,0,16,1,0,0,2)]:callbacks.extend(struct.pack('<13I',*row))
    return bytes(out),bytes(callbacks)

def actual_physical_memory():
    class Memory(ctypes.Structure):
        _fields_=[('length',ctypes.c_uint32),('load',ctypes.c_uint32)]+[(name,ctypes.c_uint64) for name in ['physical','available','pagefile','availablePagefile','virtual','availableVirtual','extended']]
    value=Memory();value.length=ctypes.sizeof(value);method=ctypes.WinDLL('kernel32',use_last_error=True).GlobalMemoryStatusEx
    method.argtypes=[ctypes.POINTER(Memory)];method.restype=ctypes.c_int
    assert method(ctypes.byref(value)) and value.physical>0xffffffff
    return value.physical

def authenticate(run):
    previous_memory=authenticate_memory(run);previous_cache=authenticate_cache(run)
    im,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'whole-composed-map-services.local.txt',[
      ('whole actual setup',0x101e5170,0x101e5219),('whole actual reset',0x101e5150,0x101e516c),
      ('whole heap budget initializer including all alternate branches',0x101ca810,0x101ca9fa),
      ('whole minimum heap control initializer',0x10310700,0x10310727),('whole maximum heap control initializer',0x10310730,0x10310757),('whole dedicated heap control initializer',0x10310760,0x10310787),
      ('whole minimum heap control retirement',0x10318770,0x1031877a),('whole maximum heap control retirement',0x10318780,0x1031878a),('whole dedicated heap control retirement',0x10318790,0x1031879a),
      ('whole four-argument control constructor',0x1024fce0,0x1024fd4a)])
    assert im.string(im.word(0x1040ea10))=='VDataCache003' and im.word(0x1040ea14)==0x106941fc
    assert im.string(0x1036056c)=='-heapsize' and im.string(0x10360560)=='-minmemory'
    for p,s in [(0x10360984,'mem_min_heapsize'),(0x10360998,'48'),(0x103609ec,'mem_max_heapsize'),(0x10344560,'256'),(0x10360a4c,'mem_max_heapsize_dedicated'),(0x10360a68,'64')]:assert im.string(p)==s
    for at,target in [(0x101e5157,0x10258490),(0x10310716,0x1024fce0),(0x10310746,0x1024fce0),(0x10310776,0x1024fce0),(0x1024fd3e,0x1024f990),(0x10318775,0x1024f880),(0x10318785,0x1024f880),(0x10318795,0x1024f880)]:transfer(im,at,target)
    for function in (0x10310700,0x10310730,0x10310760):assert len(pointer_refs(im,function))==1
    imports=[imported_service(im,p) for p in [0x1031a4d0,0x1031a204,0x1031a1cc]]
    assert [(v['module'].lower(),v['symbol']) for v in imports]==[('tier0.dll','CommandLine'),('kernel32.dll','GetVersionExA'),('kernel32.dll','GlobalMemoryStatusEx')]
    tier=Image(GAME/'bin/tier0.dll');assert tier.word(0x1003a050)==0x1002f434 and tier.word(0x1002f434)==0x10001c90
    return dict(previous_memory=previous_memory,previous_cache=previous_cache,spans=spans,imports=imports,borrowed_interface=dict(binding_row='0x1040ea10',destination='0x106941fc',boundary='explicit host borrowing of actual normally initialized VDataCache003; not whole engine Connect'),budget_writer='0x101ca810',controls=['mem_min_heapsize=48','mem_max_heapsize=256','mem_max_heapsize_dedicated=64'])

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;previous=json.loads(PRIOR.read_text());protected=dict(previous['guarded_inputs']);protected[str(PRIOR)]=PIN
    for entry in previous['builds'].values():protected[entry['executable']]=entry['sha256']
    for path,digest in protected.items():assert sha(path)==digest,path
    assert (ROOT/'work/map_memory_setup_test_fixture.h').read_bytes()==fixture_source().encode()
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(module+'.py')).exists():visit(path.parent/(module+'.py'))
    for name in ['source_map_cache_setup_candidate.h','derive_map_memory_setup_fixture.py','map_memory_setup_test_fixture.h','probe_map_cache_setup.cpp','build_map_cache_setup.cmd','verify_map_cache_setup.py']:visit(ROOT/'work'/name)
    evidence=authenticate(run);inputs=run/'inputs';inputs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll','datacache.dll']:
        source=GAME/'bin'/name;target=inputs/name;shutil.copyfile(source,target);protected[str(source)]=sha(source);protected[str(target)]=sha(source)
    physical=actual_physical_memory();build=subprocess.run(['cmd','/c',str(ROOT/'work/build_map_cache_setup.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[];expected_info={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('map_cache_setup_'+arch+'.exe');executable_digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll'))
        builds[arch]=dict(executable=str(exe),sha256=executable_digest,warnings=0,direct_imports=dlls)
        for profile in PROFILES:
            # Independent prediction from actual authored launch parameters and
            # authenticated defaults, not original/native observed final state.
            total=(int(profile[4:])<<10)&0xffffffff if profile.startswith('heap') else 48*MIB if profile=='minimum' else min(max(0xffffffff//4,48*MIB),256*MIB)
            expected,callbacks=oracle(profile,total);expected_info[profile]=dict(total=total,states_bytes=len(expected),states_sha256=hashlib.sha256(expected).hexdigest(),callbacks_bytes=len(callbacks),callbacks_sha256=hashlib.sha256(callbacks).hexdigest())
            for repeat in range(2):
                output=run/f'{arch}-{profile}-{repeat}.bin';p=subprocess.run([str(exe),str(inputs) if arch=='x86' else '-',str(output),profile],cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000)
                (run/f'{arch}-{profile}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{profile}-{repeat}.stderr.local.txt').write_text(p.stderr)
                assert p.returncode==0,(arch,profile,repeat,p.returncode,p.stdout,p.stderr)
                report=json.loads(p.stdout);assert report==dict(passed=True,cache_evictions=3,os_calls=4,memory_snapshots=10,allocations=2,total=total),report
                for path,wanted in [(output,expected),(Path(str(output)+'.callbacks.bin'),callbacks)]:
                    actual=path.read_bytes()
                    if actual!=wanted:raise AssertionError((arch,profile,repeat,str(path),len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None)))
                raw=Path(str(output)+'.inputs.bin').read_bytes();words=struct.unpack('<'+'I'*(len(raw)//4),raw)
                assert words[:4]==(total,48,256,64)
                if profile=='default':
                    # GetVersionEx compatibility responses depend on executable
                    # manifests. Validate the actual modern-NT path and compare
                    # physical bytes with an independent live Python OS query.
                    assert len(words)==13 and words[4:7]==(2,1,1) and words[7]>=5 and words[8]>=2 and words[9:]==(2,1,physical&0xffffffff,physical>>32),words
                else:assert words==(total,48,256,64,0),words
                if arch=='x64':
                    ref=run/f'x86-{profile}-{repeat}.bin'
                    for suffix in ('','.callbacks.bin','.inputs.bin'):assert Path(str(output)+suffix).read_bytes()==Path(str(ref)+suffix).read_bytes(),(profile,suffix)
                runs.append(dict(architecture=arch,profile=profile,repeat=repeat,result=report,states_sha256=sha(output),callbacks_sha256=sha(str(output)+'.callbacks.bin'),inputs_sha256=sha(str(output)+'.inputs.bin')))
                print(f'PASS {arch} {profile} repeat{repeat}: whole setup/reset,real OS/cache callbacks,independent full streams',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_NATIVE64_MAP_MEMORY_CACHE_SETUP_RESET',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,evidence=evidence,expected=expected_info,independent_live_physical_bytes=physical,guarded_inputs=protected,editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['complete original101CA810 budget writer executes with real normally loaded tier0 CommandLine and actual authored argv;actual3global control constructors/owned defaults48/256/64/full88byte objects and captured real cleanup;default real OS version/memory exports observed/delegated without successful-result stubs;native independent typed selection for verified profiles','whole original101E5170 setup and101E5150 reset execute unchanged,actual global memory/control owner with realOSreservation/commit/decommit/release and actual normally initialized borrowed VDataCache003;native composition owns real native cache records and OS stack,not shadow records or counter-only callbacks','five launch profiles automatic/default>4GiB physical,minimum,-heapsize1,196608,2097152;actual-derived totals including signed setup1MiB clamp;20fresh original/native executions,1476whole state bytes/profile plus156callback bytes match independent Python predictions;actual OS input observations agree and total physical bytes independently queried inPython','two actual outer memory allocations32768/8192 zero full rounded extents,retain authored data;every committed byte checked at10snapshots and real VirtualQuery across entire reservation;four realOSoperations and fullrelease','three real occupied records and explicit held3;whole reset decommits memory BEFORE reason1 notifications for1/2,keepsheld3;lastpublicunlockconsumes3;callback handles alreadyinvalid butactualrecords/payloadsstilllive;exactrecordpool returns1/2/3observed after corresponding clients;repeatedreset/noextra retirement;allselected native storage balances and allpayloadguards/poison checked','original complete image outside independently checked memory/control/total/pending state unchanged;whole original controls independently predicted before/after cleanup;realCRTcleanup and cache/providerretirement;alloriginal/provider executablepages unchanged;fresh strict x86/x64zero warnings,PE32+/asInvoker/8MiB/directKERNEL32only,nativenooriginalinputs/imports/names;protected artifacts and543editorclosure unchanged'],
      limitations=['successful fresh setup/reset only;original allocation retry/fatal modes,tracking enabled,unsupported/oldOS/memory-query failure/physical<=4GiB policy,registered public control changes,reinitialization/concurrency and cache client veto/error policies unverified','native memory selection accepts authenticated typed control/option values;not full original command-line parser or console registry;original real parser/controls are used in reference;three constructed default controls are pre-registration with real pending chain','explicit host borrowing binds actual cache interface at justified engine binding destination;not complete engine Connect or whole server/map startup;cache has one authored occupied section,not actual loaded model clients or whole asset import','1476byte stream has10memory snapshots and8cache suffixes;native pointer layout and safe retired memory offsets are semantic observations,not original C++ABI;OS input version responses depend on manifests','actual total-memory writer and setup use verified;whole outer engine startup/shutdown including101CAC40 total reset not executed;actual edict backing publication/allocation/reset/free,ServerGameEnts/plugins/fullentitydestruction/world/editor/workflow remain incomplete;editor unchanged'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,runs=len(runs),guarded=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
