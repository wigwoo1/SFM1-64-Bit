"""Real skill virtual service on complete constructed base rules; next-service audit."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from audit_inherited_rules_services import audit
from verify_base_game_rules import expected as base_expected

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIORS=[(TEST/'20261129-base-rules-resumed/verify-9n01jtfj/results.json','c30f58c54ef069eff7d231951d4e9d9f0b5f67ebd3ec7dba7d8d743941d26764')]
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
    for name in ('verify_rules_skill.py','probe_rules_skill.cpp','build_rules_skill.cmd'):visit(ROOT/name)
    return out

def expected(case):
    base=base_expected(case);frame=(len(base)-4)//5
    assert frame==2508
    return base[:4+4*frame]+base[4+3*frame:4+4*frame]*10+base[4+4*frame:]

def expected_skill():
    out=bytearray();last=0;callbacks=0
    for request in (0,1,2,3,4,-2147483648,2147483647,-1,1,3):
        value=1 if request<1 else 3 if request>3 else request
        if value!=last:callbacks+=1
        out+=struct.pack('<3I',request&0xffffffff,value,callbacks);last=value
    assert callbacks==7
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
    inventory=audit(run)
    spans+=inventory['server_spans']
    p=subprocess.run(['cmd','/c',str(ROOT/'build_rules_skill.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build failed'
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=run/(arch+'-build.log');assert not re.search(r'\bwarning\b|\berror\b',log.read_text(),re.I),str(log)
        exe=run/('rules_skill_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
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
                assert json.loads(p.stdout)==dict(cases=1,snapshots=15,passed=True)
                want=expected(case);actual=dest.read_bytes()
                assert actual==want,(arch,repeat,case,'independent complete-state mismatch',next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
                skill=Path(str(dest)+'.skill');assert skill.read_bytes()==expected_skill(),('skill state/callback mismatch',arch,repeat,case)
                runs.append(dict(architecture=arch,repeat=repeat,case=case,output=str(dest),sha256=sha(dest),skill_output=str(skill),skill_sha256=sha(skill),log=str(log),log_sha256=sha(log)))
            print(f'PASS {arch} repeat={repeat} 16 cases / 240 complete snapshots',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items())
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED SKILL SERVICE ON CONSTRUCTED BASE RULES; INHERITED DEPENDENCIES AUDITED',source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=spans,engine_static_spans=inventory['engine_spans'],inventory_sha256=sha(run/'inherited-service-inventory.local.json'),server_sha256=sha(SERVER),editor_dependencies_unchanged=543,editor_rebuilt=False,profiles=16,process_runs=64,snapshots_per_run=15,snapshots=960,skill_settings=640,actual_reference_noop_callbacks=224,owned_callbacks=224,limits=[
        'Actual complete getter10150950/setter10150960/change callback10325E30 are invoked through genuine constructed base vtable, not injected replies. Ten signed requests per process verify1..3clamp, changed-only callback and stored-before-callback behavior. Fresh process skill global starts genuine0. Full original image admits only its independently predicted final3 besides previously accepted base effects.',
        'Full inherited constructor1017AAB0, skill config helper10150790,voicecommands helper1017A8A0,three control initializer/cleanup paths and actual engine022interface targets are authenticated statically. Their transitive runtime services remain incomplete, not bypassed or claimed executed by this skill gate.',
        'Actual complete base constructor and destructor run unmodified in private x86 process. Empty genuine collection startup precedes them. Original leaf getter and buffer initializer execute with actual two preserved caller arguments, not injected return values. Three resuming execution observations prove early global publication and service order.',
        'Original base destructor explicitly clears current-rules global then executes complete root retirement. Partial predecessor asserted retention incorrectly; complete static bytes and runtime now agree. Matching collection destructors then release both storage owners; acknowledged raw object storage released separately. Derived deleting factory and other bases not exercised.',
        'Independent Python predicts every byte of normalized whole90C zero-input arena, whole16-byte service, whole84-byte reset area including untouched6AC, both five-field owner controls and all capacity tails at fifteen stages, including ten complete after-setting snapshots. Owned object layout is native width; original wire addresses are normalized only in private test probe, never production ABI.',
        'Whole original image and executable code checked after constructor/base retirement and after collection destruction; physical allocation and borrowed clock guards/retired poison checked. Retained allocator, atexit bookkeeping and borrowed max-clients clock/origin are explicit fixture inputs. No SFM launch, global CRT/DllMain, editor integration, original writes or upload.',
        'Sixteen signed-limit/origin cases each in fresh processes, two repeats per architecture. Only already-started collection domain, valid inputs and successful storage. Deferred rules startup callbacks, full derived rules/world/editor and failure/concurrency behaviors remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),guards=len(guards),sources=len(frozen))))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
