"""Actual removal, serial retirement, free allocation and stale-handle checks."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-registration/verify-dcrf7mt9/results.json'
PRIOR_SHA='4cbd62682d37fa0fd55c02f938e8f69d9b0a89ee8ece9ce4b63eda5712d05bbf'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p);text=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',text,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for n in ('verify_entity_list_retirement.py','probe_entity_list_retirement.cpp','build_entity_list_retirement.cmd'):visit(ROOT/n)
    return out
def put(b,p,v):struct.pack_into('<I',b,p,v&0xffffffff)
def validate(data):
    at=cases=observations=lookups=0;seen=set();span=0x20038
    orders=((0,1,2,3,4),(4,3,2,1,0),(2,0,4,1,3))
    while at<len(data):
        mode,stream,pattern,permutation=struct.unpack_from('<4I',data,at);at+=16;key=(mode,stream,pattern,permutation);assert key not in seen;seen.add(key)
        assert mode<2 and stream<3 and pattern<2 and permutation<3
        slots=[[0,0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767,i if i<2049 else -1 if i==2049 else i-1,i if i<2049 else -1 if i==8191 else i+1] for i in range(8192)]
        active=[];free=list(range(2049,8192));indices=[0,2048,1,1024,17];original=[];reused=[0xffffffff]*5;entityHandles=[];recordSerials=[];highest=total=networked=0;events=[]
        attached=[(i+pattern)&1 for i in range(5)]
        def relink(sequence):
            for j,index in enumerate(sequence):slots[index][2]=sequence[j-1] if j else -1;slots[index][3]=sequence[j+1] if j+1<len(sequence) else -1
        for i,index in enumerate(indices):
            slots[index][0]=0xe200+i;active.append(index);original.append(index|(slots[index][1]<<16));entityHandles.append(original[-1]);recordSerials.append((original[-1]>>16)&1023 if attached[i] else 0xaabbccdd)
        relink(active)
        if mode:highest=2048;total=5;networked=sum(attached)
        def event(stage,phase,operation,target,index,argument):
            events.append((stage,phase,operation,target,index,argument,slots[index][1],slots[index][0],entityHandles[target],recordSerials[target] if attached[target] else 0xffffffff,active[0] if active else 0xffffffff,active[-1] if active else 0xffffffff,free[0] if free else 0xffffffff,free[-1] if free else 0xffffffff,highest,total,networked,0xffffffff))
        def snapshot():
            nonlocal at,lookups
            actual=data[at:at+span];at+=span;expected=bytearray(b'\xa5'*span);put(expected,0,0xe102 if mode else 0xe101)
            for i,(entity,serial,previous,following) in enumerate(slots):struct.pack_into('<4I',expected,4+16*i,entity,serial,previous&0xffffffff,following&0xffffffff)
            struct.pack_into('<4I',expected,0x20004,active[0] if active else 0xffffffff,active[-1] if active else 0xffffffff,free[0] if free else 0xffffffff,free[-1] if free else 0xffffffff)
            expected[0x20014:]=b'\0'*(span-0x20014)
            if mode:expected[0x20021:0x20024]=b'\xa5'*3
            put(expected,0x20014,highest);put(expected,0x20018,total);put(expected,0x2001c,networked)
            assert actual==expected,('independent complete owner/membership/serial/counters',key,at)
            # Assert membership independently from reciprocal link encoding.
            assert len(set(active))==len(active) and len(set(free))==len(free) and not set(active).intersection(free)
            assert {i for i,s in enumerate(slots) if s[0]}==set(active)
            for i in range(5):
                entity=data[at:at+0x500];record=data[at+0x500:at+0x540];at+=0x540
                entityExpected=bytearray(b'\xa5'*0x500);entityExpected[64:64+0x3c8]=b'\0'*0x3c8
                fields={0:0xe101,12:0xe102,16:0xe103,0x14:0xe200+i,0x18:0xe300+i if attached[i] else 0,0x44:0xe105,0x50:0xe106,0x164:0xe107,0x168:0xe108,0x40:0xffffffff,0x80:120,0xf4:0xffffffff,0xfc:0xffffffff,0x11c:0xc40000,0x22c:0x3f800000,0x240:0x3f800000,0x254:0x3f800000,0x264:0x3f800000,0x268:0x3f800000,0x328:32,0x32c:5,0x330:512,0x334:512,0x338:512}
                fields.update({p:0xffffffff for p in (0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c)})
                fields[0x354]=entityHandles[i]
                for p,v in fields.items():put(entityExpected,64+p,v)
                struct.pack_into('<H',entityExpected,64+0x18c,0xffff)
                recordExpected=bytearray(b'\xd3'*0x40);struct.pack_into('<4I',recordExpected,16,4 if attached[i] else 0x7fffffff,recordSerials[i],0x12345678,0xe200+i if attached[i] else 0x11223344)
                assert entity==entityExpected and record==recordExpected,('independent complete entity/edict/neighbor state',key,i,at)
            handles=original+reused
            for index in indices:handles.extend((index|(slots[index][1]<<16),index|((slots[index][1]^1)<<16)))
            handles.append(0xffffffff)
            expectedResults=tuple(0 if h==0xffffffff or slots[h&0xffff][1]!=h>>16 else slots[h&0xffff][0] for h in handles)
            assert struct.unpack_from('<21I',data,at)==expectedResults,('real live/stale/wrong/sentinel resolver',key,at);at+=84;lookups+=21
        snapshot()
        for phase in range(3):
            for operation in range(5):
                target=operation if phase==1 else orders[permutation][operation];index=indices[target];events=[]
                if phase!=1:
                    oldHandle=original[target] if phase==0 else reused[target];event(0,phase,operation,target,index,0xffffffff)
                    entityHandles[target]=0xffffffff
                    if attached[target]:recordSerials[target]=1023
                    event(1,phase,operation,target,index,oldHandle)
                    if mode:
                        event(2,phase,operation,target,index,0xffffffff);total-=1;networked-=attached[target]
                    slots[index][1]=(slots[index][1]+1)&32767;slots[index][0]=0;active.remove(index);relink(active);slots[index][2]=slots[index][3]=index
                    if index>=2048:event(3,phase,operation,target,index,0xffffffff);free.append(index);relink(free)
                else:
                    if target==1:
                        index=free.pop(0);assert index==2049;indices[target]=index;relink(free);slots[index][2]=slots[index][3]=index
                    slots[index][0]=0xe200+target;event(0,phase,operation,target,index,0xffffffff);active.append(index);relink(active);handle=index|(slots[index][1]<<16)
                    event(1,phase,operation,target,index,handle);entityHandles[target]=handle
                    if attached[target]:recordSerials[target]=(handle>>16)&1023
                    event(2,phase,operation,target,index,handle)
                    if mode:total+=1;highest=max(highest,index);event(3,phase,operation,target,index,0xffffffff);networked+=attached[target]
                    reused[target]=handle
                actualPhase,actualOperation,actualTarget,actualIndex,n=struct.unpack_from('<5I',data,at);at+=20
                assert (actualPhase,actualOperation,actualTarget,actualIndex,n)==(phase,operation,target,index,len(events))
                actualEvents=[struct.unpack_from('<18I',data,at+j*72) for j in range(n)];at+=n*72
                assert actualEvents==events,('independent lifecycle order/intermediate state',key,phase,operation)
                observations+=n;snapshot()
        assert not active and len(free)==6144 and free[-2:]==[2048,2049]
        assert slots[2048][1]==((original[1]>>16)+1)&32767
        assert all(slots[index][1]==((original[i]>>16)+2)&32767 for i,index in enumerate((0,2048,1,1024,17)) if i!=1)
        cases+=1
    assert at==len(data) and cases==len(seen)==36 and observations==1602 and lookups==12096
    return cases,observations
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    fixture=(ROOT/'entity_registration_lifecycle_test_fixture.h').read_text();accepted=(ROOT/'probe_entity_reserved_registration.cpp').read_text().split('int main(int argc,char** argv)',1)[0];assert fixture.split('\n',2)[2]==accepted
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for name,h in prior['source_sha256'].items():assert sha(ROOT/name)==h;guards[str(ROOT/name)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete occupied/empty removal by index',0x10111760,0x10111811),('complete free-head allocation',0x101119c0,0x10111a82),('complete global OnRemove',0x1010ffa0,0x1010ffd5),('complete actual stale-handle resolver',0x10010090,0x100100bc),('complete reserved registration',0x10111960,0x101119be),('complete list append/relink helper',0x10111620,0x1011167f),('complete actual entity handle setter',0x100b6fe0,0x100b7004),('complete actual identity getter',0x100db070,0x100db073),
        ('complete global OnAdd',0x1010ff20,0x1010ff9a),('complete base OnAdd no-op',0x1000f700,0x1000f703),('complete base list constructor',0x10111680,0x10111751),('complete registered global initializer',0x1041acc0,0x1041ad0f),('complete actual RandomInt wrapper',0x101fa290,0x101fa2a1),
        ('complete base entity construction',0x100c4660,0x100c4cef),('complete zero allocation',0x100b4670,0x100b4683),('complete zero provider wrapper',0x10173420,0x1017344f),('complete storage release',0x10173400,0x10173417),('complete network attach',0x10218a70,0x10218aac),('complete network owner getter',0x10170f40,0x10170f44)])
    assert image.word(0x1047d4d0+4)==0x1010ffa0 and image.word(0x1047d600+4)==0x1000f700
    assert imported_service(image,0x1043c29c)==dict(module='vstdlib.dll',symbol='RandomInt',iat_va='0x1043c29c')
    for vt in (0x1046473c,0x10500354):assert image.word(vt+4)==0x100b6fe0 and image.word(vt+0x14)==0x100db070
    assert image.word(0x1047d4d0)==0x1010ff20 and image.word(0x1047d600)==0x1000f700 and image.word(0x104cff8c+0x1c)==0x10170f40 and image.word(0x1043cd04)==0x1041acc0 and image.word(0x105a01e0)==0x1060eeb8
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_entity_list_retirement.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('entity_retirement_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=36,removals=360,empty_removals=360,observations=1602,passed=True)
            data=output.read_bytes();cases,observations=validate(data)
            if reference is None:reference=data
            else:assert data==reference,('whole owner/entity/record/intermediate state mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS entity retirement '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED ENTITY RETIREMENT AND REUSE',cases_per_run=cases,removals_per_run=360,empty_removals_per_run=360,registrations_per_run=360,free_allocations_per_run=36,handle_lookups_per_run=12096,observed_calls_per_run=observations,native_lifecycle_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual initialized owners and zero-allocated/complete base entities execute real registration, removal10111760, free allocation101119C0, handle setter/getter, base/global OnAdd/OnRemove and resolver10010090. Four hardware entries only observe/resume lifecycle callees; no desired identity/list/serial/callback answers supplied. Provider storage/random/atexit and declared clock/zero-origin/CPU inputs remain bounded services.',
        '36 lifecycle sequences, each five initial registrations, five removals, five reuse registrations and five final removals. Two owner classes, three serial streams, alternating edicts, head/tail/middle removal orders; every occupied removal immediately repeated as empty no-op. Complete8192slot owner and whole entity/record/neighbor state at16snapshots per sequence, all1602intermediate calls and12096live/stale/current/wrong-serial/sentinel lookups independently reconstructed and compared twice per architecture.',
        'Removal invalidates entity handle and edict serial before actual OnRemove; callback gets old packed handle; slot serial advances modulo32768, total/networked counts decrease and highest stays unchanged. Reserved0/1/1024/17 re-register with advanced serial; boundary2048 joins free tail although initializer free starts2049. Actual nonempty free allocator consumes2049 without changing serial. All mutations preserve original executable sections/private image outside owner and unrelated entity/edict bytes. Native64 owned pointer identities retained above4GiB.',
        'Provider release occurs only after actual logical removal, but is not the original destructor or engine-record retirement. Entity/edict storage is retained during reuse. Free-list exhaustion, complete6144slot cycling, listener ownership, removal-through-handle wrapper safety, full global shutdown/destructors and pending-edict lifetime remain unverified. Raw stale-handle removal wrapper is not assumed to validate serials.',
        'Owned lifecycle uses initialized logical state and explicit index links; original C++ ABI is not reproduced. Base unused subclass tail explicitly zeroed only for comparison. Empty listener state and nonempty free allocator only. Original resolver reads a declared holder handle at1C0 and actual unmodified global owner pointer; only in-range non-sentinel low16indices supplied. Full derived/classname factory, real player/world startup and editor integration remain incomplete. No original GUI launch or file writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
