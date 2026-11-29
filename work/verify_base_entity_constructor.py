"""Complete original fresh-zero base constructor versus owned64 logical state."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-allocation/verify-uce613zb/results.json'
PRIOR_SHA='2230389ad98116d64fedced8267d9ab8fdd7fe898171c4db66ee1d536c37012f'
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
    for n in ('verify_base_entity_constructor.py','probe_base_entity_constructor.cpp','build_base_entity_constructor.cmd'):visit(ROOT/n)
    return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    spans=[('complete base entity constructor',0x100c4660,0x100c4cef),('entity allocation',0x100b4670,0x100b4683),('allocate zero',0x10173420,0x1017344f),('release',0x10173400,0x10173417),('scalar zero',0x103ec0b0,0x103ec12a),('SSE2 zero',0x103f5d05,0x103f5dbf),
        ('network constructor',0x10218a10,0x10218a60),('deferred initialization',0x10249590,0x1024959d),('deferred binding',0x10249840,0x10249888),('network owner assignment',0x102187e0,0x1021880e),
        ('collision constructor',0x100f13c0,0x100f13dd),('collision reset and owner',0x100f0f90,0x100f10d6),('collision property notification',0x100ba390,0x100ba3c1),('default construction no-op',0x10325e30,0x10325e33),
        ('coordinate identity',0x10361cd0,0x10361cfd),('tick quantization',0x100c1320,0x100c1418),('float quantization',0x100b4070,0x100b40f6),('render color',0x10047370,0x1004742a),
        ('solid flags',0x100f13e0,0x100f147c),('solid type',0x100f17b0,0x100f193e),('move type',0x100c2710,0x100c28eb),('collision bounds',0x100f1480,0x100f1628),
        ('entity flag synchronization',0x100ce790,0x100ce7d3),('owner flag index update',0x10110ec0,0x10110f13),('script variable search',0x100ccfc0,0x100cd01b),
        ('network transmit state',0x100b9190,0x100b9240),('network transmit flags',0x100b9140,0x100b918f),('effect getter',0x1002b0e0,0x1002b0e8)]
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',spans)
    assert image.word(0x1046473c+0x54)==0x100b9190 and image.word(0x1046473c+0x2f4)==0x10325e30 and image.word(0x1046473c+0x18)==0x1002b0e0
    assert image.word(0x10471acc+0x48)==0x10325e30 and image.word(0x1046349c+0x48)==0x100ba390
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_base_entity_constructor.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('base_constructor_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=640,passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('full object/guards/construction event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS base construction '+arch+' repeat='+str(repeat),flush=True)
    at=cases=0;seen=set()
    reference_words=(0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c)
    while at<len(reference):
        profile,alignment,flag,tick,poison,alloc,release=struct.unpack_from('<7I',reference,at);at+=28;key=(profile,alignment,flag,tick,poison);assert key not in seen;seen.add(key)
        assert profile<2 and alignment<16 and flag<2 and tick in (0,1,120,0x7fffffff,0xffffffff) and poison in (0x35,0xa5) and alloc==release==1
        actual=reference[at:at+0x500];at+=0x500;event=struct.unpack_from('<6I',reference,at);at+=24;assert event==(1,2,3,0,3,1)
        expected=bytearray([poison])*0x500;base=64+alignment;expected[base:base+0x3c8]=b'\0'*0x3c8
        values={0:0xe101,12:0xe102,16:0xe103,0x14:0xe104,0x44:0xe105,0x50:0xe106,0x164:0xe107,0x168:0xe108,0x40:0xffffffff,0x80:tick,0xf4:0xffffffff,0xfc:0xffffffff,0x11c:0xc40000|(0x200 if flag else 0),0x22c:0x3f800000,0x240:0x3f800000,0x254:0x3f800000,0x264:0x3f800000,0x268:0x3f800000,0x328:32,0x32c:5,0x330:512,0x334:512,0x338:512}
        values.update({p:0xffffffff for p in reference_words})
        for p,v in values.items():struct.pack_into('<I',expected,base+p,v)
        struct.pack_into('<H',expected,base+0x18c,0xffff)
        assert actual==expected,('independent complete fresh-zero state/guards',key)
        cases+=1
    assert at==len(reference) and cases==len(seen)==640
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED BOUNDED COMPLETE BASE CONSTRUCTION',cases_per_run=cases,original_constructor_replaced=False,native_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original100C4660 executes with original zero allocator, network/collision constructors, bind/reset methods, quantization, color/matrix/default writes and naturally taken empty-state callees. No callee is replaced. Four hardware entries only observe/resume original instructions and reject unexpected network notification.',
        'External services/data: successful underlying storage and release; explicit clock structure read at18; explicit shared zero origin; explicit scalar/SSE2 selector. Actual constructor state is not filled by a callback. Global clock/temporary transmit counter and full surrounding allocation guards are preserved.',
        'Owned x64 reconstructs fresh-zero logical state with native-width bindings and shared verified network helper, then encodes a separate original32 comparison wire. This is not an x64 C++ clone of original vtables/ABI. Raw native and owned identity assertions precede eight identity slot normalizations. Owned bindings above4GiB separately preserved.',
        'Fresh zero allocation, no edict, empty script-variable collection, no preexisting hierarchy/parent/physics/notification state only. Constructor flags0/1 and declared tick patterns. No original DLL/CRT/global startup or real world/player values established.',
        'Actual complete derived factory, classname interning/indexing, entity owner slot/serial/string/list lifetime, keyvalue application on fully constructed derived entities, post-Spawn behavior and editor integration remain incomplete. Base defaults do not prove later player team. No original application/GUI launch or original writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
