"""Real complete spawn factory + derived keyvalue method, with owned x64 parity."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
ENGINE=SERVER.parents[2]/'bin/engine.dll'
PRIORS={
 TEST/'20261128-team-spawn-factory/verify-kwcyh1zo/results.json':'35769d5256dc04a25d48aefa1fea34371ea2925c7a72fb1928dbde9a1e9e9bf3',
 TEST/'20261128-entity-keyvalue/verify-kv_a_rby/results.json':'05a5b2680631962c5f88986472098e661bb77b6e91e008702948a6710cd835d2',
 TEST/'20261128-constructed-change-accessor/verify-esyluhjb/results.json':'b8fb8afdaff2376aeb56e6f75b93e661b9853b2992306e3f63f86fa025096f26',
}
def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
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
    for name in ('verify_constructed_team_spawn_keyvalue.py','probe_constructed_team_spawn_keyvalue.cpp','build_constructed_team_spawn_keyvalue.cmd'):visit(ROOT/name)
    return out
def corpus():
    values=['0','2','3','-1','2147483647','-2147483648','true','false','\t +12tail','\r\n-3.5','2147483648','-2147483649','']
    rows=[]
    for i,value in enumerate(values):
        pair=[(('TeamNum','tEaMnUm#1','TEAMNUM##2')[i%3],value),
              (('StartDisabled','STARTDISABLED#1','startdisabled##2')[i%3],value)]
        rows.extend(pair if i%2==0 else reversed(pair))
    rows.extend([('unknown_fixture_key#1','2'),('unknown_fixture_key','0'),('StartDisabled','0'),('TeamNum','0')])
    return rows
def baselines(raw):
    at=0;out={}
    while at<len(raw):
        mode,stream,provided,order,pattern=struct.unpack_from('<5I',raw,at);at+=20;events=b''
        for actor in range(5):
            events+=raw[at:at+192];at+=192;start=at;at+=0x20038;offsets=[]
            for i in range(actor+1):
                offsets.append(at-start);at+=0x500;length=struct.unpack_from('<I',raw,at)[0];at+=4
                if length!=0xffffffff:at+=length
            at+=2050*16+64
            if mode==1 and pattern==0 and actor==4:out[(stream,provided,order)]=(raw[start:at],offsets,events)
    assert at==len(raw) and len(out)==12
    return out
def validate(path,base,rows):
    calls=overflows=unsupported=0;seen=set()
    extra=struct.pack('<I',0xe10a)+b'\xff'*16384+b'\0'*20+b'\xd7'*(2050*4+64)
    with path.open('rb') as f:
        def read(n):
            b=f.read(n);assert len(b)==n,('truncated output',f.tell(),n);return b
        for batch in range(12):
            key=struct.unpack('<3I',read(12));assert key in base and key not in seen;seen.add(key)
            baseline,offsets,events=base[key];assert read(len(events))==events,'complete factory call states'
            assert read(len(baseline))==baseline,'fresh full factory baseline'
            assert read(len(extra))==extra,'fresh notification/accessor baseline'
            expected=bytearray(baseline)
            for actor in range(5):
                p=offsets[actor]+64
                assert struct.unpack_from('<ii',expected,p+0x1e8)==(0,0) and expected[p+0x3ac]==0
                error=7
                for step,(keyName,value) in enumerate(rows):
                    name=keyName.split('#')[0].lower();handled=name in ('teamnum','startdisabled')
                    match=re.match(r'[\x09-\x0d ]*([+-]?)([0-9]+)',value)
                    number=int(match.group(1)+match.group(2)) if match else 0
                    clamped=max(-2147483648,min(2147483647,number))
                    if handled:
                        if clamped!=number:error=34;overflows+=1
                        if name=='teamnum':struct.pack_into('<i',expected,p+0x1e8,clamped)
                        else:expected[p+0x3ac]=int(clamped!=0)
                    else:unsupported+=1
                    result=struct.unpack('<6I',read(24));assert result==(actor,step,int(handled),error,0,1),(key,actor,step,result)
                    keyBytes=bytearray(b'k'*256);raw=keyName.encode('ascii')+b'\0';keyBytes[:len(raw)]=raw
                    if '#' in keyName:keyBytes[keyName.index('#')]=0
                    assert read(256)==keyBytes,('writable key guards',key,actor,step)
                    actual=read(len(expected));assert actual==expected,('whole entity/owner/record/classname state',key,actor,step,next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
                    assert read(len(extra))==extra,('notification/accessor state',key,actor,step)
                    calls+=1
        assert not f.read(1),'trailing output'
    return dict(batches=12,entities=60,keyvalue_calls=calls,overflow_assignments=overflows,unsupported_assignments=unsupported)
def equal_files(a,b):
    with a.open('rb') as fa,b.open('rb') as fb:
        while True:
            x,y=fa.read(1024*1024),fb.read(1024*1024)
            assert x==y,'cross-architecture/repeat output bytes'
            if not x:return
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    guards={};accepted={}
    for path,h in PRIORS.items():
        assert sha(path)==h;guards[str(path)]=h;prior=json.loads(path.read_text());accepted[path]=prior
        for name,digest in prior['source_sha256'].items():guards[str(ROOT/name)]=digest
        for name,digest in prior['guards'].items():
            assert name not in guards or guards[name]==digest;guards[name]=digest
        for b in prior['builds'].values():guards[b['executable']]=b['sha256']
        for item in prior['runs']:guards[item['output']]=item['sha256']
    assert all(sha(p)==h for p,h in guards.items()),'prior evidence/source guard changed'
    prior=accepted[next(iter(PRIORS))];base=baselines(Path(prior['runs'][0]['output']).read_bytes())
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete derived keyvalue override',0x100b7010,0x100b7083),('complete base keyvalue parser',0x100cfd80,0x100d033d),
        ('field parser and switch data',0x101ff050,0x101ff280),('ASCII compare',0x10381690,0x1038170e),('string equality',0x10001390,0x100013b6),
        ('strchr',0x103ef3c0,0x103ef48e),('decimal wrappers',0x103ec4ed,0x103ec50e),('strtol',0x103ed7de,0x103eda34),('locale wrapper',0x103ed699,0x103ed71e),
        ('base metadata initializer',0x100c6ab0,0x100c9cb9),('derived metadata initializer',0x102ea5c0,0x102ea633),('metadata auxiliary table',0x101a9e50,0x101a9e7e),('derived descriptor getter',0x102e9dc0,0x102e9dc6),
        ('complete factory',0x102e9fb0,0x102ea018),('factory wrapper',0x102ea5a0,0x102ea5b8)])
    assert image.word(0x10500354+0x88)==0x100b7010 and image.word(0x10500354+0x2c)==0x102e9dc0
    assert image.word(0x105fa054)==0x105f9f78 and image.word(0x105f9f78+0xac)==1 and image.word(0x105f9f78+0xc8)==0x10550a50
    ctype=[struct.unpack_from('<H',image.b,image.offset(0x10550a50)+2*c)[0] for c in range(256)]
    assert [c for c in range(256) if ctype[c]&8]==[9,10,11,12,13,32] and [c for c in range(256) if ctype[c]&4]==list(range(48,58))
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    rows=corpus();wire=struct.pack('<I',len(rows))
    for key,value in rows:
        for s in (key,value):b=s.encode('ascii');wire+=struct.pack('<I',len(b))+b
    inputPath=run/'input.local.bin';inputPath.write_bytes(wire);guards[str(inputPath)]=sha(inputPath)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_constructed_team_spawn_keyvalue.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,(run/'x86-build.log').read_text(errors='replace')+(run/'x64-build.log').read_text(errors='replace') if (run/'x64-build.log').exists() else (run/'x86-build.log').read_text(errors='replace')
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('constructed_keyvalue_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0]
        assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+24+(72 if arch=='x86' else 72))[0]==8388608
        assert b'level="asInvoker"' in b or b"level='asInvoker'" in b
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(ENGINE) if arch=='x86' else '-',str(inputPath),str(output)],capture_output=True,text=True,timeout=180)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(batches=12,entities=60,keyvalue_calls=60*len(rows),passed=True)
            counts=validate(output,base,rows)
            if reference is None:reference=output
            else:equal_files(reference,output)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS constructed keyvalue '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED CONSTRUCTED TEAM-SPAWN KEYVALUES',**counts,operations_per_entity=len(rows),source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Real complete registered CTFTeamSpawn factory and actual derived vtable88 keyvalue body execute together. The native parser writes initial-team/disabled fields; observers only resume the keyvalue entry, return caller-owned errno storage, or reject any accessor/Spawn call. No desired parsed fields are supplied.',
        'Real base/derived metadata initialization: 138 inherited/7 derived entries, actual field descriptor types/offsets/flags/sizes/names asserted. Two atexit and ten unrelated output-name registrations supplied explicitly. Static C locale and empty debug filter are declared fixture inputs, not observed live startup values.',
        'Twelve batches, three serial streams, supplied/created records, two index orders including0/2048, sixty complete entities. Sequential authored0/0, nonzero/negative/extreme/overflow/no-digit values, both key orders, case/suffix/repeated assignments. Each whole normalized state independently checked against SHA-pinned accepted complete-factory snapshots and Python decimal expectations. All owner slots/entities/classnames/records/notifications/accessor/neighbor guards preserved except initial team, disabled, key suffix and explicit sticky errno.',
        'Engine mapped in x86 test with previously accepted DONT_RESOLVE_DLL_REFERENCES fixture; no GUI/startup/import dependencies. Declared retained record/accessor arrays/count are fixture services. Engine accessor is never called and both images/code remain unchanged during keyvalue operations. Owned x64 receives no original DLL paths and checks native pointers above4GiB.',
        'Adapter maps only existing TeamNum/StartDisabled and ignored bounds behavior; other base keys report unsupported. Other key types, dynamic notifications, derived Spawn/world trace, actual game startup/team/list/cache lifetimes and editor integration remain incomplete. No editor dependency changed or editor build performed; no original installation writes or feature-time publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
