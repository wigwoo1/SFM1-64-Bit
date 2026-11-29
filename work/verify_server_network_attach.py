"""Real network attachment/owner writes, including actual complete base construction."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-base-construction/verify-i7ufdn25/results.json'
PRIOR_SHA='37b74ddc9267444835fdc00432311be225bb376a3e4023f1e727b343300931e1'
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
    for n in ('verify_server_network_attach.py','probe_server_network_attach.cpp','build_server_network_attach.cmd'):visit(ROOT/n)
    return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    # Select a frozen full-constructor baseline, not a newly invented object.
    previous=prior['runs'][0];assert sha(previous['output'])==previous['sha256'];guards[previous['output']]=previous['sha256'];raw=Path(previous['output']).read_bytes();base=None
    for at in range(0,len(raw),28+0x500+24):
        profile,alignment,flag,tick,poison,_,_=struct.unpack_from('<7I',raw,at)
        if (profile,alignment,flag,tick,poison)==(1,0,0,120,0xa5):base=raw[at+28:at+28+0x500]
    assert base is not None
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete actual network attachment',0x10218a70,0x10218aac),('complete actual owner getter',0x10170f40,0x10170f44),('complete network owner bind',0x102187e0,0x1021880e),
        ('complete network constructor',0x10218a10,0x10218a60),('complete base constructor',0x100c4660,0x100c4cef),
        ('complete classname context STATIC ONLY',0x100b7ed0,0x100b7f80),('complete owner registration context STATIC ONLY',0x10111960,0x101119be),('complete intern pool context STATIC ONLY',0x1038bbe0,0x1038bc71)])
    assert image.word(0x104cff8c+0x1c)==0x10170f40 and image.word(0x10500354+0x70)==0x100b7ed0
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_server_network_attach.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('network_attach_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=324,passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('full entity/edict/neighbor/provider event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS network attachment '+arch+' repeat='+str(repeat),flush=True)
    at=cases=creates=base_cases=0;seen=set()
    while at<len(reference):
        mode,supplied,slot,flags,serial,networkable,alloc,release=struct.unpack_from('<8I',reference,at);at+=32;key=(mode,supplied,slot,flags,serial,networkable);assert key not in seen;seen.add(key)
        assert mode<3 and supplied<2 and slot in (0,1,3) and flags in (0,4,0xffffffff) and serial in (0,17,0xffffffff) and networkable in (0,0xabcd1234) and alloc==release==int(mode==2)
        entity=reference[at:at+0x500];records=reference[at+0x500:at+0x600];at+=0x600
        n=0 if supplied else 6;events=struct.unpack_from('<'+'I'*n,reference,at);at+=4*n;assert events==(() if supplied else (1,0xffffffff,flags,serial,networkable,0x11223344))
        expected=bytearray(base) if mode==2 else bytearray(b'\xa5'*0x500);origin=64
        if mode!=2:
            for offset,value in ((12,0xe102),(16,0xe103),(0x14,0xe104 if mode else 0),(0x3c,0),(0x40,0xffffffff),(0x44,0xe105),(0x50,0xe106)):struct.pack_into('<I',expected,origin+offset,value)
            struct.pack_into('<H',expected,origin+0x1e,0);expected[origin+0x54]=0;expected[origin+0x58]=0xa4
        struct.pack_into('<I',expected,origin+0x18,0xe201)
        recordExpected=bytearray(b'\xd3'*0x100);struct.pack_into('<4I',recordExpected,32+16*slot,4 if mode else 0,serial,networkable,0xe104 if mode else 0)
        assert entity==expected and records==recordExpected,('independent baseline/neighbor state',key)
        creates+=not supplied;base_cases+=mode==2;cases+=1
    assert at==len(reference) and cases==len(seen)==324 and creates==162 and base_cases==108
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED NETWORK OWNER AND EDICT ATTACHMENT',cases_per_run=cases,engine_record_requests=creates,complete_base_composition_cases=base_cases,native_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual complete10218A70 attachment executes with actual vtable1C owner getter10170F40, actual network construction/owner binding and, in108cases, actual complete base construction on actual zero allocation. No native callee is hooked/replaced. Original executable sections sealed/intact.',
        'Engine interface virtual58(-1) is a supplied storage-allocation service returning a selected retained record without setting flags/owner or altering other record data. Actual attachment writes network0C/record owner0C and replaces flags0 with owner?4:0. Supplied record bypasses service. Record serial4/networkable8 and neighbors preserved.',
        'The getter returns entity-owner pointer, NOT numeric edict index. Owned record/network bindings retain native64 width; a separate reference32 wire is used only for cross-architecture comparison. Raw identity checks precede declared identity normalizations.',
        'Successful retained record storage only; engine allocation failure, real engine allocation/retirement, record slot/serial generation, full entity list/name registration and destructor are not implemented. Storage release is a test host contract, not verified entity retirement.',
        'Full classname setter context statically proves registration10111960 and later script/list notifications beyond attachment. Intern pool tree/membership/string lifetime, complete derived factory, pending-edict initialization/ownership, real player/world startup and editor integration remain incomplete. No original GUI/installation writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
