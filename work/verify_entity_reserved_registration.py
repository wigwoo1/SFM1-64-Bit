"""Actual registration on freshly initialized owners and constructed entities."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-owner-init/verify-0jx48yrs/results.json'
PRIOR_SHA='22a32524c7246296391dae5b4dafae3e25dd4e3f96f9939df0ae5b0543e6e3b6'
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
    for n in ('verify_entity_reserved_registration.py','probe_entity_reserved_registration.cpp','build_entity_reserved_registration.cmd'):visit(ROOT/n)
    return out
def put(b,p,v):struct.pack_into('<I',b,p,v&0xffffffff)
def validate(data):
    at=0;seen=set();span=0x20038;count=0;observations=0
    orders=((0,2048,1,1024,17),(2048,17,1024,1,0))
    while at<len(data):
        mode,stream,plan,order,pattern,requests,n=struct.unpack_from('<7I',data,at);at+=28;key=(mode,stream,plan,order,pattern);assert key not in seen;seen.add(key)
        assert mode<2 and stream<3 and plan<4 and order<2 and pattern<2 and requests==8192 and n==5*(4 if mode else 3)
        actual=data[at:at+span];at+=span
        expected=bytearray(b'\xa5'*span);put(expected,0,0xe102 if mode else 0xe101)
        serials=[0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767 for i in range(8192)]
        for i,s in enumerate(serials):struct.pack_into('<4I',expected,4+16*i,0,s,i if i<2049 else 0xffffffff if i==2049 else i-1,i if i<2049 else 0xffffffff if i==8191 else i+1)
        struct.pack_into('<4I',expected,0x20004,0xffffffff,0xffffffff,2049,8191)
        # Base tail is explicit test-only zero comparison storage. Global tail
        # is initialized by the real registered CGlobalEntityList initializer.
        expected[0x20014:]=b'\0'*(span-0x20014)
        if mode:expected[0x20021:0x20024]=b'\xa5'*3
        ordered=orders[order];handles=[];eventExpected=[];highest=total=networked=0;active=[]
        for step,index in enumerate(ordered):
            attached=(step+pattern)&1
            override=-1 if plan==0 else 0 if plan==1 else 32767 if plan==2 else (-1,1,1023,1024,0x1234)[step]
            s=serials[index] if override==-1 else override;serials[index]=s;handle=index|(s<<16);handles.append(handle)
            def event(stage,out,entityHandle,edictSerial):
                eventExpected.append((stage,step,index,s,out,entityHandle,edictSerial,active[0] if active else 0xffffffff,active[-1] if active else 0xffffffff,highest,total,networked,0xffffffff,attached))
            event(0,0xa55aa55a,0xffffffff,0xaabbccdd if attached else 0xffffffff)
            previous=active[-1] if active else 0xffffffff
            if active:put(expected,4+16*active[-1]+12,index)
            active.append(index);struct.pack_into('<4I',expected,4+16*index,0xe200+step,s,previous,0xffffffff)
            event(1,handle,0xffffffff,0xaabbccdd if attached else 0xffffffff)
            event(2,handle,handle,s&1023 if attached else 0xffffffff)
            if mode:
                highest=max(highest,index);total+=1;event(3,handle,handle,s&1023 if attached else 0xffffffff);networked+=attached
        put(expected,0x20004,active[0]);put(expected,0x20008,active[-1]);put(expected,0x20014,highest);put(expected,0x20018,total);put(expected,0x2001c,networked)
        assert actual==expected,('independent whole owner/serial/link/counter state',key)
        for step in range(5):
            entity=data[at:at+0x500];record=data[at+0x500:at+0x540];at+=0x540;attached=(step+pattern)&1
            entityExpected=bytearray(b'\xa5'*0x500);entityExpected[64:64+0x3c8]=b'\0'*0x3c8
            fields={0:0xe101,12:0xe102,16:0xe103,0x14:0xe200+step,0x18:0xe300+step if attached else 0,0x44:0xe105,0x50:0xe106,0x164:0xe107,0x168:0xe108,0x40:0xffffffff,0x80:120,0xf4:0xffffffff,0xfc:0xffffffff,0x11c:0xc40000,0x22c:0x3f800000,0x240:0x3f800000,0x254:0x3f800000,0x264:0x3f800000,0x268:0x3f800000,0x328:32,0x32c:5,0x330:512,0x334:512,0x338:512}
            fields.update({p:0xffffffff for p in (0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c)})
            fields[0x354]=handles[step]
            for p,v in fields.items():put(entityExpected,64+p,v)
            struct.pack_into('<H',entityExpected,64+0x18c,0xffff)
            recordExpected=bytearray(b'\xd3'*0x40);struct.pack_into('<4I',recordExpected,16,4 if attached else 0x7fffffff,(handles[step]>>16)&1023 if attached else 0xaabbccdd,0x12345678,0xe200+step if attached else 0x11223344)
            assert entity==entityExpected and record==recordExpected,('independent whole entity/record/neighbor state',key,step)
        actualEvents=[struct.unpack_from('<14I',data,at+i*56) for i in range(n)];at+=n*56
        assert actualEvents==eventExpected,('independent actual call order/intermediate state',key)
        observations+=n;count+=1
    assert at==len(data) and count==len(seen)==96 and observations==1680
    return count,observations
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for name,h in prior['source_sha256'].items():assert sha(ROOT/name)==h;guards[str(ROOT/name)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete reserved registration',0x10111960,0x101119be),('complete list append/relink helper',0x10111620,0x1011167f),('complete actual entity handle setter',0x100b6fe0,0x100b7004),('complete actual identity getter',0x100db070,0x100db073),
        ('complete global OnAdd',0x1010ff20,0x1010ff9a),('complete base OnAdd no-op',0x1000f700,0x1000f703),('complete base list constructor',0x10111680,0x10111751),('complete registered global initializer',0x1041acc0,0x1041ad0f),('complete actual RandomInt wrapper',0x101fa290,0x101fa2a1),
        ('complete base entity construction',0x100c4660,0x100c4cef),('complete zero allocation',0x100b4670,0x100b4683),('complete zero provider wrapper',0x10173420,0x1017344f),('complete storage release',0x10173400,0x10173417),('complete network attach',0x10218a70,0x10218aac),('complete network owner getter',0x10170f40,0x10170f44)])
    assert imported_service(image,0x1043c29c)==dict(module='vstdlib.dll',symbol='RandomInt',iat_va='0x1043c29c')
    for vt in (0x1046473c,0x10500354):assert image.word(vt+4)==0x100b6fe0 and image.word(vt+0x14)==0x100db070
    assert image.word(0x1047d4d0)==0x1010ff20 and image.word(0x1047d600)==0x1000f700 and image.word(0x104cff8c+0x1c)==0x10170f40 and image.word(0x1043cd04)==0x1041acc0 and image.word(0x105a01e0)==0x1060eeb8
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_entity_reserved_registration.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('entity_reserved_registration_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=96,registrations=480,passed=True)
            data=output.read_bytes();cases,observations=validate(data)
            if reference is None:reference=data
            else:assert data==reference,('whole owner/entity/record/intermediate state mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS entity registration '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED RESERVED ENTITY REGISTRATION',cases_per_run=cases,registrations_per_run=480,observed_calls_per_run=observations,native_registration_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual initialized base/global owners, actual zero allocation and full base construction, actual optional network attachment and complete registration execute together. Actual append, handle setter, identity getter and base/global OnAdd execute unmodified with four observation-only hardware entries. Only underlying allocation/release, controlled RandomInt, atexit registration and declared clock/zero-origin/CPU selector are supplied.',
        '96 sequences of five distinct unused reserved slots, two insertion orders including0/2048, three serial streams, four override policies including -1/0/32767 and1023/1024, alternating attached edicts. Complete owner8192slots/entity/record/neighbor state plus1680 intermediate call snapshots independently checked twice per architecture.',
        'Fresh global initializer supplies empty listener collection. Base initializer does not initialize subclass tail; test zeroes only that unused comparison storage, and actual base OnAdd is no-op. Whole private image outside owner unchanged by registration; each original entity/edict changes only handle/serial bytes. No free-list slot is registered.',
        'Owned logical reconstruction preserves actual above4GiB entity and edict bindings. globalWords[0..2] numeric counters only; opaque remaining32bit fields never hold native pointer addresses. Listener storage/notifications not supported, rejected by bounded API. Separate canonical reference32 output is comparison only.',
        'Original raw registration has broader unsafe preconditions. Owned candidate deliberately rejects nonfresh/free/occupied slots, mismatched identities and serial overrides outside -1/0..32767 rather than claiming those behaviors. No allocation/removal, stale-handle retirement/serial advancement, listener reentrancy, full derived/classname factory, pending-edict lifetime, real player/world startup or editor integration verified. Provider release is not engine retirement. Original GUI not launched; original files unchanged.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
