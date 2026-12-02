"""Real filesystem CRC enumeration/callback/cache with independent native disk work."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile,zlib
from datetime import datetime,timezone
from pathlib import Path
from verify_pure_whitelist_rules import authenticate as authenticate_rules,input_bytes
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-files2/verify-f3l4x6f5/results.json'
PIN='cc1e859fb6b2c94f9c8d2b7ae0ea04c1dfb2dce53d5382f10c273421738e1928'
REPORT=dict(passed=True,profiles=3,states=22)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return uint(len(b))+b
def norm(s):return s.replace('/','\\').lower()

def fixtures():
    cases=[];files={}
    for p in range(3):
        prefix=f'p{p}/'
        a=[('exact/one.bin','check_crc'),('exact/empty.bin','check_crc'),('exact/.dotfile','check_crc'),('dir/*.*','check_crc'),('tree/...','allow_from_disk+check_crc'),('no_crc/*.*','allow_from_disk')]
        b=[('tree/deny.bin','from_steam'),('tree/deep/*.*','allow_from_disk'),('tree/deep/keep.bin','check_crc'),('missing.bin','check_crc')]
        c=[('future/*.*','check_crc')]
        sizes={'exact/one.bin':9,'exact/empty.bin':0,'exact/.dotfile':23,'dir/root.bin':32767,'dir/nodot':13,'dir/.dotfile':11,'dir/nested/excluded.bin':19,'tree/base.bin':32768,'tree/deep/child.bin':32769,'tree/deep/keep.bin':65536,'tree/deep/nested/last.bin':65537,'tree/deny.bin':17,'tree/.dotdir/excluded.bin':15,'no_crc/file.bin':29,'future/new.bin':31}
        for index,(name,size) in enumerate(sizes.items()):files[prefix+name]=bytes(((i*37+index*19+p*13)^(i>>8))&255 for i in range(size))
        names=list(sizes)+['missing.bin','other.bin']
        queries=[prefix+name for name in names]+[(prefix+name).upper() for name in names]+[(prefix+name).replace('/','\\') for name in names]+[prefix+f'missing/{i:03}.dat' for i in range(100)]
        cases.append(dict(batches=[[(prefix+k,v,1) for k,v in rows] for rows in [a,b,c]],queries=queries))
    return cases,files

def oracle(cases,files):
    output=bytearray();cached={};frames=[];all_queries=[];total_hashes=total_considered=0
    def query(queries):return uint(len(queries))+b''.join(uint(norm(q) in cached,cached.get(norm(q),0x9e3779b9)) for q in queries)
    normalized_files={norm(k):v for k,v in files.items()}
    for profile,case in enumerate(cases):
        records=[];sequence=0;mode=0;all_queries+=case['queries']
        for phase in range(7):
            calls=[];considered=[];hashes=0
            if phase in [1,5]:
                batches=case['batches'][:2] if phase==1 else [case['batches'][2]]
                for rows in batches:
                    for name,value,_ in rows:
                        path=norm(name);at=path.rfind('\\');base=path[at+1:];category=1 if base=='...' else 2 if base=='*.*' else 0
                        key=path[:at+1] if category else path;tokens=value.lower().split('+');disk=int('allow_from_disk' in tokens);crc=int('check_crc' in tokens)
                        if 'from_steam' in tokens:disk=crc=0
                        records.append(dict(category=category,key=key,sequence=sequence,disk=disk,crc=crc));sequence+=1
            if phase==4:records=[];mode=1
            if phase in [1,2,3,4,5]:
                def selected(filename):
                    directory=filename[:filename.rfind('\\')+1] if '\\' in filename else ''
                    candidates=[r for r in records if (r['category']==0 and r['key']==filename) or (r['category']==2 and directory==r['key']) or (r['category']==1 and directory.startswith(r['key']))]
                    return bool(not mode and candidates and max(candidates,key=lambda r:r['sequence'])['crc'])
                order={0:0,2:1,1:2}
                for r in sorted(records,key=lambda r:(order[r['category']],r['key'])):
                    if not r['crc']:continue
                    request_mode=order[r['category']];calls.append((r['key'],request_mode))
                    for filename,data in normalized_files.items():
                        if request_mode==0:admitted=filename==r['key'] and not filename.rsplit('\\',1)[-1].startswith('.')
                        else:
                            relative=filename[len(r['key']):] if filename.startswith(r['key']) else None
                            admitted=relative is not None and not any(part.startswith('.') for part in relative.split('\\')) and (request_mode==2 or '\\' not in relative)
                        if not admitted:continue
                        considered.append(filename)
                        if (profile>0 or phase>=2) and selected(filename) and filename not in cached:cached[filename]=zlib.crc32(data);hashes+=1
            if phase==6:records=[];sequence=mode=0
            ordered=sorted(records,key=lambda r:(r['category'],r['key']))
            output+=uint(profile,phase,0,sequence,mode,len(ordered))
            for r in ordered:output+=uint(r['category'])+text(r['key'])+uint(r['sequence'],r['disk'],r['crc'])
            output+=query(case['queries'])+uint(len(calls))
            for name,request_mode in calls:output+=text(name)+uint(request_mode)
            output+=uint(len(considered))+b''.join(text(s) for s in sorted(considered))+uint(hashes)
            frames.append(dict(profile=profile,phase=phase,cached=len(cached),requests=calls,considered=sorted(considered),hashes=hashes));total_hashes+=hashes;total_considered+=len(considered)
    output+=uint(3,0)+query(all_queries)
    return bytes(output),dict(frames=frames,actual_hashes=total_hashes,callback_considerations=total_considered,cached=len(cached),queries=sum(len(c['queries'])*8 for c in cases))

def authenticate(run):
    rules=authenticate_rules(run)
    im,engine=verify_installed_ranges(GAME/'engine.dll',run/'whole-crc-engine.local.txt',[
      ('whole CRC tree driver',0x101b3360,0x101b338a),('whole CRC tree worker',0x101b30c0,0x101b3127),
      ('whole effective CRC callback',0x101b3540,0x101b3569),('whole embedded interface release',0x101b35e0,0x101b35ff)])
    assert [im.word(a) for a in [0x1035e698,0x1035e69c,0x1035e6a4,0x1035e6a8]]==[0x101b3500,0x101b35e0,0x101b3540,0x101b35e0]
    fs,spans=verify_installed_ranges(GAME/'filesystem_stdio.dll',run/'whole-crc-filesystem.local.txt',[
      ('whole normally registered filesystem initializer',0x10044ce0,0x10044d13),('whole filesystem getter',0x10014b80,0x10014b86),
      ('whole checksum cache/enumeration entry',0x10011010,0x100111b9),('whole synchronous enumeration/callback worker',0x10010ca0,0x10010feb),
      ('whole actual file checksum worker',0x100183e0,0x10018521),('whole cached CRC query worker',0x1001b6b0,0x1001b6e0),
      ('whole cached CRC query adapter',0x100019d0,0x100019df),('whole flag getter',0x10017610,0x10017614),('whole flag setter',0x10001a30,0x10001a3d),
      ('whole one-time tracking enable',0x100019e0,0x10001a1b),('whole open-tracking admission',0x100017a0,0x10001860),
      ('whole tracker constructor',0x1001ac80,0x1001acf1),('whole populated tracker destructor',0x1001b2c0,0x1001b32a),
      ('whole base filesystem destructor',0x10010290,0x100103c7),('whole registered filesystem destruction',0x100453e0,0x100453fe)])
    for at,target in [(0x10044ce5,0x1000ff70),(0x10011117,0x10010ca0),(0x10010e74,0x10010ca0),(0x100102fe,0x1001b2c0),(0x100453f9,0x10010290)]:transfer(fs,at,target)
    for offset,target in [(0x178,0x100019e0),(0x184,0x10011010),(0x188,0x100019d0),(0x190,0x10017610),(0x194,0x10001a30)]:assert fs.word(0x10048074+offset)==target
    assert fs.string(0x100479e0)=='*.*' and fs.string(0x10046584)=='rb'
    return dict(rules=rules,engine=engine,filesystem=spans,callback_ownership='genuine owner-embedded query/release interface;cache call synchronous,no owner retention;runtime refcount1 before/after,owner can retire before cached queries and populated provider retirement',scope='single directory-backed GAME path,three enumeration modes,real bytes/CRC/query/idempotence/flags/populated tracker retirement;whole map wrapper and generic filesystem ABI remain unverified')

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for item in prior['builds'].values():protected[item['executable']]=item['sha256']
    def visit(p):
        p=Path(p).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ['.h','.cpp']:
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['source_pure_whitelist_crc_candidate.h','probe_pure_whitelist_crc.cpp','build_pure_whitelist_crc.cmd','verify_pure_whitelist_crc.py']:visit(ROOT/'work'/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','filesystem_stdio.dll','tier0.dll','vstdlib.dll']:
        p=libs/name;shutil.copyfile(GAME/name,p);protected[str(p)]=sha(GAME/name)
    cases,data=fixtures();fixture=run/'fixture.bin';fixture.write_bytes(input_bytes(cases));protected[str(fixture)]=sha(fixture);want,details=oracle(cases,data);(run/'expected.bin').write_bytes(want);(run/'expected-frames.local.json').write_text(json.dumps(details,indent=2)+'\n')
    files=run/'disposable-files';files.mkdir();alive=files/'alive.txt';alive.write_bytes(b'borrowed filesystem alive\n');protected[str(alive)]=sha(alive)
    for name,bytes_ in data.items():
        p=files/name;assert p.resolve().is_relative_to(files.resolve());p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(bytes_);protected[str(p)]=sha(p)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_pure_whitelist_crc.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('pure_whitelist_crc_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'filesystem_stdio.dll',b'tier0.dll',b'vstdlib.dll'])
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(fixture),str(wire),str(files)]
            p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==REPORT;actual=wire.read_bytes()
            if actual!=want:raise AssertionError((arch,repeat,'CRC/cache/request/callback/state mismatch',len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
            if arch=='x86':assert Path(str(wire)+'.lifetime').read_bytes()==uint(1,1,1)
            else:assert actual==(run/f'x86-{repeat}.bin').read_bytes()
            runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}: 22states,{details["actual_hashes"]}real hashes,{details["queries"]}queries,callback/flag/retirement lifetimes',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for item in builds.values():assert sha(item['executable'])==item['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_REAL_FILESYSTEM_WHITELIST_CHECKSUM_CACHE_AND_NATIVE64_DISK_WORK',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(bytes=len(want),sha256=hashlib.sha256(want).hexdigest(),actual_hashes=details['actual_hashes'],callback_considerations=details['callback_considerations'],cached=details['cached'],queries=details['queries'],states=22),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole actual engine checksum driver,three original filesystem enumeration modes,live embedded whitelist CRC callback and original real file checksum/cache/query execute intact;native performs real filesystem traversal and disk CRC32;Python zlib expected bytes independent',
      'case/slash cache queries,zero-byte and32KiBboundary/multiple-chunk file checksums,directory-only versus recursive paths,hidden-dot exclusions,effective override/noCRC/allmode filtering,cache persistence across repeat/owner retirement,miss output preservation;request order and callback multiset plus actual checksum-worker call counts independently checked',
      'actual tracking starts unconfigured at-1:enumeration/callbacks run but checksum cache stays empty;genuine public filesystem178 EnableWhitelistFileTracking(true) executes once,then real checksum work begins;native preserves this explicit configuration requirement,not default-enabled caching;flag getter/setter roundtrip0/1/7/highbit/allbits/0 with no forced field/control answers',
      'cache callers refcount1 retained throughout synchronous use;cached data survives original rule owner retirement without dangling callbacks;real normal module unload enters POPULATED tracker destructor,returns with owned pointer/capacity/count fields cleared and unmaps provider;native cache releases all entries',
      'native owned map/checksum/key/root/context fullwidth;all selected guarded whitelist/CRT allocations/redzones/poison balanced,whole engine bytes outside real CRT/NIL unchanged even after provider teardown;provider and engine code unchanged before normal unload;original files read-only,disposable data unchanged',
      'fresh strict x86/x64builds zero warnings,twiceeach,PE32/PE32+/KERNEL32only,native nooriginalruntimeinputs/imports;prior protectedartifacts/543editordependenciesunchanged,no editor rebuild/runtime test or SFM application interaction'],
      limitations=['single directory-backed GAME path,ordinary ASCII relative paths and successful serialized reads,no reparse points;multi-root/VPK/Steam/pathID-null policies,races/failed reads/OSenumeration errors,checksum invalidation/unverified queues/complete CFileTracker internals/concurrency not reproduced',
      'callback consideration order is compared as a multiset;request dispatch order,public cached values and actual read counts compared exactly;general enumeration ordering outside this commutative single-root profile not claimed',
      'native cache/index/key storage uses actual standard native heap,not an original memory layout;native metadata guard checks do not instrument every STL heap allocation or claim whole-provider allocator ABI equivalence',
      'complete map-name1011CF50,actual ConVar1062182C/time/log/client/pure-command/engineConnect lifetimes and full native CGameServer/map/entity/world/editor workflows remain incomplete;effective disk-allow/all-mode and absolute lookup still separate gates'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))

if __name__=='__main__':main(sys.argv[1])
