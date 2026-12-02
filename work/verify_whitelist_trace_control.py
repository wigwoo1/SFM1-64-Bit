"""Genuine sv_pure_trace/public registration/string lifetime versus owned x64."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-policy3/verify-e5gboblz/results.json'
PIN='77b85942e17addfc5a25614cf514ff0f7027ae97266f67fe156028a58ee8e344'
REPORT=dict(passed=True,states=24,sets=18)
REQUESTS=['0','1','2','-1','0','1.5','-0.5','16777217','2147483647','-2147483648','2147483648','-2147483649','0','0','12.5','x','0']
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*v):return struct.pack('<'+'I'*len(v),*v)
def f32(v):return struct.unpack('<f',struct.pack('<f',v))[0]

def oracle():
    out=bytearray();phase=registry=0;capacity=0;backing=bytearray();integer=0;number=0.0;step=0
    def snapshot():
        nonlocal step,out
        active=registry==1;nodes=[1,2] if active else [] if registry==3 else [2]
        out+=uint(step,int(active),int(active),0,0,phase,registry,active,1 if active else 0xffffffff,phase!=0 and registry==0,len(nodes),*nodes,0x80000 if phase else 0,phase==1 and integer>0)
        out+=struct.pack('<ifI',integer,number,capacity)
        if phase==1:out+=backing
        step+=1
    def set_value(value):
        nonlocal capacity,backing,integer,number
        number=f32(float(value) if value!='x' else 0)
        integer=int(number) if -2147483648<=number<2147483648 else -2147483648
        source=value.encode()+b'\0'
        if len(source)>capacity:capacity=len(source);backing=bytearray([0xa5]*capacity)
        backing[:len(source)]=source
    snapshot();phase=1;set_value('0');snapshot();set_value('1');snapshot();registry=1;snapshot()
    for value in REQUESTS:set_value(value);snapshot()
    registry=2;snapshot();phase=2;backing.clear();snapshot();registry=3;snapshot();assert step==24
    return bytes(out)

def authenticate(run):
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-trace-control.local.txt',[
      ('whole genuine trace initializer',0x1030b480,0x1030b4aa),('whole captured trace cleanup',0x10316850,0x1031685a),
      ('whole four-argument constructor',0x1024fce0,0x1024fd4a),('whole control creation',0x1024f990,0x1024fb04),
      ('whole string setter',0x1024ea70,0x1024ebb6),('whole actual control destructor',0x1024f880,0x1024f8b7),
      ('whole public engine registration',0x101ce440,0x101ce45b),('whole public engine unregistration',0x101ce460,0x101ce46f)])
    assert im.string(0x10348c24)=='sv_pure_trace' and im.string(0x1031ebfc)=='0'
    assert im.string(0x10348c38)=='If set to 1, the server will print a message whenever a client is verifying a CRC for a file.'
    transfer(im,0x1030b499,0x1024fce0);transfer(im,0x10316855,0x1024f880)
    assert im.word(0x103b6efc+12*4)==0x1024ea70
    return dict(spans=spans,control_object='0x10621810',parent_field='0x1062182c',flags='0x80000',scope='actual constructed/registered control,real provider and whole string setters/cleanup;not full map-name helper or filesystem binding')

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for build in prior['builds'].values():protected[build['executable']]=build['sha256']
    def visit(p):
        p=Path(p).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.h','.cpp'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['source_whitelist_trace_control_candidate.h','probe_whitelist_trace_control.cpp','build_whitelist_trace_control.cmd','verify_whitelist_trace_control.py']:visit(ROOT/'work'/name)
    for name in ['engine.dll','tier0.dll','vstdlib.dll']:protected[str(GAME/name)]=sha(GAME/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll']:shutil.copyfile(GAME/name,libs/name);protected[str(libs/name)]=sha(GAME/name)
    want=oracle();(run/'expected.bin').write_bytes(want)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_whitelist_trace_control.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('whitelist_trace_control_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
        (run/(arch+'-imports.local.txt')).write_text(imports);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll'])
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(wire)]
            p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000)
            (run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==REPORT;actual=wire.read_bytes()
            if actual!=want:raise AssertionError((arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
            if arch=='x64':assert actual==(run/f'x86-{repeat}.bin').read_bytes()
            runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}:24states18setters/public registration/real control retirement',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for b in builds.values():assert sha(b['executable'])==b['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_REAL_WHITELIST_TRACE_CONTROL_PUBLIC_REGISTRATION_AND_NATIVE64_OWNERSHIP',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(states=24,sets=18,bytes=len(want),sha256=hashlib.sha256(want).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['genuine constructor/parent/default/flags/help/pending list,whole engine public registration,real normally connected VEngineCvar007,whole string setters and captured destructor execute;no chosen control integers/parent or success registration stubs',
      'all88 original control bytes and retained actual payload/capacity/tails checked against requested-state model;independent Python predicts complete shared output including typed/case lookup,full list order,module flag/pending state,numeric rounding,strictpositive spew condition and cleanup',
      'native composes existing string control,common registry and startup/shutdown protocol;new named ops admits tested flag80000 without modifying frozen flags0 adapter;actual native control/value/registry/payload fullwidth,no original runtime inputs/imports;native retirement releases actual payload vector backing',
      'selected allocations balance,original engine bytes outside exact control/declared borrowed console/fallback access bindings unchanged;original/provider code unchanged;original installation read-only,no app/process/GUI interaction;fresh strict builds zero warnings twiceeach and543editor dependencies unchanged'],
      limitations=['one unique trace control,one actual provider slot,empty queued setters/callback lists,no aliases/reentry/concurrency/allocation failures;native typed value lookup is not complete ICvar ABI or generic variable payload redesign',
      'actual map-name1011CF50/timer/log/filesystem10643F20 acquisition and original tracking-enable startup policy,complete native CGameServer/map/entity/world/editor workflows remain separate pending gates'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))

if __name__=='__main__':main(sys.argv[1])
