"""Genuine mixed root startup/dispatcher with real private MDLCache sections."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-native-cache-resource-attempt1/verify-34a0vqc4/results.json'
PIN='8ca968c27b639c298cfa577a00fd461c330488364c2bc53e4b695725d21cd03a'
EXPECTED=dict(states=14,systems=4,callbacks=15,trace_events=111,actual_cache=True,balanced_server_storage=True)
MARKER=0xa5a5a5a5

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    result=bytearray();trace=[];depths=[0]*3;tags=[6]*3;primary=[MARKER]*4;frames=[MARKER]*4;count=per_count=0;started=0;ordinary=1;deferred=2
    stages=[1,1,0,0];nexts=[0,0,0,0]
    def put(*values):result.extend(struct.pack('<'+'I'*len(values),*values))
    def begin():
        for i in range(3):trace.append([0,i+1,*depths]);depths[i]+=1
    def end():
        for i in range(3):
            trace.append([1,i+1,*depths]);depths[i]-=1
            if not depths[i]:tags[i]+=1
    def callback(kind,identity):begin();trace.append([kind,identity,*depths]);end()
    def dispatch():
        for identity in primary[:count]:callback(3,identity)
    def snapshot(phase):
        put(phase,started,ordinary,deferred,count,*primary,per_count,*frames)
        for i in range(4):put(stages[i],nexts[i],i+1 if stages[i] else 0)
        for i in range(3):put(depths[i],(tags[i]<<16)|(5 if depths[i] else 6))
        put(len(trace))
        for row in trace:put(*row)
    def remove(values,used,identity):
        at=values.index(identity,0,used)
        for i in range(at,used-1):values[i]=values[i+1]
        return used-1
    snapshot(0)
    primary[:2]=[1,2];frames[0]=2;count=2;per_count=1;started=1;ordinary=0
    callback(2,1);callback(2,2);snapshot(1)
    dispatch();snapshot(2)
    primary[2:]=[3,4];frames[1]=3;count=4;per_count=2;stages[2:]=[1,1];nexts[2:]=[MARKER,MARKER];snapshot(3)
    dispatch();snapshot(4);begin();snapshot(5);dispatch();snapshot(6);end();snapshot(7)
    count=remove(primary,count,2);per_count=remove(frames,per_count,2);stages[1]=2;snapshot(8)
    dispatch();snapshot(9)
    count=remove(primary,count,1);stages[0]=2;snapshot(10)
    count=remove(primary,count,4);stages[3]=2;snapshot(11)
    count=remove(primary,count,3);per_count=remove(frames,per_count,3);stages[2]=2;snapshot(12)
    dispatch();snapshot(13);assert len(trace)==111 and tags==[18]*3
    return bytes(result)

def authenticate(run):
    p,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'dispatcher-services.local.txt',[
      ('whole ordinary root constructor',0x10163930,0x10163971),('whole per-frame root constructor',0x101639f0,0x10163a31),
      ('whole ordinary root destructor',0x101635f0,0x1016363f),('whole per-frame root destructor',0x10163640,0x101636d2),
      ('whole real active registration',0x101636e0,0x101637cf),('whole nonempty startup',0x101637d0,0x10163927),
      ('whole cached-count ordinary callback dispatcher',0x10163360,0x101633d4),('whole real pre-entity callback adapter',0x1039f6c0,0x1039f6c5),
      ('whole installed actual bool initializer',0x102468e0,0x102468e3),('whole installed actual empty callback',0x1002ac90,0x1002ac91),
      ('whole CGlobalState initializer',0x1041da60,0x1041dabd),('whole CGlobalState cleanup',0x104341d0,0x104341ee),
      ('whole primary collection initializer',0x1041dc50,0x1041dc80),('whole frame collection initializer',0x1041dc80,0x1041dcb0),
      ('whole actual stable membership removal',0x1013d120,0x1013d182),('whole actual RTTI cast',0x103eb9c7,0x103ebb07)])
    for table,classname in [(0x1049c31c,'.?AVCGlobalState@@'),(0x1049cbec,'.?AVCAutoGameSystem@@'),(0x1049cc34,'.?AVCAutoGameSystemPerFrame@@')]:
        assert p.word(table+4)==0x102468e0 and p.word(table+0x10)==0x1002ac90
        assert p.string(p.word(p.word(table-4)+12)+8)==classname
    assert p.string(0x1049c290)=='CGlobalState'
    d,cache_spans=verify_installed_ranges(GAME/'bin/datacache.dll',run/'cache-forwarding.local.txt',[
      ('whole real three-section begin',0x10005b00,0x10005b22),('whole real three-section end',0x10005b30,0x10005b52),('whole installed cache C4/C8',0x1001b530,0x1001b531)])
    assert all(d.word(0x1002acbc+o)==0x1001b530 for o in (0xc4,0xc8))
    return dict(server_spans=spans,cache_spans=cache_spans)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;protected=dict(json.loads(PRIOR.read_text())['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,wanted in protected.items():assert sha(path)==wanted,path
    for name in ('probe_game_system_cache_dispatch_reference.cpp','build_game_system_cache_dispatch_reference.cmd','verify_game_system_cache_dispatch_reference.py','native_private_world_image_fixture.h'):
        path=ROOT/'work'/name;protected[str(path)]=sha(path)
    evidence=authenticate(run);providers=run/'providers';providers.mkdir();inputs=run/'inputs';inputs.mkdir()
    for name in ('tier0.dll','vstdlib.dll','datacache.dll'):
        source=GAME/'bin'/name;shutil.copyfile(source,providers/name);protected[str(source)]=sha(source);protected[str(providers/name)]=sha(source)
    server=inputs/'server.dll';shutil.copyfile(GAME/'tf/bin/server.dll',server);protected[str(server)]=sha(server)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_game_system_cache_dispatch_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text() if (run/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'game_system_cache_dispatch_reference_x86.exe';executable_digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'imports.local.txt').write_text(imports);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    expected=oracle();(run/'expected.bin').write_bytes(expected);runs=[]
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(server),str(providers),str(wire)],cwd=run,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run));assert json.loads(p.stdout)==EXPECTED
        actual=wire.read_bytes();assert actual==expected,(len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None),str(run));runs.append(dict(repeat=repeat,result=EXPECTED,wire_sha256=sha(wire)));print(f'PASS genuine mixed system/cache dispatch repeat{repeat}:14states,15callbacks,111resumed real method entries',flush=True)
    for path,wanted in protected.items():assert sha(path)==wanted,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    assert sha(exe)==executable_digest
    result=dict(status='VERIFIED_ORIGINAL_MIXED_SYSTEM_DISPATCH_WITH_GENUINE_CACHE_NATIVE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls,guarded_inputs=protected,runs=runs,static_evidence=evidence,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['actual CGlobalState initializer and generic ordinary/per-frame constructors,real deferred startup then real immediate registration;primary collection both kinds,secondary per-frame only','actual normally initialized private MDLCache004 with3genuine owned empty sections,real cache74/78 wrappers and section38/44,actual C4/C8 RET bodies','actual startup flag set only by original nonempty startup;genuine bool virtual4 leaf and real pre-entity callback adapter/virtual10 execute with all3cache frames held','independent14state oracle checks all retained vector slots,root next/name/stage,retained deferred pointer,3frame depths/tag states and111cumulative actual entry observations','nested dispatcher within an outer cache frame preserves outer holds;actual stable removal/destructors and CGlobalState cleanup retire roots before cache/collection/provider shutdown','all guarded server vector/storage allocations balanced and neighbor/retired guards checked;private original code intact,server image explicitly retired'],
      limitations=['reference only;not native dispatcher or full final rules/world startup integration','actual root callback targets are installed booltrue/RET for CGlobalState and generic auto systems;not arbitrary callbacks or whole CGlobalState save/restore behavior','server test image has declared guarded allocation service and captured atexit registrations executed manually;normal DLL providers use their real CRT/heap;no whole-process heap balance claim','all model sections empty,one main thread,no model assets/material callbacks,system callbacks do not mutate membership,second startup forbidden/unexecuted','exact live SFM startup order and full model-specific native clients/final rules remain unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
