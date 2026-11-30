"""Whole base CGameRules construction/retirement in the started owner domain."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIORS=[
 (TEST/'20261129-system-growth/verify-u6epe0td/results.json','fc915f0ccf27d539c2538fb0801b25196d9947fc5ec6c05d45f9758e15bafc93'),
 (TEST/'20261129-server-control-crt/verify-k8jq67xm/results.json','c9c3c6cac4b865ae330b7c19fa1e29726dd762d242188956e73e693b808fe19f'),
 (TEST/'20261129-rules-lifetime/audit-meqwm8i5/results.json','3a9b75bfa7284112b6e2d901b0fba17553511dc56700c4954b4811c0555f49d2')]
STATIC=TEST/'20261129-server-control-crt/verify-k8jq67xm/next-base-services.local.json'
STATIC_PIN='0db0c75163ab1379f1b4265f49cc33ba91ad1fac5651a2485cede1baf83ef599'

def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p);s=p.read_text(encoding='utf-8-sig')
        for n in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/n)
        if p.suffix=='.py':
            for n in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(n+'.py')).is_file():visit(ROOT/(n+'.py'))
    for name in ('verify_base_game_rules.py','probe_base_game_rules.cpp','build_base_game_rules.cmd'):visit(ROOT/name)
    return out

def expected(case):
    limit=(-1,0,1,32,33,34,-2147483648,2147483647)[case%8]
    origin=(1.25,-2.5,3.75) if case//8 else (0.,0.,0.)
    bounds=bytearray(b'\xa5'*84);struct.pack_into('<I',bounds,68,0x5a7c9012+case)
    out=bytearray(struct.pack('<I',case))
    for phase in range(5):
        out+=struct.pack('<I',phase)
        # Complete original 90C input arena: three root words, all other zero
        # input bytes. This is solely the private normalized comparison wire.
        out+=struct.pack('<3I',2 if phase==4 else 1,0,1)+bytes(0x90c-12)
        out+=struct.pack('<4I',1,0,int(phase>=2),(min(limit,33)&0xffffffff) if phase>=2 else 0)
        if phase==3:
            bounds=bytearray(struct.pack('<9f',*(origin*3)))
            # Exact opaque reset suffix, including the preserved word at 6AC.
            bounds+=struct.pack('<12I',0xffffffff,0xffffffff,0xffffffff,0,0,0x7f7fffff,0,0,0x5a7c9012+case,0xffffffff,0,0xffffffff)
        assert len(bounds)==84
        out+=bounds+struct.pack('<I',int(phase<4))
        for _ in range(2):
            out+=struct.pack('<5I',1,4,0,int(phase<4),1)
            out+=struct.pack('<4I',1,0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5)
        out+=struct.pack('<3I',1,0,0)
    assert len(out)==12544
    return bytes(out)

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve())
    directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();guards={}
    for receipt,pin in PRIORS:
        assert sha(receipt)==pin,(str(receipt),'pin')
        prior=json.loads(receipt.read_text());guards.update(prior['guards']);guards[str(receipt)]=pin
        for name,h in prior['source_sha256'].items():guards[str(ROOT/name)]=h
        # Include the actual accepted builds and observations in addition to the
        # inherited evidence graph, so old artifacts cannot silently change.
        for b in prior.get('builds',{}).values():guards[b['executable']]=b['sha256']
        for row in prior.get('runs',[]):
            if 'output' in row:guards[row['output']]=row['sha256']
    guards[str(STATIC)]=STATIC_PIN
    assert all(sha(p)==h for p,h in guards.items()),'prior source/artifact/receipt changed'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,spans=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('whole base constructor',0x10150b60,0x10150b9e),
        ('whole base destructor',0x101508f0,0x10150905),
        ('whole buffer service getter',0x10272f50,0x10272f56),
        ('whole buffer service initialize',0x10272f60,0x10272f7f),
        ('whole bounds reset',0x102321d0,0x10232286),
        ('root constructor',0x101639f0,0x10163a31),('root destructor',0x10163640,0x101636d2),
        ('active system registration',0x101636e0,0x101637cf),('startup including empty domain',0x101637d0,0x10163927),
        ('stable removal',0x1013d120,0x1013d182),('primary initializer',0x1041dc50,0x1041dc80),
        ('secondary initializer',0x1041dc80,0x1041dcb0),('actual RTTI',0x103eb9c7,0x103ebb07)])
    assert sha(SERVER)==json.loads(STATIC.read_text())['server_sha256']
    assert image.string(0x10496a70)=='CGameRules' and image.word(0x105ec668)==0x105ec7b0
    assert [image.word(0x105e46d0+i*4) for i in range(4)]==[0x104e9014,0,0,0]
    assert image.word(0x104460e0)==0x7f7fffff
    # The whole destructor proves that the partial predecessor's borrowed-global
    # retention assertion was incorrect: it explicitly stores zero before root.
    dtor=next(s for s in spans if s['start']=='0x101508f0')
    assert any(r['bytes']=='c7056466631000000000' for r in dtor['instructions'])
    p=subprocess.run(['cmd','/c',str(ROOT/'build_base_game_rules.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build failed'
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=run/(arch+'-build.log');assert not re.search(r'\bwarning\b|\berror\b',log.read_text(),re.I),str(log)
        exe=run/('base_game_rules_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        assert b'asInvoker' in raw and struct.unpack_from('<I' if arch=='x86' else '<Q',raw,pe+96)[0]==8388608
        text=subprocess.run([DUMP,'/nologo','/imports',str(exe)],check=True,capture_output=True,text=True).stdout
        imports=re.findall(r'^\s+([\w.-]+\.dll)\s*$',text,re.M|re.I)
        assert [x.lower() for x in imports]==['kernel32.dll']
        if arch=='x64':assert all(n.encode() not in raw.lower() for n in ('server.dll','engine.dll','ifm.dll','tier0.dll','vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imports,build_log_sha256=sha(log))
        for repeat in (1,2):
            for case in range(16):
                dest=run/f'{arch}-{repeat}-{case}.bin';log=run/f'{arch}-{repeat}-{case}.local.log'
                p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(dest),str(case)],cwd=run,capture_output=True,text=True,timeout=30)
                log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,case,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==dict(cases=1,snapshots=5,passed=True)
                want=expected(case);actual=dest.read_bytes()
                assert actual==want,(arch,repeat,case,'independent complete-state mismatch',next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
                runs.append(dict(architecture=arch,repeat=repeat,case=case,output=str(dest),sha256=sha(dest),log=str(log),log_sha256=sha(log)))
            print(f'PASS {arch} repeat={repeat} 16 cases / 80 complete snapshots',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items())
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED BASE RULES CONSTRUCTOR AND RETIREMENT IN STARTED DOMAIN',source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=spans,server_sha256=sha(SERVER),editor_dependencies_unchanged=543,editor_rebuilt=False,profiles=16,process_runs=64,snapshots_per_run=5,snapshots=320,limits=[
        'Actual complete base constructor and destructor run unmodified in private x86 process. Empty genuine collection startup precedes them. Original leaf getter and buffer initializer execute with actual two preserved caller arguments, not injected return values. Three resuming execution observations prove early global publication and service order.',
        'Original base destructor explicitly clears current-rules global then executes complete root retirement. Partial predecessor asserted retention incorrectly; complete static bytes and runtime now agree. Matching collection destructors then release both storage owners; acknowledged raw object storage released separately. Derived deleting factory and other bases not exercised.',
        'Independent Python predicts every byte of normalized whole90C zero-input arena, whole16-byte service, whole84-byte reset area including untouched6AC, both five-field owner controls and all capacity tails at five stages. Owned object layout is native width; original wire addresses are normalized only in private test probe, never production ABI.',
        'Whole original image and executable code checked after constructor/base retirement and after collection destruction; physical allocation and borrowed clock guards/retired poison checked. Retained allocator, atexit bookkeeping and borrowed max-clients clock/origin are explicit fixture inputs. No SFM launch, global CRT/DllMain, editor integration, original writes or upload.',
        'Sixteen signed-limit/origin cases each in fresh processes, two repeats per architecture. Only already-started collection domain, valid inputs and successful storage. Deferred rules startup callbacks, full derived rules/world/editor and failure/concurrency behaviors remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),guards=len(guards),sources=len(frozen))))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
