"""Bounded original derived keyvalue dispatch and initial-team composition."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-team-transfer/verify-eo0w0jm1/results.json'
PRIOR_SHA='34186e338652fbb7badbf91035540018264e231122a52cc658e9f82dca24c7fe'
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
    for n in ('verify_team_spawn_keyvalue.py','probe_team_spawn_keyvalue.cpp','build_team_spawn_keyvalue.cmd'):visit(ROOT/n)
    return out
def corpus():
    keys=['TeamNum','teamnum','TEAMNUM','TeAmNuM#suffix','TeamNum##2','StartDisabled','startdisabled','STARTDISABLED','StartDisabled#2','unknown_fixture_key','unknown_fixture_key#2','m_iTeamNum','m_iInitialTeamNum','m_bDisabled','Enable','','#TeamNum','TeamNum ','mins','MaXs']
    values=['','0','1','2','3','-1','+1','-0','true','false','yes','on',' 2','\t-3','\r\n+4','\v5','\f6','0x10','010','12tail','1.5','1e3','--1','+-1','+ 1','2147483647','2147483648','2147483649','-2147483648','-2147483649','4294967295','4294967296','-4294967296','9'*1024,'-'+'9'*1024,'0'*1024+'1','\xa01','\x851','12\xa034']
    rows=[]
    for k,key in enumerate(keys):
        for v,value in enumerate(values):
            for mode in (0,1):
                n=len(rows);args=(mode,[-1,0,2,2147483647][v%4]&0xffffffff,[-1,0,2,3][k%4]&0xffffffff,[0,1,2,255][(v+k)%4],[0,1,255][(v+k)%3],(v//3+k)%2,[0,2,255][v%3],[0,7,34][(v//2+k)%3]);rows.append((args,key,value))
    # Authored benchmark pair (TeamNum0/StartDisabled0), plus changed and
    # malformed pairs; modes both apply values then call the complete base Spawn.
    for value in values:
        for active in (-1,0,2,3):
            for local,network in ((0,0),(0,1),(1,1)):
                rows.append(((2,7,active&0xffffffff,255,local,network,2,7),'TeamNum',value))
    return rows
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA}
    assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete derived string override',0x100b7010,0x100b7083),('complete base string handler',0x100cfd80,0x100d033d),
        ('complete field parser and switch data',0x101ff050,0x101ff280),('ASCII compare',0x10381690,0x1038170e),('pointer or string equality',0x10001390,0x100013b6),
        ('strchr complete shared block',0x103ef3c0,0x103ef48e),('decimal wrappers',0x103ec4ed,0x103ec50e),('strtol and wrapper',0x103ed7de,0x103eda34),('locale wrapper',0x103ed699,0x103ed71e),
        ('complete base descriptor initializer',0x100c6ab0,0x100c9cb9),('complete derived descriptor initializer',0x102ea5c0,0x102ea633),('metadata auxiliary table',0x101a9e50,0x101a9e7e),
        ('derived descriptor getter',0x102e9dc0,0x102e9dc6),('team mutation',0x100c11c0,0x100c120c),('complete base Spawn',0x100c5310,0x100c537c)])
    assert image.word(0x10500354+0x88)==0x100b7010 and image.word(0x10500354+0x2c)==0x102e9dc0 and image.word(0x10500354+0x17c)==0x100c11c0
    assert image.word(0x105fa054)==0x105f9f78 and image.word(0x105f9f78+0xac)==1 and image.word(0x105f9f78+0xc8)==0x10550a50
    ctype=[struct.unpack_from('<H',image.b,image.offset(0x10550a50)+2*c)[0] for c in range(256)]
    assert [c for c in range(256) if ctype[c]&8]==[9,10,11,12,13,32] and [c for c in range(256) if ctype[c]&4]==list(range(48,58))
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    rows=corpus();wire=struct.pack('<I',len(rows))
    for args,key,value in rows:
        wire+=struct.pack('<8I',*args)
        for s in (key,value):b=s.encode('latin1');wire+=struct.pack('<I',len(b))+b
    input=run/'input.local.bin';input.write_bytes(wire);guards[str(input)]=sha(input)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_team_spawn_keyvalue.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('team_keyvalue_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(input),str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=len(rows),passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('full state/key/error/event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS keyvalue '+arch+' repeat='+str(repeat),flush=True)
    at=accepted=range_errors=notifications=warning_count=0
    for n,(args,key,value) in enumerate(rows):
        actual=struct.unpack_from('<8I',reference,at);at+=32;handled,error,warnings,events=struct.unpack_from('<4I',reference,at);at+=16;assert actual==args
        actualKey=reference[at:at+256];at+=256;entity=reference[at:at+1024];edict=reference[at+1024:at+1040];accessor=reference[at+1040:at+1056];at+=1056
        event=struct.unpack_from('<'+'I'*events,reference,at);at+=4*events
        stripped=key.split('#')[0];expectedKey=bytearray(b'k'*256);raw=key.encode('latin1')+b'\0';expectedKey[:len(raw)]=raw
        if key.lower() not in ('mins','maxs') and '#' in key:expectedKey[key.index('#')]=0
        assert actualKey==expectedKey
        target=stripped.lower() in ('teamnum','startdisabled');bounds=key.lower() in ('mins','maxs');assert handled==int(target or bounds) and warnings==int(bounds)
        initial=struct.unpack_from('<I',entity,0x1e8)[0];active=struct.unpack_from('<I',entity,0x1ec)[0]
        # Independent decimal expectation in Python, including leading controls,
        # no-digit fallback, prefix stop, and saturation; not used by either exe.
        match=re.match(r'[\x09-\x0d ]*([+-]?)([0-9]+)',value)
        parsed=int(match.group(1)+match.group(2)) if match else 0;clamped=max(-2147483648,min(2147483647,parsed));overflow=parsed!=clamped
        expectedInitial=(clamped&0xffffffff) if stripped.lower()=='teamnum' else args[1]
        expectedDisabled=int(clamped!=0) if stripped.lower()=='startdisabled' or args[0]==2 else args[3]
        expectedActive=expectedInitial if args[0] and expectedInitial else args[2];changed=expectedActive!=args[2];notify=changed and not args[4] and args[5]
        assert initial==expectedInitial and active==expectedActive and entity[0x3ac]==expectedDisabled
        assert error==(34 if overflow and (target or args[0]==2) else args[7])
        assert entity[0x58]==(args[6]|1 if changed and args[4] else args[6])
        assert struct.unpack_from('<I',edict)[0]==((0xa5000000|n)|0x101 if notify else 0xa5000000|n) and edict[4:]==b'\xd3'*12
        expectedAccessor=bytearray(b'\xd7'*16)
        if notify:expectedAccessor[2:4]=b'\0\0'
        assert accessor==expectedAccessor and event==((1,(0xa5000000|n)|0x101,args[2],0xd7d7) if notify else ())
        accepted+=handled;range_errors+=overflow and (target or args[0]==2);notifications+=notify;warning_count+=warnings
    assert at==len(reference) and closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED BOUNDED TEAM-SPAWN KEYVALUE AND TRANSFER',cases_per_run=len(rows),accepted_keys=accepted,range_error_cases=range_errors,notification_calls=notifications,ignored_bounds_warnings=warning_count,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual derived override/base handler/field parser/compare/strchr/decimal conversion/locale wrapper/base Spawn/ChangeTeam execute intact. Team/disabled writes and decimal answers are not supplied services. Full raw entity guards precede two identity pointer normalizations.',
        'Actual base and derived metadata initializers execute. Supplied services: two atexit registrations; ten unrelated output-name registrations returning null (these fields are not parsed); errno storage; notification accessor; ignored-bounds warning sink. Not a complete descriptor-service or engine lifetime implementation.',
        'Explicit single-byte C locale from installed static data and explicit empty debug filter. Writable keys are separate disposable buffers. Only TeamNum/StartDisabled and declared unknown/non-key names plus ignored mins/maxs are covered. Other key types, debug printing and bounds-with-suffix are excluded.',
        'Null model/targetname in base Spawn. Authored benchmark pair0/0 tested, but actual constructor, player override, creation order, owner list/serial/string lifetime and editor integration remain unverified. x64 runs owned code with no original engine.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
