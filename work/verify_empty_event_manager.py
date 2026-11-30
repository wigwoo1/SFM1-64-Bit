"""Whole genuine event singleton initializer/reset/registered cleanup, empty domain."""
import argparse,json,re,struct,subprocess,tempfile
from pathlib import Path
from audit_rules_listener_lifetime import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-rules-listener/audit-vp4cx93l/results.json'
PIN='7d05137364ed65c2bff7dcbd12e24de6ceb10b5d091362f387197b7ff51d9c80'
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
def closure():
    out={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in out:return
        out[n]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for p in ('verify_empty_event_manager.py','probe_empty_event_manager.cpp','build_empty_event_manager.cmd'):visit(ROOT/p)
    return out
def expected():
    records=b''
    for step in range(5):
        state=bytearray(0xa8)
        for offset,value in {0:2 if step==4 else 1,0x3c:0xffff,0x40:0xffffffff,0x44:0xe100,0x58:8,0x78:0xe200,0x88:0xffffffff,0x90:0xffffffff,0x94:0xffffffff,0xa4:1}.items():struct.pack_into('<I',state,offset,value)
        records+=struct.pack('<I',step)+state
    return records
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for p,h in prior['source_sha256'].items():guards[str(ROOT/p)]=h
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(ENGINE,run/'reference.local.txt',[
        ('whole registered singleton initializer',0x1030d430,0x1030d446),('whole event manager constructor',0x10175420,0x101754bf),
        ('whole empty reset body',0x10175030,0x10175180),('whole registered singleton destructor',0x10317540,0x1031759b),
        ('whole symbol constructor',0x10259e70,0x10259edb),('symbol clear',0x10259d00,0x10259d73),
        ('whole tree clear',0x10016e10,0x10016ecd)])
    assert image.word(0x1031b44c)==0x1030d430 and image.word(0x10175428)==0x103555ac
    assert imported_service(image,0x1031a210)['symbol']=='GetCurrentThreadId' and imported_service(image,0x1031a4e8)['symbol']=='g_pMemAlloc'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    p=subprocess.run(['cmd','/c',str(ROOT/'build_empty_event_manager.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build failed: '+str(run)
    builds={};runs=[];reference=None;want=expected()
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('empty_event_manager_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(ENGINE) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=45);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(snapshots=5,passed=True);data=output.read_bytes();assert data==want,('independent full empty-manager state',arch,repeat)
            if reference is None:reference=data
            else:assert data==reference,'repeat/architecture state'
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED EMPTY EVENT-MANAGER CONSTRUCTION RESET AND RETIREMENT',snapshots_per_run=5,source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Original whole1030D430 initializer ->10175420 ->complete10175030 reset and actual registered10317540 cleanup execute. Hardware entries supply only atexit registration and observe/resume genuine reset. Constructor allocates sixteen12-byte reference symbol nodes then genuinely releases them in reset. Three extra resets and destructor reset produce five observed entries, each with unlocked owner/depth0.',
        'Actual GetCurrentThreadId supplies OS thread identity. Original atomic lock fast path executes; contention binding fails rather than pretending lock success. Allocator services retain guarded storage and reject stale writes. Native64 owns typed guarded nodes above4GiB; released storage IDs are separate from callable/dereferenceable pointers.',
        'Full168-byte original manager comparison after constructor, three resets and cleanup with exactly three reference normalizations: interface stage, comparator identity, retired symbol cache identity. Remaining fields/padding zero/sentinels/changed flag independently predicted. Whole engine image outside manager and authenticated one-time tree sentinel unchanged; original executable bytes RX/intact. No DllMain/GUI/import-module startup.',
        'Retired symbol cache remains as an original address value after its buffer is freed; owned logical state retains only an allocation ID. That cache must never be dereferenced. Exact tree sentinel threeFFFFFFFF words, marker1 and guard1 asserted; no broad neighboring exemption.',
        'Empty-only owned policy, not a complete event manager: no definitions, positive/missing/duplicate subscriptions, event dispatch or contention exercised. Definition loader/schema ownership, listener wrappers/debug ConVars and full rules construction/world/editor integration remain incomplete. No editor rebuild/dependency change, original installation writes or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
