"""Actual server-limit/builtin sv_pure setter prerequisite, not whole map load."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_game_server_global_reference import authenticate as server_authenticate
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-engine-connect4/verify-smdu4y80/results.json';PIN='c2fac51bcb041efc2dfc8366dc871936aa4b4c4fc1edecf733d9a25273fbf03f'
VALUES=['0','1','2','3','-2','','text','+2',' 1tail','0x2','0001','2.9','2147483648','-2147483649','0','2']
REPORT=dict(passed=True,states=155,limit_sets=138,pure_sets=16)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def oracle():
    out=bytearray();step=limit=mode=error=0
    def snapshot(events=[]):
        nonlocal step,out
        out+=struct.pack('<IiiiI',step,limit,mode,error,len(events));step+=1
        for tag,value in events:out+=struct.pack('<Ii',tag,value)
    snapshot()
    for n in [-2147483648,-65,-1,0,1,2,63,64,65,2147483647]+list(range(1,65))+list(range(64,0,-1)):
        limit=max(1,min(64,n));snapshot()
    for text in VALUES:
        match=re.match(r'^[\t\n\v\f\r ]*([+-]?\d+)',text);number=int(match[1]) if match else 0
        if number>2147483647:number=2147483647;error=34
        if number< -2147483648:number=-2147483648;error=34
        assert number!=-1
        if number not in (0,1,2):event=(3,0)
        elif number==mode:event=(1,mode)
        else:mode=number;event=(2,mode)
        snapshot([(0,0),event,(0,0)])
    assert step==155
    return bytes(out)
def authenticate(run):
    original=server_authenticate(run)
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-caller-controls.local.txt',[
      ('whole client limit setter',0x1012da80,0x1012daae),('whole primary client limit getter',0x1012dbe0,0x1012dbe7),
      ('whole sv_pure callback',0x1011cda0,0x1011ce6b),('whole builtin command initializer',0x1030b420,0x1030b449),
      ('whole builtin cleanup',0x10316830,0x1031683a),('whole command constructor',0x1024e780,0x1024e819),
      ('whole command retirement',0x1024e8b0,0x1024e8b7),('whole command Dispatch',0x1024e8c0,0x1024e8ff),
      ('whole argument constructor',0x1024f390,0x1024f3ca),('whole actual tokenizer',0x1024f6f0,0x1024f879),
      ('whole default separator table builder',0x1025b550,0x1025b592)])
    assert im.string(0x1035114c)=="{}()':"
    transfer(im,0x1024f3ad,0x1025b550)
    assert im.word(0x10348664+20)==0x1012dbe0 and im.word(0x103b6ce4+56)==0x1024e8c0
    assert im.string(0x10348b80)=='sv_pure' and im.word(0x1030b42a)==0x1011cda0
    transfer(im,0x1030b438,0x1024e780);transfer(im,0x10316835,0x1024e8b0)
    msg=imported_service(im,0x1031a4d8);assert msg['symbol']=='Msg'
    return dict(server=original,spans=spans,msg=msg,scope='fresh constructed server/two-argument builtin setter;query -1/client-connected/restart branches not admitted;not whole map helper')
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in r['builds'].values():protected[b['executable']]=b['sha256']
    def visit(path):
        p=Path(path).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.h','.cpp'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['source_map_whitelist_controls_candidate.h','probe_map_whitelist_controls.cpp','build_map_whitelist_controls.cmd','verify_map_whitelist_controls.py']:visit(ROOT/'work'/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll']:
        shutil.copyfile(GAME/name,libs/name);protected[str(GAME/name)]=protected[str(libs/name)]=sha(GAME/name)
    want=oracle();(run/'expected.bin').write_bytes(want)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_map_whitelist_controls.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'map_whitelist_controls_{arch}.exe';digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
        (run/f'{arch}-imports.local.txt').write_text(imports);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll'])
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(wire)],cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout[-1800:],p.stderr)
            report=json.loads(p.stdout.strip().splitlines()[-1]);assert report==REPORT
            actual=wire.read_bytes()
            if actual!=want:raise AssertionError((arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
            runs.append(dict(architecture=arch,repeat=repeat,bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}:155states138limits16purecommands',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for b in builds.values():assert sha(b['executable'])==b['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_CONSTRUCTED_SERVER_LIMITS_AND_REGISTERED_PURE_SETTER',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,expected=dict(**REPORT,bytes=len(want),sha256=hashlib.sha256(want).hexdigest()),guarded_inputs=protected,evidence=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['genuine server constructor,captured cleanup,primary virtual getter and actual clamp setter;all constructed server/backing bytes preserved outside limit;native composes owned server storage with fullwidth borrowed controls/node',
      'genuine sv_pure static initializer,public registration/case lookup,actual tokenizer and actual ConCommand Dispatch/callback consume copied arguments;real tier0 Msg executes and hardware observer records diagnostic identities/arguments without replacing callee returns;native reuses command tokenizer,decimal parser and common registration protocol',
      'independent Python predicts every state and diagnostic,including retained integer range error;complete original command/argument/server and final engine image checks,selected storage cleanup,code/provider guards;fresh strict x86/x64 zero warnings repeated twice each;native no original runtime inputs/imports'],
      limitations=['only fresh-server state below2 and two-argument setters whose parsed value is not -1;query/live-client/restart paths,general command dispatcher policy and full native ICvar/ConCommand ABI remain unverified',
      'not actual whole map-name whitelist helper,filesystem tracking/startup selection,timer/log/CRC composition,full native CGameServer/map/entity/world/editor workflows'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
