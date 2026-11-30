"""Whole team construction/Init comparison, plus static manager prerequisites.

Original routines execute only in the isolated x86 test. Owned x64 composes
existing base/network/accessor helpers and never loads original providers.
"""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261129-engine-console-registration/verify-2i8cd0o4/results.json'
PIN='b76ff2a3a768eb89477e47a1a678e759f6dc0b0adc54a3a43470ee7a0974c89c'

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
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
    for n in ('verify_team_entity_initialization.py','probe_team_entity_initialization.cpp','build_team_entity_initialization.cmd'):visit(ROOT/n)
    return out

def operations():
    return [(0,0,0,0,0,''),(1,7,0x12345678,0xa4,4,'Unassigned'),
      (1,0,1,0x44,0x80,'Unassigned'),(2,0xffffffff,0xface,0xfe,0,'Spectator'),
      (3,0,0x44,0,0x12340000,'Red'),(3,2,1,0x84,1,'Blue'),
      (0xffffffff,0,0,0x20,0x80000000,'a'*31),
      (0x80000000,3,7,0x14,0xffffffff,'b'*32),
      (0,0,0xffffffff,0xe0,0x40,'long-'*19),(0,9,0xcccccccc,0,4,'Z')]

def fresh(alignment,tick,poison):
    a=bytearray([poison])*0x500;b=64+alignment;a[b:b+0x42c]=bytes(0x42c)
    values={0:0xe109,12:0xe102,16:0xe103,0x14:0xe104,0x44:0xe105,0x50:0xe106,0x164:0xe107,0x168:0xe108,
      0x40:0xffffffff,0x80:tick,0xf4:0xffffffff,0xfc:0xffffffff,0x11c:0xc40000,
      0x22c:0x3f800000,0x240:0x3f800000,0x254:0x3f800000,0x264:0x3f800000,0x268:0x3f800000,
      0x328:32,0x32c:5,0x330:512,0x334:512,0x338:512,0x428:0xffffffff}
    for off in (0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c):values[off]=0xffffffff
    for off,v in values.items():struct.pack_into('<I',a,b+off,v)
    struct.pack_into('<H',a,b+0x18c,0xffff)
    return a

def oracle():
    result=bytearray();frames=[];access_calls=0
    def snap(a,events):return bytes(a)+struct.pack('<I',len(events))+struct.pack('<'+'I'*len(events),*events)
    for profile in range(2):
        for alignment in range(16):
            for tick in (0,1,120,0x7fffffff,0xffffffff):
                for poison in (0x35,0xa5):result.extend(struct.pack('<4I',profile,alignment,tick,poison)+snap(fresh(alignment,tick,poison),[1,2,3,0,3,1]))
    for mode in range(3):
        for record in (0,1024,2048):
            for alignment in (0,1,7,15):
                a=fresh(alignment,120,0xa5);b=64+alignment;index=0
                if mode:struct.pack_into('<I',a,b+0x18,0xe110)
                for step,(next_index,slot3f4,slot400,flags,record_flags,name) in enumerate(operations()):
                    events=[10,11]
                    if mode==1 and slot3f4:events.append(12)
                    if mode==1:events.append(12)
                    events.append(13)
                    if mode==1 and next_index!=index:events.append(12)
                    a[b+0x54]=int(mode==2);a[b+0x58]=flags|(1 if mode==2 else 0)
                    struct.pack_into('<I',a,b+0x3f4,0);struct.pack_into('<I',a,b+0x400,0);struct.pack_into('<I',a,b+0x404,next_index)
                    encoded=name.encode('ascii')[:31];a[b+0x3d4:b+0x3f4]=encoded+bytes(32-len(encoded));index=next_index
                    records=bytearray([0xd5])*(2049*16+64);access=bytearray([0xd7])*(2049*4+64)
                    struct.pack_into('<I',records,32+16*record,record_flags|(0x101 if mode==1 else 0))
                    if mode:struct.pack_into('<I',records,32+16*record+12,0xe104)
                    struct.pack_into('<I',access,32+4*record,0xd7d7 if mode==1 else 0xabcdd7d7)
                    result.extend(struct.pack('<5I',mode,record,alignment,step,next_index)+snap(a,events)+records+access)
                    access_calls+=events.count(12);frames.append(dict(mode=mode,record=record,alignment=alignment,step=step,index=next_index,name_bytes=len(encoded),events=events))
    assert len(frames)==360
    return bytes(result),frames,access_calls

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        guards[r['output']]=r['sha256'];guards.update(r.get('disposable_files',{}))
        for k,h in [('state_output','state_sha256'),('observation_output','observation_sha256')]:
            if k in r:guards[r[k]]=r[h]
    for k in ('input','expected','frames'):
        if k in prior:guards[prior[k]]=prior[k+'_sha256']
    guards.update(prior.get('reference_provider_copies',{}))
    rules=TEST/'20261129-rules-lifetime/audit-meqwm8i5/results.json';guards[str(rules)]='3a9b75bfa7284112b6e2d901b0fba17553511dc56700c4954b4811c0555f49d2'
    assert all(sha(p)==h for p,h in guards.items())
    server=GAME/'tf/bin/server.dll';engine=GAME/'bin/engine.dll';guards[str(server)]=sha(server);guards[str(engine)]=sha(engine)
    assert guards[str(server)]=='47a03f6bce8f519dafe1cfbcb9ba97cf0b0069d6eab57c2a52cffd61c66265d4'
    im,evidence=verify_installed_ranges(server,run/'server-reference.local.txt',[
      ('whole base team constructor',0x102343b0,0x1023444a),('whole derived team constructor',0x1032c300,0x1032c3d9),
      ('whole team Init',0x10234560,0x10234638),('whole first Init virtual',0x10233f90,0x10233f9b),('whole second Init virtual',0x1002ac90,0x1002ac91),
      ('whole bounded copy',0x10381bc0,0x10381be6),('whole strncpy',0x103f1da0,0x103f1ec4),
      ('whole server accessor bridge',0x10141ff0,0x10142002),('whole supplied or allocated record attach',0x10218a70,0x10218aac),
      ('whole separate service getter',0x1032bba0,0x1032bba6),('whole manager clear including external-storage branch',0x1032c010,0x1032c060),
      ('whole manager default creation',0x1032c6e0,0x1032c74b),('whole manager entry creation',0x1032c230,0x1032c2f4),
      ('whole team factory initializer',0x1042dc70,0x1042dc88),('whole team factory',0x1032c7a0,0x1032c7d7),
      ('whole entity creation by classname',0x1016fe60,0x1016feda),('whole post-create classname/listener indexing',0x101113a0,0x1011147c),
      ('whole dictionary getter',0x10266af0,0x10266b20),('whole dictionary constructor',0x10266a10,0x10266a70)])
    ei,eevidence=verify_installed_ranges(engine,run/'engine-reference.local.txt',[
      ('whole actual interface factory',0x1012a190,0x1012a196),('whole engine change accessor',0x1012ada0,0x1012adbc),('whole valid-record index',0x101b17c0,0x101b17ee)])
    slots={0x70:0x100b7ed0,0x318:0x10234560,0x32c:0x10233f90,0x33c:0x1002ac90}
    assert all(im.word(0x1051291c+off)==address for off,address in slots.items())
    assert im.word(0x105eec78)==0x105128ac and im.word(0x105128ac)==0x1032c7a0 and im.string(0x10504e2c)=='tf_team'
    names=[im.string(im.word(0x105ee648+4*i)) for i in range(4)];colors=[im.word(0x105ee658+4*i) for i in range(4)]
    assert names==['Unassigned','Spectator','Red','Blue'] and colors==[0,0,0xff,0xff0000]
    assert im.word(0x10446748)==0x3f400000 and ei.word(ei.word(0x10402a1c)+0x180)==0x1012ada0
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    want,frames,access_calls=oracle();inp=run/'input.bin';inp.write_bytes(struct.pack('<I',len(operations()))+b''.join(struct.pack('<6I',*r[:5],len(r[5]))+r[5].encode('ascii') for r in operations()))
    expected=run/'expected.bin';expected.write_bytes(want);frame_file=run/'frames.local.json';frame_file.write_text(json.dumps(frames,indent=2)+'\n')
    build=subprocess.run(['cmd','/c',str(ROOT/'build_team_entity_initialization.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('team_entity_initialization_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        assert b'asInvoker' in raw and struct.unpack_from('<I' if arch=='x86' else '<Q',raw,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in imp]==['kernel32.dll'],imp
        if arch=='x64':assert all(s not in raw.lower() for s in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(engine) if arch=='x86' else '-',str(inp),str(dest)],capture_output=True,text=True,timeout=120)
            logfile=run/f'{arch}-{repeat}.local.log';logfile.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(constructors=320,initializations=360,passed=True)
            assert dest.read_bytes()==want,('independent complete arena/notification/record/accessor mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest),log=str(logfile),log_sha256=sha(logfile)))
            kind='real server-to-engine' if arch=='x86' else 'owned logical'
            print(f'PASS {arch} repeat={repeat}: 320 constructors,360 Init;{access_calls} {kind} accessor entries',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED BOUNDED TEAM CONSTRUCTION AND INITIALIZATION; MANAGER RUNTIME UNVERIFIED',source_sha256=frozen,guards=guards,builds=builds,runs=runs,
      input=str(inp),input_sha256=sha(inp),expected=str(expected),expected_sha256=sha(expected),frames=str(frame_file),frames_sha256=sha(frame_file),
      verified_spans=evidence,engine_verified_spans=eevidence,constructors_per_run=320,initializations_per_run=360,accessor_entries_per_run=access_calls,
      editor_dependencies_unchanged=543,editor_rebuilt=False,original_constructor_or_callee_replaced=False,
      static_manager_findings=[
        'Separate server singleton address is not a vtable class proof. Defaults create Unassigned/Spectator/Red/Blue by CreateEntityByName(tf_team,-1,true),retain pointers,invoke real Init,invoke network scheduling with float0.75,and write packed colors0/0/FF/FF0000. Static facts only.',
        'Clear has two returns;whole span ends1032C060,not C054. Count cleared and owned pointer storage freed;negative grow retains external storage/cache. No team entity destructor is called by this clear.',
        'Real factory registry getter runs lazy constructor/atexit;initializer installs actual factory object. Wrapper allocates42C,constructs derived team,invokes actual PostConstructor then returns networkable. Full registry/install/create and PostConstructor NOT executed here.',
        'CreateEntityByName true branch additionally invokes101113A0:classname dictionary/hash,entity slot370 and linked374/378,reverse listeners. This prerequisite is absent from earlier direct spawn factory proof. No empty string or fake create result substitutes for this indexing.',
        'Init first virtual resets400;second is genuinely no-op. They do NOT clear the team vectors. Three empty vectors remain unchanged in the fresh domain. Team index404 is separate from entity initial/active team1E8/1EC.'],
      limits=[
        'Complete original derived/base team and CBaseEntity constructors execute after genuine zero allocator. Only acknowledged retained allocation/release,clock/shared zero origin/scalar-SSE selector are supplied. Observers resume instructions;no virtual/constructor return is supplied.',
        'Actual supplied-record network attach and real relocated VEngineServer022 leaf accessor execute with original server bridge;no DllMain/import resolution/dependency startup. Valid indices0/1024/2048 of2049 only;engine full image/code unchanged,server full image unchanged after declared fixture binding/profile setup. This is test-only reference composition,not a production dependency.',
        'Independent Python oracle checks whole1280byte allocation including redzones and every declared constructed byte,whole32848record arena and8260accessor arena,notification order,borrowed source and clock preservation. Init fixtures explicitly supply opaque3F4/400 inputs,deferred flag/initial dirty bits and record flags;not a proof of real scheduling transitions or arbitrary live-world state.',
        'Owned64 uses native-width guarded typed team and record with existing base/network/accessor helpers. Comparison wire is separate original32 schema;raw native/owned identities checked before normalization. Empty vectors only;owned rejects null name/nonempty vectors before mutation. Those invalid original inputs are not executed.',
        'Raw entity storage release is balanced;actual C++ entity/team destructor and complete entity ownership retirement NOT verified. No factory registry/classname index/PostConstructor/team-manager default runtime/rules/world/editor completion claim.',
        'Fresh strict two architectures twice,zero warnings. All prior accepted sources/artifacts unchanged;543editor dependencies unchanged,no editor rebuild/package change/original write/SFM GUI/control/publication. Full goal incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),guards=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
