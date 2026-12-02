"""Bounded genuine startup owners and independent native64 reporting metadata.

Private original inputs/evidence stay on D:,never packaged or editor-integrated.
"""
import hashlib,json,os,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whole-search-startup6/verify-uof6mofu/results.json'
PIN='45079b786da47389cedb1a4b7647443693bff54c7438bebb0ba145aa384e0d06'
FILES=('source_startup_reporting_ledger_candidate.h','probe_startup_owner_preflight.cpp','build_startup_owner_preflight.cmd','verify_startup_owner_preflight.py')
OPERATIONS=[(True,0,'StartA','EndA'),(True,0,'StartB','EndB'),(False,0,'','EndA'),(False,0,'','EndB'),(True,2,'StartC','EndC'),(False,2,'','endc'),(False,1,'','Missing'),(False,0,'','Unknown'),(False,0,'','EndA'),(True,1,'StartD','EndD'),(True,3,'StartE','EndE'),(False,3,'','EndE'),(False,1,'','EndD')]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def u(*values):return struct.pack('<'+'I'*len(values),*(v&0xffffffff for v in values))
def text(value):b=value.encode('ascii');return u(len(b))+b
def oracle():
    phases=[[] for _ in range(4)];wire=bytearray()
    def snapshot(step):
        wire.extend(u(step))
        for phase in phases:
            wire.extend(u(len(phase)))
            for start,end,count,ordinal,error in phase:wire.extend(text(start)+text(end)+u(count,ordinal,error))
    snapshot(0)
    for step,(begin,phase,start,end) in enumerate(OPERATIONS,1):
        records=phases[phase]
        if begin:records.insert(0,[start,end,1,len(records),0])
        else:
            active=next((row for row in records if row[2]!=0),None)
            if active is not None and active[1].lower()!=end.lower():active[4]=1
            match=next((row for row in records if row[1].lower()==end.lower()),None)
            if match is not None:match[2]-=1
        snapshot(step)
    phases=[[] for _ in range(4)];snapshot(len(OPERATIONS)+1)
    return bytes(wire)
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN
    prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for row in prior['builds'].values():protected[row['executable']]=row['sha256']
    for row in prior['runs']:
        for field in ('report','wire','cache_wire'):protected[row[field]]=row[field+'_sha256']
    def visit(path):
        path=Path(path).resolve();key=str(path)
        if key in protected:return
        protected[key]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/name)
        if path.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                if (path.parent/(name+'.py')).exists():visit(path.parent/(name+'.py'))
    for name in FILES:visit(ROOT/'work'/name)
    for path,digest in protected.items():assert sha(path)==digest,path
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'owners-reference.local.txt',[
        ('complete actual app global ctor',0x10307580,0x10307596),('complete actual app ctor',0x10083de0,0x10083f46),
        ('complete actual app Activate',0x100839b0,0x100839ec),('complete actual client interface availability',0x10083770,0x10083912),
        ('complete actual app dtor',0x10083d10,0x10083dd8),('complete actual app exit callback',0x10314da0,0x10314daa),
        ('complete reporting global ctor',0x10310e50,0x10310e98),('complete reporting begin wrapper',0x101d4e60,0x101d4e8c),
        ('complete reporting begin',0x101d4dc0,0x101d4e5a),('complete reporting close wrapper',0x101d4cc0,0x101d4cd7),
        ('complete reporting close',0x101d4be0,0x101d4cb1),('complete reporting destructor',0x101d4ce0,0x101d4db3),
        ('complete reporting exit callback',0x10318b70,0x10318b7a),('complete actual report pointer vector grow',0x100f7330,0x100f73c0)])
    for at,target in [(0x10307585,0x10083de0),(0x1030758f,0x102de494),(0x10314da5,0x10083d10),
                      (0x10310e91,0x102de494),(0x10318b75,0x101d4ce0),(0x101d4e75,0x101d4dc0),
                      (0x101d4cd0,0x101d4be0),(0x101d4e1b,0x100f7330),(0x100839cd,0x10083770)]:transfer(engine,at,target)
    services={0x1031a3e8:('steam_api.dll','SteamAPI_RegisterCallback'),0x1031a3e4:('steam_api.dll','SteamAPI_UnregisterCallback'),0x1031a3dc:('steam_api.dll','SteamAPI_InitSafe'),0x1031a3d8:('steam_api.dll','SteamAPI_Shutdown'),0x1031a3d4:('steam_api.dll','SteamClient'),0x1031a454:('tier0.dll','COM_TimestampedLog'),0x1031a4d8:('tier0.dll','Msg')}
    for address,(module,name) in services.items():assert imported_service(engine,address)==dict(module=module,symbol=name,iat_va=hex(address))
    formats={hex(a):engine.string(a) for a in (0x10362e20,0x10362e48,0x10362e6c)}
    libs=run/'providers';libs.mkdir();pending=['engine.dll','tier0.dll','vstdlib.dll','steam_api.dll'];seen=set();copied=[]
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        target=libs/name;shutil.copyfile(source,target);protected[str(source)]=protected[str(target)]=sha(target);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout
        pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            address=engine.base+first+i*4
            if module.lower() in ('kernel32.dll','steam_api.dll') or address in (0x1031a454,0x1031a4d8):imports.append(imported_service(engine,address))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(row["iat_va"],16):x} {row["module"]} {row["symbol"]}\n' for row in imports));protected[str(import_file)]=sha(import_file)
    expected=oracle();expected_file=run/'oracle-wire.bin';expected_file.write_bytes(expected);protected[str(expected_file)]=sha(expected_file)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_startup_owner_preflight.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300)
    (run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('startup_owner_preflight_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
        (run/(arch+'-imports.local.txt')).write_text(listing);direct=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(direct)=={'kernel32.dll'},direct
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=direct)
        for repeat in range(2):
            current=run/f'{arch}-repeat{repeat}';current.mkdir();wire=current/'wire.bin';report=current/'actual.local.json'
            env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)}
            args=[str(libs/'engine.dll'),str(libs),str(import_file)] if arch=='x86' else ['-','-','-']
            p=subprocess.run([str(exe),*args,str(wire),str(report)],capture_output=True,text=True,cwd=current,env=env,input='',timeout=90,creationflags=0x08000000)
            (current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr)
            assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            lines=p.stdout.splitlines();assert lines and json.loads(lines[-1])==dict(passed=True,ledger_states=15),(p.stdout,p.stderr)
            # Genuine Msg diagnostics precede the final owned JSON. Admit only
            # the exact independently selected empty/unknown/unbalanced cases.
            wanted=[] if arch=='x64' else [(formats['0x10362e48']%'Missing'),(formats['0x10362e20']%'Unknown'),(formats['0x10362e6c']%('StartA','EndA'))]
            assert '\n'.join(lines[:-1])+('\n' if len(lines)>1 else '')==''.join(wanted),(lines,wanted)
            if arch=='x64':assert not p.stderr,p.stderr
            else:assert all(re.fullmatch(r'\[S_API FAIL\] SteamAPI_Init\(\) failed; unable to locate a running instance of Steam, or a local steamclient.dll\.',line) for line in p.stderr.splitlines()),p.stderr
            data=json.loads(report.read_text());base=dict(passed=True,ledger_states=15,native=arch=='x64')
            if arch=='x64':base.update(original_runtime_required=False)
            else:base.update(app_callbacks_registered=6,app_callbacks_removed=6,actual_steam_init_false=True,cached_retry=True,selected_owners_retired=True,full_private_image_predicted=True,private_image_unmapped=True)
            assert data==base,data
            assert wire.read_bytes()==expected,('independent ledger wire differs',arch,repeat)
            assert not list(current.rglob('steam_appid.txt'))
            runs.append(dict(architecture=arch,repeat=repeat,wire=str(wire),wire_sha256=sha(wire),report=str(report),report_sha256=sha(report),ledger_states=15));print(f'PASS {arch} repeat{repeat}:15 independently predicted reporting states and declared lifetimes',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    for row in builds.values():assert sha(row['executable'])==row['sha256']
    result=dict(status='VERIFIED_BOUNDED_STARTUP_OWNERS_AND_NATIVE_REPORTING_LEDGER',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,spans=spans,service_identities={hex(k):dict(module=v[0],symbol=v[1]) for k,v in services.items()},copied_import_closure=sorted(copied),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['actual complete original global app ctor registers6genuine callbacks;Activate observes genuine unavailable SteamAPI_InitSafe/SteamClient and cached second call;actual destructor shuts down and removes6callbacks before engine unmap',
        'actual complete reporting ctor/begin/close/destructor;four phases/five28byte records/four real vector backings,entire96byte ledger reset,guards/selected ownership retirement,whole private image predicted except genuine14OS critical sections',
        'native64 reporting ledger uses owned labels/stable fullwidth records;15states per run match independent Python and original,including order error/case-insensitive close/empty phase/unknown label/repeated close negative count;RAII clear retires records/backing'],
        boundaries=['original x86 app reference only;native candidate implements reporting metadata,not Steam integration/logging/full startup;actual API available-success profile not executed',
        'test-only original atexit registration capture runs real registered destructors;no normal complete DLL bootstrap,provider heaps/writable images not fully predicted;original engine/tier0/vstdlib/Steam executable sections unchanged',
        'whole public startup-info/outer10152880 and native whole search/editor integration remain UNVERIFIED;no original SFM process/control or installation writes'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(protected),runs=len(runs),builds=builds),indent=2))
if __name__=='__main__':main(sys.argv[1])
