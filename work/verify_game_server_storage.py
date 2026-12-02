"""Actual server/precache ownership versus typed native storage; map audit."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from derive_game_server_storage_fixture import fixture_source
from verify_game_server_global_reference import authenticate as authenticate_server,server_oracle,WINDOW
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
PRIOR=TEST/'20261202-map-cache-composed2/verify-_2ws0vqg/results.json'
PIN='ab0992573a7793bf39ff29ebeefef6a35ecd73af31d189a6d967a067e99a4fa0'
COUNTS=[1024,512,8192,512];KINDS=[1,3,2,4];OFFSETS=[0x26c,0x226c,0x326c,0x1326c]
REPORT=dict(passed=True,states=7,precache_entries=10240,populated_endpoints=8,owned_bytes=20480,borrowed_resources=4,allocations=1,frees=1)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def oracle():
    semantic=bytearray();original=bytearray();entries=[[(0,0)]*n for n in COUNTS]
    # Accepted independent full constructor expectation; native implementation
    # has no native offset blob. Only original observation has this wire layout.
    baseline=server_oracle();built=baseline[WINDOW+24+8:WINDOW+24+8+WINDOW]
    assert struct.unpack_from('<I',built,0)[0]==0x10348664
    client=bytes(((i*29+11)^(i>>4))&255 for i in range(20480))
    for phase in range(7):
        if phase==2:
            for g,n in enumerate(COUNTS):
                for i in (0,n-1):entries[g][i]=(KINDS[g]+24,g+1)
        if phase==3:
            for g in range(4):entries[g][0]=(KINDS[g]+24,0)
        if phase==5:
            for g in range(4):entries[g][0]=(KINDS[(g+1)%4]+8,(g+1)%4+1)
        state=bytearray(WINDOW) if phase==0 else bytearray(built)
        if phase==6:
            for offset,value in [(0,0x103234b0),(0x12c,0),(0x130,0),(0x13c,0)]:struct.pack_into('<I',state,offset,value)
        if phase:
            for group,offset in zip(entries,OFFSETS):
                for i,(flags,identity) in enumerate(group):
                    # Raw original pointers cannot be predicted across processes;
                    # the original complete-state test stream normalizes these
                    # actual borrowed identities explicitly before comparison.
                    struct.pack_into('<2I',state,offset+8*i,flags,identity)
        owned=b'' if phase==0 else b'\xa5'*20480 if phase==1 else b'\xdd'*20480 if phase==6 else client
        alive=int(phase in range(1,6));allocated=int(phase!=0);freed=int(phase==6)
        semantic+=struct.pack('<9I',phase,0 if not phase else 2 if phase==6 else 1,1024 if alive else 0,0,alive,alive,allocated,freed,alive)
        for group,n in zip(entries,COUNTS):
            semantic+=struct.pack('<I',n if phase else 0)
            if phase:
                for flags,identity in group:semantic+=struct.pack('<3I',flags,identity,flags>>3)
        semantic+=owned
        original+=struct.pack('<2I',phase,WINDOW)+state+struct.pack('<4I',allocated,freed,allocated,alive)+owned
    return bytes(semantic),bytes(original)

def normalize_original(raw,semantic):
    # Native pointers are observed as semantic borrowed IDs; the full original
    # raw state stream uses actual process addresses. Validate every pointer
    # against one stable bijection inferred from real paired semantic records,
    # and keep every other byte unchanged for independent full-state equality.
    result=bytearray(raw);raw_at=semantic_at=0;pointer_to_id={}
    for phase in range(7):
        assert struct.unpack_from('<2I',raw,raw_at)==(phase,WINDOW)
        assert struct.unpack_from('<I',semantic,semantic_at)[0]==phase
        state_at=raw_at+8;semantic_at+=36
        for g,n in enumerate(COUNTS):
            assert struct.unpack_from('<I',semantic,semantic_at)[0]==(n if phase else 0);semantic_at+=4
            if phase:
                for i in range(n):
                    flags,identity,use=struct.unpack_from('<3I',semantic,semantic_at);semantic_at+=12
                    actual_flags,pointer=struct.unpack_from('<2I',raw,state_at+OFFSETS[g]+8*i)
                    assert actual_flags==flags and use==flags>>3
                    if pointer:
                        assert identity in range(1,5)
                        if pointer not in pointer_to_id:pointer_to_id[pointer]=identity
                        assert pointer_to_id[pointer]==identity
                    else:assert identity==0
                    struct.pack_into('<I',result,state_at+OFFSETS[g]+8*i+4,identity)
        payload=20480 if phase else 0;semantic_at+=payload;raw_at+=8+WINDOW+16+payload
    assert raw_at==len(raw) and semantic_at==len(semantic) and sorted(pointer_to_id.values())==[1,2,3,4]
    return bytes(result)

def authenticate(run):
    prior=authenticate_server(run)
    im,spans=verify_installed_ranges(ENGINE,run/'whole-server-entry-services.local.txt',[
      ('whole borrowed entry fetch/use increment',0x101b1a90,0x101b1aac),('whole kind1 binding',0x101b1ab0,0x101b1ad0),('whole kind3 binding',0x101b1ad0,0x101b1af0),('whole kind2 binding',0x101b1af0,0x101b1b10),('whole kind4 binding',0x101b1b10,0x101b1b30),('whole use count getter',0x101b1b40,0x101b1b46)])
    _,map_spans=verify_installed_ranges(ENGINE,run/'whole-map-start-dependencies.local.txt', [('whole server map-start dependency boundary,not executed',0x1011ee10,0x1011f771),('whole map-name prerequisite,original C++ name unverified,not executed',0x1011cf50,0x1011d1af)])
    # Constructor group extents and 8-byte original elements, not inferred sizeof.
    for pointer,count_pointer,offset,count in zip([0x1011f97f,0x1011f997,0x1011f9af,0x1011f9c7],[0x1011f984,0x1011f99c,0x1011f9b4,0x1011f9cc],OFFSETS,COUNTS):assert im.word(pointer)==offset and im.word(count_pointer)==count-1
    for at,target in [(0x1011f0eb,0x101e52a0),(0x1011f0f5,0x101b1650),(0x1011f10f,0x101e52a0),(0x1011ee92,0x1011cf50)]:transfer(im,at,target)
    instructions=map_spans[0]['instructions'];calls=[row for row in instructions if re.search(r'\bcall\s',row['instruction'])]
    before=[row for row in calls if row['address']<0x1011f0eb]
    assert im.string(im.word(0x1040eaa0))=='NetworkSystemVersion001' and im.word(0x1040eaa4)==0x106941c4
    assert im.string(im.word(0x1040ea18))=='MDLCache004' and im.word(0x1040ea1c)==0x10694200
    # Retain the complete decoded call inventory without treating static code
    # presence or the already-proven allocator as executed whole map startup.
    audit=dict(method='0x1011ee10..0x1011f770',executed=False,calls=calls,calls_before_first_record_allocation=len(before),borrowed_network=dict(interface='NetworkSystemVersion001',destination='0x106941c4',binding_row='0x1040eaa0'),borrowed_model_cache=dict(interface='MDLCache004',destination='0x10694200',binding_row='0x1040ea18'),game_dll='0x10643f20',first_map_name_dependency=dict(method='0x1011cf50..0x1011d1ae',cpp_name='UNVERIFIED',observed='conditional owner at server+1427c and max-client getter; active branch constructs an owner and parses files through game-DLL services,not merely an empty clear'),record_allocations=['0x1011f0eb','0x1011f10f'],note='earlier client controls,map-name/config,string tables,network/model-cache/game services are unclosed;never jump into mid-method or stub them to success')
    (run/'map-start-audit.local.json').write_text(json.dumps(audit,indent=2)+'\n')
    return dict(original_server=prior,entry_spans=spans,map_start_spans=map_spans,map_start_audit=audit)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;previous=json.loads(PRIOR.read_text());protected=dict(previous['guarded_inputs']);protected[str(PRIOR)]=PIN
    for entry in previous['builds'].values():protected[entry['executable']]=entry['sha256']
    for path,digest in protected.items():assert sha(path)==digest,path
    assert (ROOT/'work/game_server_storage_reference_fixture.h').read_bytes()==fixture_source().encode()
    def visit(path):
        path=Path(path).resolve();key=str(path)
        if key in protected:return
        protected[key]=sha(path)
        if path.suffix in ('.cpp','.h'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(module+'.py')).exists():visit(path.parent/(module+'.py'))
    for name in ['source_game_server_storage_candidate.h','derive_game_server_storage_fixture.py','game_server_storage_reference_fixture.h','probe_game_server_storage.cpp','build_game_server_storage.cmd','verify_game_server_storage.py']:visit(ROOT/'work'/name)
    evidence=authenticate(run);inputs=run/'inputs';inputs.mkdir();engine=inputs/'engine.dll';shutil.copyfile(ENGINE,engine);protected[str(engine)]=sha(ENGINE)
    semantic_expected,original_expected=oracle();(run/'expected-semantic.bin').write_bytes(semantic_expected);(run/'expected-original.bin').write_bytes(original_expected)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_game_server_storage.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('game_server_storage_'+arch+'.exe');executable_digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=executable_digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(engine) if arch=='x86' else '-',str(wire)],cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==REPORT,p.stdout;actual=wire.read_bytes()
            if actual!=semantic_expected:raise AssertionError((arch,repeat,'semantic mismatch',len(actual),len(semantic_expected),next((i for i,(a,b) in enumerate(zip(actual,semantic_expected)) if a!=b),None)))
            if arch=='x86':
                raw=Path(str(wire)+'.original.bin').read_bytes();normalized=normalize_original(raw,actual);(run/f'original-normalized-{repeat}.bin').write_bytes(normalized)
                if normalized!=original_expected:raise AssertionError(('full original-state mismatch',len(normalized),len(original_expected),next((i for i,(a,b) in enumerate(zip(normalized,original_expected)) if a!=b),None)))
            else:assert actual==(run/f'x86-{repeat}.bin').read_bytes()
            runs.append(dict(architecture=arch,repeat=repeat,result=REPORT,semantic_bytes=len(actual),semantic_sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}: real server backing,10240entries,borrowed-pointer use/binding,7states and balanced ownership',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_SERVER_STORAGE_AND_PRECACHE_ENTRY_LIFETIME',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(semantic_bytes=len(semantic_expected),semantic_sha256=hashlib.sha256(semantic_expected).hexdigest(),original_bytes=len(original_expected),original_sha256=hashlib.sha256(original_expected).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole genuine original global CGameServer/CBaseServer constructors and actual registered cleanup execute;owned20480byte backing/twoaliases/capacity1024/livecount0 retain client bytes and retire exact allocation once;native typed member service owns real fullwidth allocation and arrays,no originaloffsetblob','all10240entry fields initialize genuinely;fouroriginalcontainedgroups1024/512/8192/512;real original entry setters/fetch/use getters onfirst/last ofeachgroup with real borrowed resource storage;kindchanges/non-nullreset/nullretention/countincrement/pointeridentity matchindependentnative logic','7semanticstates match whole native/original/Python wire;all original82564byte observation window at7states independently predicted after stablebijectionnormalization of actualborrowedpointers;every otherbyte exactincluding inactivefields/padding;not sizeof orwhole nativeCGameServer claim','serverretirement leaves actualborrowedresources alive and preserves inlineentries;callerthenretiresownresources;nativeowner/record/payload/contextfullwidthabove4GiB,allguardedstorage/retiredpoisonbalanced;original completeimageoutsidewindow/codeunchanged andCRTbalanced','fresh strict originalx86/native64buildszero warnings,PE32+/8MiB/asInvoker/directKERNEL32only,tworunseach,nativenooriginalinputs/imports/names;previousacceptedartifacts/543editorclosureunchanged','whole actualmap-start1011EE10..1011F770authenticated andcompletecallinventorysaved;recordbackingallocations identifiedat1011F0EB/1011F10F,earliermap-name/config/client/network/model-cache/gamedllservicesexplicitlyunclosed;whole1011CF50map-nameprerequisiteauthenticated,originalnameunverified;no partial execution/stubs or manuallyinstallededicts'],
      limitations=['native class is actual storage/precache member prerequisite,not complete CGameServer/CBaseServer or server/map startup;remaining native scalar/container/network/entity owners and service composition pending;do not substitute it as a complete server','opaque1024*20backing has no liveentries in freshprofile;entry type/growth/use/othernonemptybasecontainers/optionalderivedcleanupowner unverified;borrowedprecachepayload behavior covers primitive storage,not real model/sound/stringtable loading','original complete-state82564byte window is not provedsizeof and not an authoritative native paddedblob;native layout/pointerwidth different;test-side semantic adapter only','owner successful serialized fresh lifetime;allocationfailure/threads/reentrancy/restart/counterwrap/actualresourceclient failures remain outside pairedruntimeprofile','static mapcallinventory is not runtime startup;actualedictpublication/counts/freeflags/ServerGameEnts/plugin/client/time/allocation/reset/free/fullentitydestruction/world/editor/workflow remainincomplete;no originalSFM applicationinteraction ororiginalwrites;editor unchanged'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
