"""Bounded genuine original model-cache empty lifecycle, NOT native cache code.

Runs normally loaded private copies. All four hardware observations resume the
original instruction. No model records, fake sections, imports or ready flags.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-world-precache-audit/audit-h61_d9ie/results.json'
PIN='a5c944d357a9df7faf8c771ac51abb6ebea61e05ff6b2d695ca2951153a339e1'
EXPECTED=dict(cycles=2,sections_per_cycle=3,frames_per_section=6,nested_calls_per_cycle=12,exact_frees_per_cycle=21,original_code_intact=True,model_records=0)

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    # Independently specified normalized live/free frame partition. The genuine
    # constructor pushes ids0..5, Begin removes5 and nested Begin reuses it.
    out=bytearray()
    def put(*values):out.extend(struct.pack('<'+'I'*len(values),*values))
    for cycle in range(2):
        for phase,depth in enumerate((0,1,2,1,0)):
            put(cycle,phase,6,3)
            for section in range(3):
                put(0xffffffff,0xffffffff,0,0,16 if section==1 else 0)
                ids=list(range(4 if depth else 5,-1,-1));put(len(ids),*ids,int(depth!=0))
                if depth:put(depth,5)
        put(cycle,5,2,0,21)
    return bytes(out)

def authenticate(run):
    p,spans=verify_installed_ranges(GAME/'bin/datacache.dll',run/'cache-services.local.txt',[
      ('whole real data cache registration',0x10028880,0x10028895),
      ('whole data cache global initializer',0x10028860,0x10028876),
      ('whole registered data cache getter',0x100010f0,0x100010f6),
      ('whole data cache constructor',0x10004520,0x10004585),
      ('whole data cache Connect',0x10003d00,0x10003d68),
      ('whole data cache Disconnect',0x10003d70,0x10003d89),
      ('whole data cache Init',0x10010170,0x1001018b),
      ('whole data cache Shutdown',0x10003120,0x1000313a),
      ('whole section factory',0x10004c80,0x10004d4e),
      ('whole section constructor',0x10001a10,0x10001b36),
      ('whole section destructor',0x10001730,0x10001787),
      ('whole real section removal',0x10003140,0x100031ab),
      ('whole real section lookup',0x100031b0,0x100031d6),
      ('whole section limits setter',0x10001100,0x10001123),
      ('whole section options setter',0x10001130,0x1000113e),
      ('whole section options getter',0x10001140,0x10001147),
      ('whole real frame begin',0x10001f10,0x10001fb3),
      ('whole real frame end',0x10002080,0x1000215a),
      ('whole tagged free list push',0x10001010,0x1000106a),
      ('whole tagged free list destruction',0x100010b0,0x100010ee),
      ('whole tier interface connection',0x100167f0,0x10016939),
      ('whole tier interface disconnection',0x10016940,0x1001697d),
      ('whole model cache Disconnect',0x1000f690,0x1000f6f6)])
    for table,offset,target in [(0x1002a5bc,0,0x10003d00),(0x1002a5bc,4,0x10003d70),(0x1002a5bc,12,0x10010170),(0x1002a5bc,16,0x10003120),(0x1002a5bc,0x30,0x10004c80),(0x1002a5bc,0x34,0x10003140),(0x1002a5bc,0x38,0x100031b0),(0x1002a434,0x38,0x10001f10),(0x1002a434,0x44,0x10002080),(0x1002a434,0xc,0x10001130),(0x1002a434,0x78,0x10001140)]:assert p.word(table+offset)==target
    assert p.word(0x1003ca48)==0x1002a730 and p.string(0x1002a730)=='VDataCache003' and p.word(0x1003ca4c)==0x1003ff64
    assert p.string(p.word(0x1003c970))=='VMaterialSystem080' and p.word(0x1003c974)==0x1003fee8
    assert p.string(0x1002b080)=='VPhysicsSurfaceProps001'
    assert [p.string(a) for a in (0x1002aa34,0x1002aa28,0x1002aa1c)]==['ModelData','ModelMesh','AnimBlock']
    for table,name in [(0x1002a5bc,'.?AVCDataCache@@'),(0x1002a434,'.?AVCDataCacheSection@@')]:assert p.string(p.word(p.word(table-4)+12)+8)==name
    imports=[imported_service(p,a) for a in (0x1002a114,0x1002a11c,0x1002a124,0x1002a118,0x1002a130)]
    assert [v['symbol'] for v in imports]==['?g_nThreadID@@3V?$CThreadLocalInt@H@GenericThreadLocals@@A','?Get@CThreadLocalBase@GenericThreadLocals@@QBEPAXXZ','ThreadInterlockedAssignIf64','ThreadSleep','?Lock@CThreadFastMutex@@ACEXII@Z']
    return dict(spans=spans,imports=imports)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;protected=dict(json.loads(PRIOR.read_text())['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    for name in ('probe_model_cache_empty_lifecycle_reference.cpp','build_model_cache_empty_lifecycle_reference.cmd','verify_model_cache_empty_lifecycle_reference.py','private_x86_boundary_observer_fixture.h'):
        p=ROOT/'work'/name;protected[str(p)]=sha(p)
    evidence=authenticate(run)
    providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','datacache.dll'):
        source=GAME/'bin'/name;shutil.copyfile(source,providers/name);protected[str(source)]=sha(source);protected[str(providers/name)]=sha(source)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_model_cache_empty_lifecycle_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr)
    log=(run/'build.log').read_text() if (run/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log,build.stdout,build.stderr)
    assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'model_cache_empty_lifecycle_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
    (run/'imports.local.txt').write_text(imports);dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    expected=oracle();(run/'expected.bin').write_bytes(expected);runs=[]
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(providers),str(wire)],cwd=run,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        assert json.loads(p.stdout)==EXPECTED,p.stdout
        actual=wire.read_bytes();assert actual==expected,(len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None),str(run))
        queries=Path(str(wire)+'.queries.local.txt').read_text();rows=[line.rsplit(None,3) for line in queries.splitlines()]
        assert all(len(row)==4 for row in rows)
        for name in ('VMaterialSystem080','VPhysicsSurfaceProps001'):assert any(row==[name,'-1','1','1'] for row in rows)
        assert any(row[0]=='VDataCache003' and row[1]=='0' and row[2]=='0' for row in rows)
        runs.append(dict(repeat=repeat,result=EXPECTED,wire_sha256=sha(wire),query_count=len(rows),query_log_sha256=sha(str(wire)+'.queries.local.txt')))
        print(f'PASS original empty-cache repeat{repeat}:2cycles,3sections,18frames,12nested calls/cycle,21exact frees/cycle',flush=True)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    changed=[path for path,digest in protected.items() if sha(path)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_EMPTY_MODEL_CACHE_LIFECYCLE_NATIVE_SERVICE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=digest,warnings=0,direct_imports=dlls,guarded_inputs=protected,runs=runs,static_evidence=evidence,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['normal private copied tier0/vstdlib/datacache load and registered real factory acquisition, unmodified original executable pages','actual console Connect, backing DataCache Connect/Init and MDLCache Connect/Init; every supplied result delegated to real provider factories','two genuine section creation/retirement cycles with distinct ModelData/ModelMesh/AnimBlock owners and authentic callback/backing identities','real six-node tagged free lists, thread-local active record, nested depths0/1/2/1/0, all32slots and total identity partition checked','hardware observations resume real instructions:all three section receivers in order for nested +74/+78; no interception success replacement','eighteen exact frame owners and three exact section owners freed once/cycle by original Shutdown; no stale-pointer dereference; section lookups and model pointers retired','actual model/data Shutdown and Disconnect, acquired global reset, normally unloaded copied modules; absent-material connected bit retained as original behavior'],
      limitations=['original x86 reference only, not independent native64 cache implementation or editor integration','single main-thread slot; empty sections with no resource/model records. No deferred record unlock, allocation failure, resource capacity/eviction, worker concurrency, arbitrary model/mesh/animation loading or rendering claim','material and physics providers genuinely unavailable in selected private provider chain; actual factories return NULL. Full application material callbacks and physics access remain unverified','installed MDLCache Disconnect leaves connected bit set when no material service exists; a second Connect after Disconnect was not attempted or claimed','normal provider CRT/heap ownership, not guarded host replacement allocator; checked exact selected owner frees and executable integrity do not establish a whole-process heap balance','full started-system rules callbacks and original world/server initialization order remain pending'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
