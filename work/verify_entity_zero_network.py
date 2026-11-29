"""Actual entity zero allocation and network-property constructor success paths."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-keyvalue/verify-kv_a_rby/results.json'
PRIOR_SHA='05a5b2680631962c5f88986472098e661bb77b6e91e008702948a6710cd835d2'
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
    for n in ('verify_entity_zero_network.py','probe_entity_zero_network.cpp','build_entity_zero_network.cmd'):visit(ROOT/n)
    return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete entity allocation wrapper',0x100b4670,0x100b4683),('complete allocate and zero',0x10173420,0x1017344f),('complete release wrapper',0x10173400,0x10173417),
        ('complete scalar memset',0x103ec0b0,0x103ec12a),('complete SSE2 zero block',0x103f5d05,0x103f5dbf),
        ('complete network-property construction',0x10218a10,0x10218a60),('complete deferred-member initializer',0x10249590,0x1024959d),('complete deferred binding',0x10249840,0x10249888),
        ('static base construction provenance only',0x100c4660,0x100c4cef),('static factory allocation and base call only',0x102e9fb0,0x102ea018)])
    for vt in (0x104cff8c,0x104cff84):
        col=image.word(vt-4);assert image.string(image.word(col+12)+8)=='.?AVCServerNetworkProperty@@'
    # The exact constructor call is also authenticated within the complete
    # base constructor, without claiming the rest of that constructor executed.
    assert image.b[image.offset(0x100c4671):image.offset(0x100c4671)+5]==b'\xe8\x9a\x43\x15\x00'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_entity_zero_network.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('entity_zero_network_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=1792,allocations=1728,components=128,passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('full storage/guard/event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS zero/network '+arch+' repeat='+str(repeat),flush=True)
    sizes=(0,1,2,3,4,7,15,16,17,31,63,64,127,128,129,255,256,959,960,967,968,969,4095,4096,65535,65536)
    at=cases=allocations=components=0;seen=set()
    while at<len(reference):
        mode,profile,alignment,seed,size,alloc,release=struct.unpack_from('<7I',reference,at);at+=28;key=(mode,profile,alignment,seed,size);assert key not in seen;seen.add(key)
        assert mode<3 and profile<2 and alignment<16 and seed in (0x35,0xa5) and size in (sizes if mode==0 else (0x50 if mode==1 else 0x3c8,))
        count=64+alignment+size+64;actual=reference[at:at+count];at+=count;expected=bytearray((seed+(j*13)%91)&255 for j in range(count));offset=64+alignment
        if mode!=1:expected[offset:offset+size]=b'\0'*size
        if mode:
            base=offset+(12 if mode==2 else 0)
            for field,value in ((0,0xe101),(4,0xe102),(8,0),(12,0),(0x30,0),(0x34,0xffffffff),(0x38,0xe103),(0x44,0xe104)):struct.pack_into('<I',expected,base+field,value)
            struct.pack_into('<H',expected,base+0x12,0);expected[base+0x48]=0;expected[base+0x4c]&=0xfe
        assert actual==expected and alloc==release==int(mode!=1)
        allocations+=alloc;components+=mode!=0;cases+=1
    assert at==len(reference) and cases==1792 and allocations==1728 and components==128
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED ENTITY ZERO STORAGE AND NETWORK COMPONENT',cases_per_run=cases,allocation_release_pairs=allocations,network_initializations=components,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual entity allocation100B4670/zero wrapper10173420/original scalar and SSE2 zero routines/free wrapper10173400 execute intact. Only underlying allocator storage and release are host services. They return deliberately nonzero storage and do not clear it.',
        'Actual complete CServerNetworkProperty10218A10 executes with actual deferred initializer10249590 and binding10249840, alone on nonzero state and after zero allocation. Raw full arena state and allocation/release identity verified before normalizing four interface/list/receiver identities.',
        'Success-path requests only,0..65536 bytes including original factory3C8; zero-size returns supplied nonnull storage. Explicit scalar/SSE2 configuration; original CPU detection not run. No null-allocation nonzero clear or wrapped product requests executed. Those original paths are unsafe, not successful contracts.',
        'Owned storage uses native size_t; owned logical component carrier preserves pointer-width identities above4GiB. No original32bit object layout is imposed on native64 runtime. This carrier is not a C++ ABI object or full owner.',
        'The full base constructor and factory are statically authenticated only. Actual network list/global lifetime, entity slots/serials, string ownership, complete constructor, keyvalue application on fully constructed entities, player/world startup and editor integration remain incomplete. No SFM GUI or original writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
