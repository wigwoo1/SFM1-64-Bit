"""WORK IN PROGRESS: strict complete map orchestration comparison.

Currently stops on a real disabled-tracking reference crash; enabled-tracking
native checksum/callback equality also fails. No accepted complete gate receipt.
Do not weaken comparisons or silently substitute the standalone single-root FS.
Original reference bootstrap only;no native whole-startup/editor claim.
"""
import hashlib,json,ntpath,os,re,shutil,struct,subprocess,sys,tempfile,winreg
from datetime import datetime,timezone
from pathlib import Path
from verify_whole_search_startup_reference import fixtures as seed_fixtures,oracle as search_oracle,canon,file_tree,Reader,u,text
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from verify_engine_connect_reference import authenticate,MODULES
from verify_addon_list_maintenance import block,scalar,input_text,saved_text
from verify_engine_keyvalues_buffer import TOKEN
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-elapsed1/verify-wfpjzwxm/results.json';PIN='af78b350e77c682f00267fcc5d02be5e556745114ccd17e9660ffa1aaacb3d14'
FILES=('source_map_whitelist_candidate.h','probe_map_whitelist_native.cpp','map_whitelist_composition_test_fixture.h','probe_whole_map_whitelist_reference.cpp','build_whole_map_whitelist_reference.cmd','verify_whole_map_whitelist_reference.py')

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def fixtures(root,profile):
    initial,expected,_=seed_fixtures(root,0);mod=root/'game/mod';base=root/'game/base';kind='multiplayer_only' if profile==1 else 'singleplayer_only'
    game=block('GameInfo',[scalar('type',kind),block('FileSystem',[block('SearchPaths',[scalar('Game',mod.as_posix()),scalar('Game',base.as_posix())])])])
    source=input_text(game);(mod/'gameinfo.txt').write_bytes(source);initial['game/mod/gameinfo.txt']=source;expected['game/mod/gameinfo.txt']=source
    if profile>=2:expected['game/mod/addonlist.txt']=initial['game/mod/addonlist.txt']
    seed=block('AddonList',[scalar('Alpha','1')]);docs=[]
    if profile<2:docs=[(source,game),(initial['game/mod/addonlist.txt'],seed),(initial['game/mod/addonlist.txt'],seed)]
    if profile!=3:docs.extend([(source,game),(source,game)])
    history=bytearray(32768);frames=[(0,None)]*64
    def frame(node,depth=0):
        i=depth*2;frames[i]=(1,node['key']);frames[i+1]=(2,None)
        for child in node['children']:
            frames[i+1]=(1,child['key'])
            if child['kind']==0:frames[i+1]=(2,None);frame(child,depth+1)
    for body,tree in docs:
        for match in TOKEN.finditer(body.decode('ascii')):
            if match.group(0).startswith('//'):continue
            token=next(v for v in match.groups() if v is not None).encode('ascii');history[:len(token)+1]=token+b'\0'
        frame(tree)
    parser=bytes(history)+b''.join(u(kind)+(text(name) if kind==1 else b'') for kind,name in frames)+u(3 if profile<2 else 0)
    return expected,parser,source,game
def read_tree(r):
    key=r.text();kind=r.u();value=r.text() if kind==1 else (r.u() if kind in (2,3) else None);return dict(key=key,kind=kind,value=value,children=[read_tree(r) for _ in range(r.u())])
def normalized_tree(n):return dict(key=n['key'],kind=n['kind'],value=n['value'] if n['kind']==1 else None,children=[normalized_tree(c) for c in n['children']])
def check_wire(path,root,profile,current,source,game):
    r=Reader(path);assert r.u()==0 and r.u()==2
    wanted=[('COM_InitFilesystem( m_StartupInfo.m_pInitialMod )','COM_ShutdownFileSystem()',1,1,0),('Steam3Client().Activate()','Steam3Client().Shutdown()',1,0,0)]
    assert [(r.text(),r.text(),r.u(),r.u(),r.u()) for _ in range(2)]==wanted
    assert [r.u() for _ in range(3)]==[0,0,0]
    assert r.u()==int(profile>=2)
    assert r.text()==(source.decode('ascii') if profile<2 else '')
    paths=[canon(r.text()) for _ in range(r.u())];wanted_path=root/('game/mod/gameinfo.txt' if profile<2 else 'missing/gameinfo.txt');assert paths==[canon(str(wanted_path))],paths
    assert r.u()==2
    for index in range(2):
        success=r.u();physical=r.text();body=r.text();reads=r.u();closes=r.u();allocations=r.u();frees=r.u();capacity=r.u();attempts=[(canon(r.text()),r.u()) for _ in range(r.u())];tree=read_tree(r)
        assert success==int(profile!=3) and closes==allocations==frees==success;assert (len(source)+2<=capacity<4096) if success else capacity==0
        assert (canon(physical) if physical else '')==(canon(str(root/'game/mod/gameinfo.txt')) if success else ''),(physical,profile)
        wanted_attempts=([(canon(str(root/'exec/gameinfo.txt')),0)] if profile>=2 else [])+([(canon(str(root/'game/mod/gameinfo.txt')),1)] if profile!=3 else []);assert attempts==wanted_attempts,(profile,index,attempts,wanted_attempts)
        assert body==(source.decode('ascii') if success else '') and reads==success,(profile,index,reads,body)
        assert tree==(normalized_tree(game) if success else dict(key='ModInfo',kind=0,value=None,children=[])),tree
    assert r.u()==int(profile!=3)
    mounts=[(canon(r.text()),r.text(),r.u()) for _ in range(r.u())];mod=root/'game/mod';base=root/'game';logdir=mod if profile<2 else current
    wanted=[]
    if profile==1:wanted.append((canon(str(base/'platform/skins/owned-skin')),'SKIN',1))
    wanted.append((canon(str(logdir)),'LOGDIR',1));assert mounts==wanted,(mounts,wanted)
    assert canon(r.text())==canon(str(logdir)) and canon(r.text())==canon(str(base))
    assert r.u()==int(profile==3)
    diagnostics=[(r.u(),r.text()) for _ in range(r.u())];message=str(root/'missing/gameinfo.txt')+' is missing.\n';assert diagnostics==([(1,message),(3,message)] if profile>=2 else []),diagnostics
    ids=('GAME','MOD','GAMEBIN','CONTENT','CONTENTROOT','GAMEROOT','EXECUTABLE_PATH','DEFAULT_WRITE_PATH','LOGDIR','SKIN')
    if profile<2:_,paths,_=search_oracle(root,0)
    else:paths={key:[] for key in ids};paths['EXECUTABLE_PATH']=[str(root/'exec')];paths['GAME']=[str(mod)] if profile==2 else []
    paths['LOGDIR']=[str(logdir)];paths['SKIN']=[str(base/'platform/skins/owned-skin')] if profile==1 else []
    for key in ids:
        assert r.text()==key;got=[canon(p) for p in r.text().split(';') if p];want=[canon(p) for p in paths[key]];assert got==want,(profile,key,got,want)
    for index,value in enumerate(('mod\n','base\n','alpha\n','keep\n')):
        success=r.u();want=profile<2 or (profile==2 and index in (0,3));assert success==want,(profile,index,success)
        if success:assert r.text()==value
    symbol=r.text();_,_,symbol_wanted=search_oracle(root,0);assert symbol==(symbol_wanted if profile<2 else '')
    counts=[r.u() for _ in range(9)];assert counts==([1]*6+[2,2,1] if profile<2 else [1,0,0,0,0,0,0,0,0]),counts
    assert r.u()==int(profile==2),('preexisting GAME archive lookup profile',profile)
    archive_names=[canon(r.text()) for _ in range(r.u())];assert archive_names==[canon(str(root/'common/keep.vpk'))],archive_names
    assert r.text()==('owned-skin' if profile==1 else '')
    assert r.at==len(r.b),(r.at,len(r.b))
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;p0=json.loads(PRIOR.read_text());protected=dict(p0['guarded_inputs']);protected[str(PRIOR)]=PIN
    for row in p0['builds'].values():protected[row['executable']]=row['sha256']
    for row in p0['runs']:
        for field in ('reference','native','replay'):protected[row[field]]=row[field+'_sha256']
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
    connection=authenticate(run)
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'outer-reference.local.txt',[
        ('whole path separator appender',0x102510f0,0x1025113c),('whole map-name whitelist routine',0x1011cf50,0x1011d1af),('complete startup-info producer',0x101cd830,0x101cd993),('complete outer filesystem initialization',0x10152880,0x10152c66),
        ('complete real LOGDIR helper',0x101526f0,0x10152871),('complete secondary manager getter',0x101ebd20,0x101ebd26),
        ('complete real skin manager action',0x101ec8e0,0x101ec97e),('complete actual HKCU wrapper',0x101cb260,0x101cb286),
        ('complete actual registry read/default-write core',0x101cb0c0,0x101cb1da),('complete language index',0x10192450,0x1019249c),('complete real optimal-buffer filesystem document loader',0x10255320,0x10255474)])
    for at,target in [(0x101cd950,0x101d4e60),(0x101cd95f,0x100839b0),(0x101cd970,0x101d4e60),(0x101cd979,0x10152880),
                      (0x1015294b,0x10172200),(0x1015298a,0x10255320),(0x10152a8e,0x10255320),(0x101ec915,0x101cb260),(0x101cb27c,0x101cb0c0)]:transfer(engine,at,target)
    assert engine.word(0x103616ec+8*4)==0x101cd830 and engine.word(0x1040c988)==0x1036a3f4 and engine.word(0x1036a3f4+7*4)==0x101ec8e0
    assert engine.string(0x10324800)=='game' and engine.string(0x10347864)=='maps' and engine.string(0x10347898)=='pure_server_whitelist.txt'
    assert engine.string(0x10361394)=='-nobreakpad' and engine.string(0x103608c8)=='String'
    libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll','steam_api.dll'];seen=set();copied=[]
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        target=libs/name;shutil.copyfile(source,target);protected[str(source)]=protected[str(target)]=sha(target);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout;pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));kernel=[];extra=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            address=engine.base+first+i*4
            if module.lower()=='kernel32.dll':kernel.append(imported_service(engine,address))
            if module.lower()=='steam_api.dll' or address in (0x1031a454,0x1031a4d8,0x1031a010,0x1031a00c):extra.append(imported_service(engine,address))
            i+=1
        at+=20
    for address,name in [(0x1031a010,'RegCreateKeyExA'),(0x1031a00c,'RegSetValueExA')]:assert imported_service(engine,address)['symbol']==name
    imports=run/'imports.local.txt';imports.write_text(''.join(f'{int(row["iat_va"],16):x} {row["symbol"]}\n' for row in kernel));protected[str(imports)]=sha(imports)
    extras=run/'extra-imports.local.txt';extras.write_text(''.join(f'{int(row["iat_va"],16):x} {row["module"]} {row["symbol"]}\n' for row in extra));protected[str(extras)]=sha(extras)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whole_map_whitelist_reference.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'whole_map_whitelist_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'probe-imports.local.txt').write_text(listing);direct=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(direct)=={'kernel32.dll','advapi32.dll'},direct
    native=run/'map_whitelist_native_x64.exe';native_digest=verify_pe(native,0x8664,0x20b);native_log=(run/'native-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',native_log,re.I),native_log
    native_imports=subprocess.run([str(DUMP),'/nologo','/imports',str(native)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'native-imports.local.txt').write_text(native_imports);assert {n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',native_imports,re.M|re.I)}=={'kernel32.dll'}
    assert not any(name in native.read_bytes().lower() for name in (b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
    runs=[]
    for profile in range(2):
        for repeat in range(2):
            current=run/f'profile{profile}-repeat{repeat}';current.mkdir();root=current/'fixtures';expected,parser,source,game=fixtures(root,profile);combined=map_fixtures(root,expected,parser);combined_file=current/'combined-parser.bin';combined_file.write_bytes(combined);protected[str(combined_file)]=sha(combined_file);oracle_file=current/'parser-oracle.bin';oracle_file.write_bytes(parser);protected[str(oracle_file)]=sha(oracle_file)
            env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[k+'='+v for k,v in env.items()];env_file=current/'environment-input.bin';env_file.write_bytes(u(len(entries))+b''.join(text(s) for s in entries));protected[str(env_file)]=sha(env_file)
            report=current/'actual.local.json';p=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report),str(root),str(imports),str(oracle_file),str(env_file),str(profile),str(extras),str(combined_file)],cwd=current,env=env,capture_output=True,text=True,input='',timeout=120,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(profile,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(passed=True,public_calls=1)
            data=json.loads(report.read_text());assert data==dict(passed=True,public_calls=1,outer_calls=1,profile=profile,nested_status=int(profile>=2),post_load_calls=2,failed_post_load_roots_retained=int(profile==3),full_private_image_predicted=True,private_image_unmapped=True,registry_retired=True,normal_original_environment_shutdown_verified=False),data
            wire=Path(str(report)+'.wire.bin');check_wire(wire,root,profile,current,source,game);assert file_tree(root)==expected
            map_wire=Path(str(report)+'.map.bin');summary,replay=check_map(map_wire,root,profile);replay_file=current/'clock-replay.bin';replay_file.write_bytes(replay);native_wire=current/'native-map.bin'
            n=subprocess.run([str(native),str(root/'game/mod'),str(profile),str(replay_file),str(native_wire)],cwd=current,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(current/'native-stdout.local.txt').write_text(n.stdout);(current/'native-stderr.local.txt').write_text(n.stderr);assert n.returncode==0,(n.returncode,n.stdout,n.stderr);assert native_wire.read_bytes()==map_wire.read_bytes(),(profile,repeat,'native full map wire differs')
            name=Path(str(report)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableOuter_\d+_\d+',name)
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER,name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned registry still present')
            except FileNotFoundError:pass
            cache=Path(str(report)+'.cache.bin');runs.append(dict(profile=profile,repeat=repeat,report=str(report),report_sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),cache_wire=str(cache),cache_wire_sha256=sha(cache),map_wire=str(map_wire),map_wire_sha256=sha(map_wire),native_wire=str(native_wire),native_wire_sha256=sha(native_wire),clock_replay=str(replay_file),clock_replay_sha256=sha(replay_file),states=summary));print(f'PASS profile{profile} repeat{repeat}:whole original startup/map versus native orchestration and independent expectations',flush=True)
    for path,digest0 in protected.items():assert sha(path)==digest0,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest0 in deps.items():assert sha(ROOT/path)==digest0,path
    assert sha(exe)==digest
    result=dict(status='VERIFIED_BOUNDED_WHOLE_MAP_WHITELIST_COMPOSITION',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=direct),x64=dict(executable=str(native),sha256=native_digest,warnings=0,direct_imports=['kernel32.dll'])),runs=runs,guarded_inputs=protected,connection_evidence=connection,spans=spans,copied_import_closure=sorted(copied),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['complete genuine public/outer startup supplies filesystem bindings and actual tracking configuration;constructed server and registered pure/trace setters supply map inputs',
        'whole map routine replaces/releases rules,loads populated base/map files,sets temporary CRC flags,caches real file data and restores flags;owned x64 orchestration and independent predictions compare full declared wire',
        'genuine timer returns observed without substitution;first float32 store and final signed report checked and real samples replayed through native arithmetic;whole private engine retired image predicted'],
        boundaries=['native full bootstrap/filesystem/server/editor integration remains incomplete;borrowed single-directory ordinary-ASCII reader and synchronous cache profile only;missing-base,malformed,duplicate,allocation failure and concurrent file changes not covered',
        'native receives captured clock samples,not a native clock backend;real successful Steam/language paths and normal original environment destruction remain unverified;host disposes environment only after unmap',
        'OS critical sections/codepage rules explicit inputs;provider heaps/full writable images not predicted;original executable sections unchanged;no SFM process/control/install writes/publication'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(protected),runs=len(runs)),indent=2))
STEPS=[(0,0,0,0,'bench'),(2,1,0,0,'bench'),(2,1,1,0,'second'),(2,2,-1,7,'bench'),(1,1,1,7,'bench'),(2,0,0,0,'bench'),(2,1,2,0x80000000,'missing'),(2,1,0,0,'bench.bsp'),(2,1,-1,7,'bench'),(1,0,0,0,'bench')]
QUERIES=['materials/keep.txt','materials/skip.txt','materials/deep/hidden.txt','exact.dat','sub/one.dat','sub/deep/two.dat','maponly.txt','other.dat','missing.dat']
RULES={'pure_server_whitelist.txt':[('materials/...','allow_from_disk+check_crc'),('materials/skip.txt','from_steam'),('exact.dat','check_crc'),('sub/*.*','check_crc')],
 'maps/bench_whitelist.txt':[('materials/deep/...','from_steam'),('materials/keep.txt','check_crc'),('maponly.txt','check_crc')],
 'maps/second_whitelist.txt':[('other.dat','check_crc')], 'maps/bench.bsp_whitelist.txt':[('materials/keep.txt','check_crc')]}
DATA={name:('owned checksum '+name+'\n').encode('ascii') for name in QUERIES if name!='missing.dat'}
def map_fixtures(root,expected,parser):
    r=Reader.__new__(Reader);r.b=parser[32768:];r.at=0;frames=[]
    for _ in range(64):
        kind=r.u();frames.append((kind,r.text() if kind==1 else None))
    assert r.u()==3 and r.at==len(r.b);history=bytearray(parser[:32768]);docs={}
    for filename,rows in RULES.items():
        doc=block('Whitelist',[scalar(k,v) for k,v in rows]);body=input_text(doc);docs[filename]=(doc,body);path=root/'game/mod'/filename;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(body);expected['game/mod/'+filename]=body
    for filename,body in DATA.items():
        path=root/'game/mod'/filename;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(body);expected['game/mod/'+filename]=body
    def frame(node,depth=0):
        i=depth*2;frames[i]=(1,node['key']);frames[i+1]=(2,None)
        for child in node['children']:
            frames[i+1]=(1,child['key'])
            if child['kind']==0:frames[i+1]=(2,None);frame(child,depth+1)
    for clients,mode,_,_,name in STEPS:
        if clients<=1 or mode!=1:continue
        for filename in ('pure_server_whitelist.txt','maps/'+name+'_whitelist.txt'):
            if filename not in docs:continue
            doc,body=docs[filename]
            for match in TOKEN.finditer(body.decode('ascii')):
                if match.group(0).startswith('//'):continue
                token=next(v for v in match.groups() if v is not None).encode('ascii');history[:len(token)+1]=token+b'\0'
            frame(doc)
    return bytes(history)+b''.join(u(kind)+(text(name) if kind==1 else b'') for kind,name in frames)
def check_map(path,root,profile):
    import zlib,math
    from fractions import Fraction
    r=Reader(path);assert r.u()==len(STEPS);prior=False;cached={};summary=[];replay=bytearray(u(len(STEPS)))
    for i,(clients,mode,trace,flags,name) in enumerate(STEPS):
        enabled=clients>1 and mode!=0;assert [r.u() for _ in range(5)]==[i,int(enabled),int(prior),flags,(flags|(1 if trace>0 else 0)) if enabled else 0];prior=enabled
        loads=[(r.text(),r.text(),r.u()) for _ in range(r.u())];wanted=[];rows=[]
        if enabled and mode==1:
            for filename,id in [('pure_server_whitelist.txt','game'),('maps\\'+name+'_whitelist.txt','')]:
                wanted.append((filename,id,int(filename.replace('\\','/') in RULES)));filename=filename.replace('\\','/')
                for key,value in RULES.get(filename,[]):
                    category=1 if key.endswith('...') else 2 if key.endswith('*.*') else 0;key=(key[:-3] if category else key).replace('/','\\');rows.append(dict(key=key,category=category,sequence=len(rows),disk=int('allow_from_disk' in value),crc=int('check_crc' in value)))
        assert loads==wanted,(i,loads,wanted)
        assert [r.u(),r.u(),r.u()]==[len(rows),int(enabled and mode==2),len(rows)]
        for row in sorted(rows,key=lambda x:(x['category'],x['key'])):assert (r.u(),r.text(),r.u(),r.u(),r.u())==(row['category'],row['key'],row['sequence'],row['disk'],row['crc'])
        calls=[];considered=[];hashes=0
        def policy(name):
            candidates=[]
            for row in rows:
                if (row['category']==0 and row['key']==name) or (row['category']==1 and name.startswith(row['key'])) or (row['category']==2 and name.startswith(row['key']) and '\\' not in name[len(row['key']):]):candidates.append(row)
            return max(candidates,key=lambda row:row['sequence'])['crc'] if candidates else 0
        for row in sorted(rows,key=lambda x:({0:0,2:1,1:2}[x['category']],x['key'])):
            if not row['crc']:continue
            mode0={0:0,2:1,1:2}[row['category']];calls.append((row['key'],mode0))
            for file,body in DATA.items():
                name0=file.replace('/','\\');suffix=name0[len(row['key']):] if name0.startswith(row['key']) else None
                admitted=name0==row['key'] if mode0==0 else suffix is not None and (mode0==2 or '\\' not in suffix)
                if not admitted:continue
                considered.append(name0)
                if profile==1 and policy(name0) and name0 not in cached:cached[name0]=zlib.crc32(body);hashes+=1
        for filename in QUERIES:
            crc=cached.get(filename.replace('/','\\'));assert [r.u(),r.u()]==[int(crc is not None),crc if crc is not None else 0x9e3779b9],(i,filename)
        actual_calls=[(r.text(),r.u()) for _ in range(r.u())];actual_considered=[r.text() for _ in range(r.u())];actual_hashes=r.u();assert actual_calls==calls and actual_considered==sorted(considered) and actual_hashes==hashes,(i,actual_calls,calls,actual_considered,considered,actual_hashes,hashes)
        events=[(r.u(),r.u()) for _ in range(r.u())];begin,end=struct.unpack_from('<dd',r.b,r.at);r.at+=16;raw=r.b[r.at:r.at+10];r.at+=10
        replay.extend(struct.pack('<dd',begin,end)+raw)
        if enabled:
            mantissa,exp=struct.unpack('<QH',raw);exact=Fraction(mantissa)*Fraction(2)**((exp&0x7fff)-16383-63);assert exact==Fraction.from_float(end) and math.isfinite(begin) and end>=begin>=0
            stored=struct.unpack('<f',struct.pack('<f',begin))[0];seconds=int(exact-Fraction.from_float(stored));wanted_events=([(0,0)] if mode==2 else [])+[(1,0),(2,seconds)];assert events==wanted_events,(i,events,wanted_events)
        else:assert events==[] and begin==end==0 and raw==bytes(10)
        summary.append(dict(step=i,enabled=enabled,rows=len(rows),cached=len(cached),hashes=hashes))
    assert r.at==len(r.b);return summary,bytes(replay)
if __name__=='__main__':main(sys.argv[1])
