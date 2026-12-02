"""Whole original global CGameServer lifetime; native owner/map edicts pending."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import pointer_refs,transfer
from audit_standard_entity_creation_dependencies import initial_image_word
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
PRIOR=TEST/'20261202-network-pool2/verify-qavabndl/results.json'
PIN='2a651fd81c8988b1c13c7a930b0784d060917f0877a45afe68aefa3de7123902'
WINDOW=0x14284

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def server_oracle():
    # Independent constructor prediction from complete authenticated bodies.
    # Fresh static/BSS global only; unknown/padding bytes are zero because the
    # actual PE loader zero fills them, not because a fake initializer does.
    built=bytearray(WINDOW)
    for offset,value in [(0,0x10348664),(8,0xffffffff),(0xdc,0xffffffff),
      (0x10c,0x3cf5c28f),(0x110,0x3f800000),(0x12c,1),(0x130,1024),(0x13c,1),
      (0x178,0xbf800000),(0x17c,0xbf800000),(0x1ac,0xbf800000),
      (0x1b0,3),(0x1c0,3),(0x24c,0xffffffff)]:struct.pack_into('<I',built,offset,value)
    for offset in (0xe4,0x14c,0x254):struct.pack_into('<H',built,offset,256)
    retired=bytearray(built)
    for offset,value in [(0,0x103234b0),(0x12c,0),(0x130,0),(0x13c,0)]:struct.pack_into('<I',retired,offset,value)
    client=bytes(((i*29+11)^(i>>4))&255 for i in range(0x5000))
    out=bytearray()
    for phase,state in enumerate((bytes(WINDOW),built,built,retired)):
        out+=struct.pack('<2I',phase,WINDOW)+state
        out+=struct.pack('<4I',int(phase>0),int(phase==3),int(phase>0),int(phase in (1,2)))
        if phase:out+=(b'\xa5'*0x5000 if phase==1 else client if phase==2 else b'\xdd'*0x5000)
    return bytes(out)

def authenticate(run):
    im,spans=verify_installed_ranges(ENGINE,run/'whole-game-server-global.local.txt',[
      ('complete actual global initializer',0x1030b400,0x1030b416),
      ('complete registered global cleanup',0x10316a00,0x10316a0a),
      ('complete derived constructor',0x1011f930,0x1011fa03),
      ('complete derived destructor',0x1011fa80,0x1011fae2),
      ('complete base constructor',0x10130f60,0x10131176),
      ('complete base destructor',0x10131180,0x1013121d),
      ('complete empty container construction',0x1025b820,0x1025b83d),
      ('complete compact memory construction',0x10258e10,0x10258e20),
      ('complete address IP setter',0x1025ca50,0x1025ca5f),
      ('complete address port setter',0x1025ca80,0x1025ca91),
      ('complete address type setter',0x1025c920,0x1025c92c),
      ('complete two-word entry construction',0x101b1b50,0x101b1b60),
      ('complete buffer purge destructor',0x10002120,0x10002181),
      ('complete real max-client getter',0x1012dbe0,0x1012dbe7),
      ('complete real clock getter',0x1012d870,0x1012d87b)])
    assert pointer_refs(im,0x1030b400)==[0x1031b188] and im.word(0x1031b188)==0x1030b400
    assert im.word(0x1030b401)==im.word(0x10316a01)==0x1060d4e8
    assert im.word(0x1030b40b)==0x10316a00
    for at,target in [(0x1030b405,0x1011f930),(0x1030b40f,0x102de494),(0x10316a05,0x1011fa80),
      (0x1011f935,0x10130f60),(0x1011f966,0x1025b820),
      (0x1011f98a,0x101b1b50),(0x1011f9a2,0x101b1b50),(0x1011f9ba,0x101b1b50),(0x1011f9d2,0x101b1b50),
      (0x1011fad5,0x10002120),(0x1011fadd,0x10131180),
      (0x10130f78,0x1025b820),(0x1013100e,0x10258e10),
      (0x10131038,0x1025ca50),(0x10131044,0x1025ca80),(0x10131051,0x1025c920),
      (0x10131064,0x1025ca50),(0x10131070,0x1025ca80),(0x1013107d,0x1025c920),
      (0x10131190,0x10002120),(0x101311cb,0x10002120),(0x101311d6,0x10002120),(0x101311e1,0x10002120)]:transfer(im,at,target)
    for table,name in [(0x10348664,'.?AVCGameServer@@'),(0x1034c104,'.?AVCBaseServer@@'),(0x103234b0,'.?AVIConnectionlessPacketHandler@@')]:
        assert im.string(im.word(im.word(table-4)+12)+8)==name
    assert [im.word(p) for p in (0x1031e4ec,0x1031bdec,0x1031d03c)]==[0x3cf5c28f,0x3f800000,0xbf800000]
    # Both endpoints plus the actual raw/virtual section limits authenticate
    # one contiguous virtual zero-fill window, not an arbitrary heap object.
    initial=[initial_image_word(im,p) for p in (0x1060d4e8,0x1060d4e8+WINDOW-4)]
    assert all(row==dict(value='0x0',origin='PE virtual zero fill, not initialized runtime state') for row in initial)
    allocator=imported_service(im,0x1031a4e8);assert allocator['module']=='tier0.dll' and 'g_pMemAlloc' in allocator['symbol']
    return dict(spans=spans,initializer_table_slot='0x1031b188',allocator=allocator,initial_window=initial,window_bytes=WINDOW,window_is_sizeof=False)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    for item in prior['builds'].values():assert sha(item['executable'])==item['sha256'];protected[item['executable']]=item['sha256']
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
    for name in ('probe_game_server_global_reference.cpp','build_game_server_global_reference.cmd','verify_game_server_global_reference.py'):visit(ROOT/'work'/name)
    evidence=authenticate(run);inputs=run/'inputs';inputs.mkdir();engine=inputs/'engine.dll';shutil.copyfile(ENGINE,engine);protected[str(engine)]=sha(ENGINE)
    expected=server_oracle();(run/'independent-expected.bin').write_bytes(expected)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_game_server_global_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text() if (run/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'game_server_global_reference_x86.exe';executable_digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    runs=[]
    for repeat in range(2):
        wire=run/f'server-{repeat}.bin';p=subprocess.run([str(exe),str(engine),str(wire)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        report=json.loads(p.stdout);assert report==dict(passed=True,snapshots=4,observed_server_bytes=WINDOW,owned_buffer_bytes=0x5000,allocations=1,frees=1,exit_registrations=1,max_clients=0,clock_bits=0),report
        actual=wire.read_bytes()
        if actual!=expected:raise AssertionError(('independent server-state mismatch',len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None)))
        runs.append(dict(repeat=repeat,result=report,bytes=len(actual),sha256=sha(wire)));print(f'PASS original global server repeat{repeat}: complete constructor/cleanup,4independent snapshots,real storage balance',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    assert sha(exe)==executable_digest
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_GLOBAL_GAME_SERVER_LIFETIME_NATIVE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['actual global initializer,whole CGameServer/CBaseServer construction and actual registered cleanup/base destruction execute intact,all active leaf callees authenticated','fresh global observed82564byte window independently predicted in full,including retained zero-filled bytes,all4entry arrays,address/default fields and2actual buffer aliases;not a sizeof claim','actual5000hex owned buffer allocation,whole initial payload preserved,authored client payload and exact once retirement under real base destructor;CRT separate before/after;all guards and retained retirement poison intact','sole declared capture is actual exit-registration request;captured callback executes,no constructor/destructor method returns fabricated','actual max-client and tick-clock getters return0/+0 from genuinely constructed state;map entity record counts/pointers remain genuinely absent','every image byte outside selected state window unchanged after construction/client bytes/destruction;entire post-CRT image also checked with its accepted runtime expectation plus independently checked final server window;executable sections unchanged','fresh strict x86 build zero warnings,PE32/asInvoker/8MiB/directKERNEL32only,two complete independent runs;original files/accepted artifacts/editor dependencies unchanged'],
      limitations=['native64 CGameServer owner not implemented or verified;this x86 reference test is a prerequisite,not native/editor runtime','fresh global static zero-fill constructor/retirement only,no full map/server startup;constructor itself does not create edict storage;later map allocation/reset/free and real ServerGameEnts/plugins remain unclosed','only tested active fresh cleanup branches;nonempty other containers,live clients/edict backing,optional derived cleanup pointer,constructor allocation failure/restart/threads/general shutdown unverified','guarded host allocator is explicit genuine backed service;exit registration captured instead of original atexit-list implementation;no DllMain or original SFM process/GUI interaction','state window chosen through known final field and alignment is not independently proved whole object extent;original x86 logical field data/address identity not native C++ABI','complete entity/resource Spawn/destruction,world/editor/workflow compatibility remain incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=executable_digest,guarded=len(protected),native_runtime='NOT IMPLEMENTED'),indent=2))

if __name__=='__main__':main(sys.argv[1])
