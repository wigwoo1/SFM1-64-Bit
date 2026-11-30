"""Complete fresh team defaults with genuine indexed creation and timed queue."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from verify_classname_index_creation import verify_pointer_history
from verify_team_entity_initialization import fresh
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261129-classname-index/verify-_4lltjz4/results.json'
PIN='386efa1782e1c066bc0b7419c0d7b9becefb2e53b1d5b8c5438568e9928f4ca4'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def f32(n):return struct.unpack('<f',struct.pack('<f',n))[0]
def closure():
    found={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in found:return
        found[name]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for p in ('verify_team_manager_defaults.py','probe_team_manager_defaults.cpp','build_team_manager_defaults.cmd'):visit(ROOT/p)
    return found

def oracle():
    result=bytearray();frames=[];orders=((0,2048,1,1024,17),(2048,17,1024,1,0));team_names=('Unassigned','Spectator','Red','Blue');colors=(0,0,0xff,0xff0000)
    ops=((0,3),(3,.125),(1,-.5),(2,1.5),(0,.25),(3,0),(3,-0.0),(1,0),(3,.75),(2,0),(0,0),(3,0))
    for stream in range(3):
        serials=[0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767 for i in range(8192)]
        for order in range(2):
            indices=orders[order]
            for profile,now in enumerate((-4,0,120.25,16777216.0)):
                result.extend(struct.pack('<3I',stream,order,profile));due=[0.]*4;interval=[0.]*4;flags=[0]*4;cells=[0xa5a5a5a5]*8;count=0;compares=[]
                def greater(a,b):compares.append((0xe900+a,0xe900+b));return due[a]>due[b]
                def remove(actor):
                    nonlocal count
                    if not flags[actor]:return
                    if actor not in cells[:count]:return
                    pos=cells[:count].index(actor)
                    if pos!=count-1:cells[pos]=cells[count-1]
                    count-=1;internal=count//2
                    while pos<internal:
                        best=pos;left=pos*2+1;right=left+1
                        if left<count and greater(cells[best],cells[left]):best=left
                        if right<count and greater(cells[best],cells[right]):best=right
                        if best==pos:break
                        cells[pos],cells[best]=cells[best],cells[pos];pos=best
                def schedule(actor,value):
                    nonlocal count
                    value=f32(value)
                    if value==0:remove(actor);return
                    interval[actor]=value;due[actor]=f32(now+value);remove(actor);pos=count;cells[pos]=actor;count+=1
                    while pos:
                        parent=(pos-1)//2
                        if greater(cells[pos],cells[parent]):break
                        cells[pos],cells[parent]=cells[parent],cells[pos];pos=parent
                    flags[actor]=1
                for actor in range(4):schedule(actor,.75)
                access=[]
                for actor in range(4):
                    access.append((actor,0xd7d7))
                    if actor:access.append((actor,0))
                records=bytearray([0xd3])*(2050*16+64);access_bytes=bytearray([0xd7])*(2050*4+64)
                for index in indices:struct.pack_into('<4I',records,32+16*index,0x7fffffff,0xaabbccdd,0x12345678,0x11223344)
                for actor,index in enumerate(indices[:4]):
                    struct.pack_into('<4I',records,32+16*index,0x105,serials[index]&1023,0xe500+actor,0xe200+actor);struct.pack_into('<H',access_bytes,32+4*index+2,0)
                owner=bytearray([0xa5])*0x20038;struct.pack_into('<I',owner,0,0xe102)
                for i,serial in enumerate(serials):
                    identity=0;previous=i if i<2049 else 0xffffffff if i==2049 else i-1;following=i if i<2049 else 0xffffffff if i==8191 else i+1
                    if i in indices[:4]:
                        ordinal=indices.index(i);identity=0xe200+ordinal;previous=indices[ordinal-1] if ordinal else 0xffffffff;following=indices[ordinal+1] if ordinal<3 else 0xffffffff
                    struct.pack_into('<4I',owner,4+16*i,identity,serial,previous,following)
                struct.pack_into('<4I',owner,0x20004,indices[0],indices[3],2049,8191);owner[0x20014:]=bytes(0x20038-0x20014);owner[0x20021:0x20024]=bytes([0xa5])*3;struct.pack_into('<3I',owner,0x20014,max(indices[:4]),4,4)
                def vector(values):return struct.pack('<I',len(values))+b''.join(struct.pack('<I',v) for v in values)
                def pairs(values):return struct.pack('<I',len(values))+b''.join(struct.pack('<2I',*v) for v in values)
                for step in range(17):
                    if 2<=step<=13:schedule(*ops[step-2])
                    result.extend(struct.pack('<I',step)+owner)
                    for actor in range(4):
                        a=fresh(0,120,0xa5)
                        group=step<16
                        fields={0x14:0xe200+actor,0x18:0xe300+indices[actor],0x5c:0xe401,0x354:indices[actor]|(serials[indices[actor]]<<16),0x370:0xe601 if group else 0xffffffff,0x374:0xe201+actor if group and actor<3 else 0,0x378:0xe1ff+actor if group and actor else 0,0x404:actor,0x408:colors[actor]}
                        for off,value in fields.items():struct.pack_into('<I',a,64+off,value)
                        encoded=team_names[actor].encode('ascii');a[64+0x3d4:64+0x3f4]=encoded+bytes(32-len(encoded));struct.pack_into('<2f',a,64+0x48,due[actor],interval[actor]);a[64+0x54]=flags[actor];a[64+0x58]=int(actor==0 and step>=14)
                        result.extend(a+struct.pack('<I',7)+b'tf_team')
                    result.extend(records)
                    result.extend(struct.pack('<I',1)+struct.pack('<2I',1,0xe203) if step<16 else struct.pack('<I',0));result.extend(access_bytes)
                    result.extend(struct.pack('<4I',4 if step==0 else 0,8 if step==0 else 0,count,8 if step<15 else 0))
                    result.extend(vector([0xe200+i for i in range(4)]+[0xa5a5a5a5]*4 if step==0 else []))
                    result.extend(vector([0xa5a5a5a5 if v==0xa5a5a5a5 else 0xe900+v for v in cells] if step<15 else []))
                    result.extend(vector([0,1,2,3])+pairs(access)+pairs(compares))
                    frames.append(dict(case=len(frames)//17,stream=stream,order=order,profile=profile,now=now,step=step,queue_count=count,queue_cells=list(cells) if step<15 else [],due=list(due),interval=list(interval),flags=list(flags),comparison_count=len(compares),accessor_count=7,manager_count=4 if step==0 else 0,index_retired=step==16))
    assert len(frames)==408
    return bytes(result),frames

def pointer_frames(frames):
    # Existing private bucket validator needs only case partition,live key count,
    # group heads and retirement. Synthetic stream identifies each clock case;
    # these labels are NOT reference pointer values or actual serial inputs.
    return [dict(stream=f['case'],provided=0,order=0,pattern=0,done=4,retired=f['index_retired'],key_count=1,groups=[] if f['index_retired'] else [(1,0xe203)]) for f in frames]

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        for k,hk in [('output','sha256'),('log','log_sha256')]:guards[r[k]]=r[hk]
        if 'pointer_output' in r:guards[r['pointer_output']]=r['pointer_evidence']['sha256']
    for k in ('expected','frames'):guards[prior[k]]=prior[k+'_sha256']
    assert all(sha(p)==h for p,h in guards.items())
    server=GAME/'tf/bin/server.dll';engine=GAME/'bin/engine.dll';guards[str(server)]=sha(server);guards[str(engine)]=sha(engine)
    im,evidence=verify_installed_ranges(server,run/'timer-manager-reference.local.txt',[
      ('whole queue registered initializer',0x1041d0e0,0x1041d0f6),('whole queue constructor',0x10249890,0x102498aa),('whole real comparator',0x102495a0,0x102495c3),
      ('whole network interval wrapper',0x102189a0,0x102189d3),('whole event interval scheduling',0x102498b0,0x102498fa),('whole event disable',0x10249770,0x1024977f),
      ('whole queue removal/downward repair',0x10249680,0x10249763),('whole queue insertion/tie repair',0x10249780,0x10249815),('whole pointer-vector growth',0x1012fbf0,0x1012fc80),
      ('whole queue registered destructor',0x10433f10,0x10433f1a),('whole pointer storage destructor',0x10028c60,0x10028cc1),('whole event binding',0x10249840,0x10249888),
      ('whole default team creation loop',0x1032c6e0,0x1032c74b),('whole per-team create/configure',0x1032c230,0x1032c2f4),('whole manager tracking clear',0x1032c010,0x1032c060),('whole actual team Init',0x10234560,0x10234638)])
    ei,engine_evidence=verify_installed_ranges(engine,run/'engine-accessor-reference.local.txt',[
      ('whole real accessor',0x1012ada0,0x1012adbc),('whole valid index helper',0x101b17c0,0x101b17ee),('whole actual interface getter',0x1012a190,0x1012a196)])
    assert im.word(0x1043d1c8)==0x1041d0e0
    assert [im.string(im.word(0x105ee648+4*i)) for i in range(4)]==['Unassigned','Spectator','Red','Blue']
    assert [im.word(0x105ee658+4*i) for i in range(4)]==[0,0,0xff,0xff0000] and im.word(0x10446748)==0x3f400000
    vt=ei.word(0x10402a1c);assert ei.word(vt+0x180)==0x1012ada0;record_allocator=ei.word(vt+0x58)
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    want,frames=oracle();(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n')
    p=subprocess.run(['cmd','/c',str(ROOT/'build_team_manager_defaults.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        assert not re.search(r'\bwarning\b|\berror\b',(run/(arch+'-build.log')).read_text(),re.I)
        exe=run/('team_manager_defaults_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [n.lower() for n in imp]==['kernel32.dll']
        if arch=='x64':assert all(n not in b.lower() for n in (b'server.dll',b'engine.dll',b'tier0.dll',b'vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(engine) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);log=run/f'{arch}-{repeat}.local.log';log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=24,snapshots=408,teams=96,passed=True)
            assert output.read_bytes()==want,('independent complete defaults/timer/owner/index/record/accessor/history mismatch',arch,repeat)
            r=dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),log=str(log),log_sha256=sha(log))
            if arch=='x86':r.update(pointer_output=str(output)+'.index.local.bin',pointer_evidence=verify_pointer_history(str(output)+'.index.local.bin',pointer_frames(frames),im))
            runs.append(r);print(f'PASS {arch} repeat={repeat}:24complete default loads,96teams,408states',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED COMPLETE FRESH TEAM DEFAULT LOAD AND TIMED QUEUE COMPOSITION; FULL RULES/WORLD INCOMPLETE',source_sha256=frozen,guards=guards,builds=builds,runs=runs,
      expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),verified_spans=evidence,engine_verified_spans=engine_evidence,
      engine_record_storage_boundary_method=hex(record_allocator),cases_per_run=24,teams_per_run=96,snapshots_per_run=408,editor_dependencies_unchanged=543,editor_rebuilt=False,
      limits=[
        'Whole actual1032C6E0(default load),1032C230(entry),Init,registered factory/CreateEntityByName true/index,original timer wrapper/set/remove/add/comparator and global queue initializer/destructor execute together. Actual entry EAX0..3 observed before real return;full default AL1. Four DISTINCT teams,correct names/index/colors/records/owner/group/0.75interval and float32 deadlines. Manager clear only frees tracking while all teams/events remain live.',
        '24fresh lifetimes cover3serial streams/2record index orders/4clocks(-4,0,120.25,2^24).12interval operations each include positive/negative rescheduling,zero/negative-zero disable,repeated missing removal;all active/stale pointer cells/controls/tails and exact real comparator input history checked,including tie insertion swaps and downward-only removal. Removal leaves byte54set;real repeated Init after queue empty sets dirty bit without accessor. No general heap correctness repair or flag-as-membership assumption.',
        'Real unmodified relocated VEngineServer022 object/vtable and actual server->engine accessor/index methods used;7accessor entries per case/all record/accessor bytes checked. ONLY real allocator-method ENTRY is intercepted to provide acknowledged retained record STORAGE,checking actual object receiver and request-1,not an engine allocator implementation. No fake accessor/comparator/index/factory/manager success. Native underlying entity/string/buffer storage,clock/serial/atexit are declared boundaries. Engine full image/code unchanged;server whole state constrained to independently checked owners.',
        'Independent oracle matches408states/all8192owner slots/2050records/4guarded teams/entire accessor arena/manager vector/queue live and stale capacity cells/return and comparator histories. Additional408native index histories independently predict512bucket controls/key/head rows from real pointers.98destructor registrations exact order;timers detached and queue storage retired before class-index unlink/destruction,before reserved slot removal/raw storage release,pool retirement. All retained blocks balanced/redzones/retired poison,handles invalidated;actual C++ entity/team destructor and engine-record retirement NOT verified.',
        'Owned native-width logical components reuse prior constructor/pool/registry/index/network/owner/Init and shared pointer growth. Separate event values extend existing network state without modifying old accepted headers. Queue/group/entity/record bindings preserve width;owned rejects active queue clear/nonfinite interval before mutation. Standard container internals lack custom guards. No original64C++ABI/native pointer-hash parity,callback dispatch/ticking/replication,nonempty entity listeners,allocation failure/general reset with old live teams/server DllMain/CRT/full rules/world/editor startup claim.',
        'Fresh strict x86/x64 twice,zero warnings. Prior accepted sources/artifacts and543editor dependencies unchanged,no full editor rebuild/original write/SFM GUI/control/dependency install/upload. Full goal remains active/incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),source_files=len(frozen),protected=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
