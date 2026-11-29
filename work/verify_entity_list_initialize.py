"""Actual entity-list constructors, random-service calls and complete linkage."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-classname-pool/verify-8eik9cre/results.json'
PRIOR_SHA='bae402816ff75d9b37997d8bb08bd4833ef4d19e2a1fa7c0ba3ecae00bced6ac'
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
    for n in ('verify_entity_list_initialize.py','probe_entity_list_initialize.cpp','build_entity_list_initialize.cmd'):visit(ROOT/n)
    return out
def imported_service(image,target):
    pe=image.u32(60);optional=pe+24;entry=image.offset(image.base+image.u32(optional+104))
    while image.u32(entry+12):
        lookup=image.u32(entry);iat=image.u32(entry+16);module=image.string(image.base+image.u32(entry+12));index=0
        while image.word(image.base+lookup+4*index):
            if image.base+iat+4*index==target:
                name=image.word(image.base+lookup+4*index);assert name&0x80000000==0
                return dict(module=module,symbol=image.string(image.base+name+2),iat_va=hex(target))
            index+=1
        entry+=20
    raise AssertionError('import not found')
def values(stream):
    state=0x12345678
    for i in range(8192):
        if stream==0:yield 0
        elif stream==1:yield 32767
        elif stream==2:yield 32767 if i&1 else 0
        elif stream==3:yield (i*17+123)&32767
        else:
            state^=(state<<13)&0xffffffff;state^=state>>17;state^=(state<<5)&0xffffffff
            yield state&32767
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete CBaseEntityList constructor',0x10111680,0x10111751),('complete registered CGlobalEntityList initializer',0x1041acc0,0x1041ad0f),('complete actual RandomInt wrapper',0x101fa290,0x101fa2a1)])
    pe=Image(SERVER);service=imported_service(pe,0x1043c29c);assert service==dict(module='vstdlib.dll',symbol='RandomInt',iat_va='0x1043c29c')
    assert image.word(0x1043cd04)==0x1041acc0 and image.word(0x105a01e0)==0x1060eeb8
    for vt,name in ((0x1047d600,'.?AVCBaseEntityList@@'),(0x1047d4d0,'.?AVCGlobalEntityList@@')):assert image.string(image.word(image.word(vt-4)+12)+8)==name
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_entity_list_initialize.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('entity_list_init_'+arch+'.exe');b=exe.read_bytes();peOffset=struct.unpack_from('<I',b,60)[0];assert b[peOffset:peOffset+4]==b'PE\0\0' and struct.unpack_from('<H',b,peOffset+4)[0]==machine and struct.unpack_from('<H',b,peOffset+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=20,random_requests=163840,passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('whole owner/links/serials/random event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS entity owner initialization '+arch+' repeat='+str(repeat),flush=True)
    at=cases=0;seen=set();span=0x20038;globalOffsets=(0x20014,0x20018,0x2001c,0x20024,0x20028,0x2002c,0x20030,0x20034)
    while at<len(reference):
        mode,stream,poison,requests,registrations=struct.unpack_from('<5I',reference,at);at+=20;key=(mode,stream,poison);assert key not in seen;seen.add(key)
        assert mode<2 and stream<5 and poison in (0,0xa5) and requests==8192 and registrations==mode
        actual=reference[at:at+span];at+=span;trace=reference[at:at+8192*12];at+=8192*12
        expected=bytearray([poison])*span;struct.pack_into('<I',expected,0,0xe102 if mode else 0xe101)
        for i,value in enumerate(values(stream)):
            previous=i if i<2049 else (0xffffffff if i==2049 else i-1);following=i if i<2049 else (0xffffffff if i==8191 else i+1)
            struct.pack_into('<4I',expected,4+16*i,0,value,previous,following)
            assert struct.unpack_from('<3I',trace,i*12)==(0,32767,value)
        struct.pack_into('<4I',expected,0x20004,0xffffffff,0xffffffff,2049,8191)
        if mode:
            for offset in globalOffsets:struct.pack_into('<I',expected,offset,0)
            expected[0x20020]=0
        assert actual==expected,('independent whole owner/padding comparison',key)
        cases+=1
    assert at==len(reference) and cases==len(seen)==20
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED ENTITY OWNER INITIALIZATION',cases_per_run=cases,slots_per_case=8192,free_slots_per_case=6143,reserved_self_linked_slots_per_case=2049,random_requests_per_run=163840,random_service=service,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual complete base list constructor10111680 and registered global initializer1041ACC0 execute with actual serial wrapper101FA290. Only imported RandomInt and atexit registration are supplied services. Constructor performs all slot serial/link/entity/header/tail writes; no ready-made serial table is supplied.',
        'Five declared valid-range random streams, two prior byte patterns, base/global class identities, complete8192slot state and every random request/output compared. Native reciprocal links/range/membership checked before canonical pointer-to-index encoding. Entire private image outside declared initializer write span unchanged; padding preserved; original executable sections intact.',
        'Write span0x20038 is the authenticated initializer data extent, not a claim of original C++ sizeof or native64 ABI. Owned logical slots hold native-width entity identities and index links; interface/entity width separately tested above4GiB.',
        'RandomInt import is authenticated as vstdlib.dll RandomInt(0,32767), but controlled streams do not reproduce or certify the real RNG algorithm/seed/runtime serial values. Full DLL/engine startup/destructor sequence is not executed.',
        'Active list starts empty; slots0..2048 are self-linked outside free list, slots2049..8191 form free list. This does not prove later creation order, active-list registration, serial advancement/retirement, callbacks/classname indexes, full derived factory, pending-edict provenance, player/world state or editor integration. No original GUI/file writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
