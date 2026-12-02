"""Whole original10172200 with genuine providers and explicit retained domains.

Original reference ONLY,no native whole-startup/editor compatibility claim.
"""
import hashlib,json,ntpath,os,re,shutil,struct,subprocess,sys,tempfile,winreg
from datetime import datetime,timezone
from pathlib import Path
from verify_engine_connect_reference import authenticate,MODULES
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from verify_vpk_v1_mounts import package
from verify_addon_list_maintenance import block,scalar,input_text,saved_text
from verify_engine_keyvalues_buffer import TOKEN
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-environment-exit-lifetime2/verify-8w0r8232/results.json';PIN='3e155d62ab9420887a397943364098eefb5df8898942f996a59aa401d2bee8ed'
FILES=('whole_search_startup_reference_fixture.h','probe_whole_search_startup_reference.cpp','build_whole_search_startup_reference.cmd','verify_whole_search_startup_reference.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return u(len(b))+b
def canon(s):return ntpath.normpath(s).lower()
def file_tree(root):return {p.relative_to(root).as_posix():p.read_bytes() for p in root.rglob('*') if p.is_file()}
def fixtures(root,profile):
    mod=root/'game/mod';base=root/'game/base';gameinfo='"GameInfo" { "FileSystem" { "SearchPaths" { "Game" "'+mod.as_posix()+'" "Game" "'+base.as_posix()+'" } } }'
    seed=block('AddonList',[scalar('Alpha','1')]);seed_bytes=input_text(seed);saved=saved_text(seed).encode('ascii')
    files={'game/mod/gameinfo.txt':gameinfo.encode('ascii'),'game/mod/addonlist.txt':seed_bytes,'game/mod/mod_only.txt':b'mod\n','game/base/base_only.txt':b'base\n','game/mod/addons/Alpha/addoninfo.txt':b'owned metadata presence\n','game/mod/addons/Alpha/alpha_only.txt':b'alpha\n','common/keep.vpk':package([('keep_only.txt',b'keep\n',2)])}
    for name,data in files.items():p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
    for name in ('exec','content','symbols','staging','missing'):(root/name).mkdir(exist_ok=True)
    expected=dict(files);expected['game/mod/addonlist.txt']=saved
    # Actual parse order:gameinfo,first addonlist load,maintenance addonlist load.
    documents=[files['game/mod/gameinfo.txt'],seed_bytes,seed_bytes];history=bytearray(32768);frames=[(0,None)]*64
    def frame(node,depth=0):
        i=depth*2;frames[i]=(1,node['key']);frames[i+1]=(2,None)
        for child in node['children']:
            frames[i+1]=(1,child['key'])
            if child['kind']==0:frames[i+1]=(2,None);frame(child,depth+1)
    game_tree=block('GameInfo',[block('FileSystem',[block('SearchPaths',[scalar('Game',mod.as_posix()),scalar('Game',base.as_posix())])])])
    for source,tree in zip(documents,[game_tree,seed,seed]):
        for token in TOKEN.finditer(source.decode('ascii')):
            if token.group(0).startswith('//'):continue
            value=next(v for v in token.groups() if v is not None).encode('ascii');history[:len(value)+1]=value+b'\0'
        frame(tree)
    parser=bytes(history)+b''.join(u(kind)+(text(name) if kind==1 else b'') for kind,name in frames)+u(3)
    return files,expected,parser
def oracle(root,profile):
    root=str(root);mod=ntpath.join(root,'game','mod');base=ntpath.join(root,'game','base');game=ntpath.join(root,'game');content=ntpath.join(root,'content');calls=[];paths={key:[] for key in ('GAME','MOD','GAMEBIN','CONTENT','CONTENTROOT','GAMEROOT','EXECUTABLE_PATH','DEFAULT_WRITE_PATH')};paths['EXECUTABLE_PATH']=[ntpath.join(root,'exec')]
    def add(path,identifier):
        calls.append((path,identifier,1));key=identifier.upper();value=canon(path)
        if value not in [canon(p) for p in paths[key]]:paths[key].append(path)
    for i,path in enumerate((mod,base)):
        if profile:
            add(path+'_french','GAME');add(ntpath.join(root,'localization',ntpath.basename(path)+'_french'),'GAME');add(path+'_lv','Game');add(path+'_tempcontent','Game')
        if not i:add(path,'MOD')
        add(ntpath.join(path,'bin'),'GAMEBIN');add(path,'Game')
    # Whole addon adds a real discovered loose root;its own call-level wire
    # excludes inner calls while the hardware slots observe I/O/cache/ownership.
    paths['GAME'].append(ntpath.join(mod,'addons','alpha'))
    if profile:
        for p in paths['GAME']:add(ntpath.normpath(ntpath.join(content,ntpath.relpath(p,game))),'CONTENT')
        # Whole101725EC uses VGame (not VContent),and actual ID at10172616
        # is GAME. It runs after the existing GAME->CONTENT mapping loop.
        add(ntpath.join(game,'platform'),'GAME');add(content,'CONTENTROOT');add(game,'GAMEROOT')
    else:add(content,'CONTENTROOT');add(game,'GAMEROOT')
    # Last nonNULL mod output is published under the distinct write-path ID.
    add(mod,'DEFAULT_WRITE_PATH')
    symbol=';'.join(canon(p)+'\\' for p in paths['EXECUTABLE_PATH']+paths['GAMEBIN'])
    if profile:symbol+=';'+game+'\\bin\\tools;'+ntpath.join(root,'symbols')
    symbol+=';symsrv*symsrv.dll*\\\\perforce\\symbols'
    return calls,paths,symbol
class Reader:
    def __init__(self,path):self.b=path.read_bytes();self.at=0
    def u(self):v=struct.unpack_from('<I',self.b,self.at)[0];self.at+=4;return v
    def text(self):n=self.u();v=self.b[self.at:self.at+n].decode('ascii');self.at+=n;return v
def check_wire(path,root,profile):
    r=Reader(path);calls,paths,symbol=oracle(root,profile)
    assert (r.u(),r.u(),r.text())==(0,0,str(root/'game/mod'))
    actual=[(r.text(),r.text(),r.u()) for _ in range(r.u())];wanted=[(ntpath.relpath(canon(p),canon(str(root))).replace('\\','/'),key,position) for p,key,position in calls]
    assert [(canon(p),key,n) for p,key,n in actual]==[(canon(p),key,n) for p,key,n in wanted],('mount calls',actual,wanted)
    diagnostics=[(r.u(),r.text()) for _ in range(r.u())];assert diagnostics==[],('success diagnostics',diagnostics)
    assert (r.u(),r.u(),r.text())==(1,1,'')
    assert r.u()==0
    diagnostic=[(r.u(),r.text()) for _ in range(r.u())];message=str(root/'missing/gameinfo.txt')+' is missing.\n';assert diagnostic==[(1,message),(3,message)],diagnostic
    for key in paths:
        assert r.text()==key;actual=[canon(p) for p in r.text().split(';') if p];wanted=[canon(p) for p in paths[key]];assert actual==wanted,(key,actual,wanted)
    for wanted in ('mod\n','base\n','alpha\n','keep\n'):assert r.u()==1 and r.text()==wanted
    actual_symbol=r.text();assert actual_symbol==symbol,('symbol text',actual_symbol,symbol)
    assert [r.u() for _ in range(9)]==[2,1,1,1,1,1,2,2,1]
    assert r.at==len(r.b)
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for row in r['builds'].values():protected[row['executable']]=row['sha256']
    for row in r['runs']:protected[row['wire']]=row['wire_sha256'];protected[row['report']]=row['report_sha256']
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
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-search.local.txt',[
        ('whole search setup with actual addon/env/symbol tail',0x10172200,0x10172912),('whole relative-path constructor',0x10251140,0x10251258),
        ('whole multibyte publication',0x102ee7c5,0x102ee95f),('whole bounded error formatting/public logging',0x10171e80,0x10171f08)])
    for call,target in [(0x10172247,0x101720d0),(0x10172263,0x10171ca0),(0x10172282,0x101719f0),(0x101723cc,0x10171150),(0x101723d6,0x102e269f),(0x10172840,0x102e269f)]:transfer(engine,call,target)
    assert imported_service(engine,0x1031a60c)['symbol']=='SetStackTranslationSymbolSearchPath'
    assert engine.word(0x10416230)==0 and engine.string(0x103250a8)=='DEFAULT_WRITE_PATH'
    libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll'];seen=set();copied=[]
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        target=libs/name;shutil.copyfile(source,target);protected[str(source)]=protected[str(target)]=sha(target);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout;pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            if module.lower()=='kernel32.dll':imports.append(imported_service(engine,engine.base+first+i*4))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(row["iat_va"],16):x} {row["symbol"]}\n' for row in imports));protected[str(import_file)]=sha(import_file)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whole_search_startup_reference.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'whole_search_startup_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);runs=[]
    listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'probe-imports.local.txt').write_text(listing);direct_imports=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert set(direct_imports)=={'kernel32.dll','advapi32.dll'},direct_imports
    for profile in range(2):
        for repeat in range(2):
            current=run/f'profile{profile}-repeat{repeat}';current.mkdir();root=current/'fixtures';initial,expected,parser=fixtures(root,profile);parser_file=current/'parser-oracle.bin';parser_file.write_bytes(parser);protected[str(parser_file)]=sha(parser_file)
            env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)}
            if profile:env.update(VMOD=str(root/'game'),VGame=str(root/'game'),VContent=str(root/'content'))
            entries=[key+'='+value for key,value in env.items()];env_file=current/'environment-input.bin';env_file.write_bytes(u(len(entries))+b''.join(text(s) for s in entries));protected[str(env_file)]=sha(env_file)
            report=current/'actual.local.json';p=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report),str(root),str(import_file),str(parser_file),str(env_file),str(profile)],cwd=current,env=env,capture_output=True,text=True,input='',timeout=120,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(profile,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(passed=True,whole_calls=2)
            data=json.loads(report.read_text());assert data==dict(passed=True,whole_calls=2,successful_calls=1,missing_file_calls=1,addon_calls_inside=1,symbol_backend_false=True,environment_entries=len(entries),full_private_image_predicted=True,private_image_unmapped=True,registry_retired=True,normal_original_environment_shutdown_verified=False)
            wire=Path(str(report)+'.wire.bin');check_wire(wire,root,profile);assert file_tree(root)==expected
            name=Path(str(report)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableAddon_\d+_\d+',name)
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER,name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned registry still present')
            except FileNotFoundError:pass
            cache_wire=Path(str(report)+'.cache.bin')
            runs.append(dict(profile=profile,repeat=repeat,report=str(report),report_sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),cache_wire=str(cache_wire),cache_wire_sha256=sha(cache_wire),whole_calls=2,registry_retired=True));print(f'PASS original profile{profile} repeat{repeat}:whole valid/missing startup,real addon/cache/env/symbol,full image',flush=True)
    for path,digest0 in protected.items():assert sha(path)==digest0,path
    assert sha(exe)==digest;deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest0 in deps.items():assert sha(ROOT/path)==digest0,path
    result=dict(status='VERIFIED_BOUNDED_WHOLE_ORIGINAL_SEARCH_STARTUP_WITH_REAL_PROVIDERS',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=direct_imports)),runs=runs,guarded_inputs=protected,connection_evidence=connection,search_spans=spans,copied_import_closure=sorted(copied),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['whole10172200 genuine valid/missing-file status/context guards,public nonfatal logging,actual gameinfo parse/section/entry/base/low-violence selectors;2profiles with real child environment/command options and isolated owned registry',
        'whole10171150 called INSIDE setup with actual registry/list/archive/loose mounts,exact provider frees and complete real model/material cache pair;final real mount lists/lookups and owned file tree match independent Python',
        'genuine environment source/table/string owners retained through whole cache/IO/thread cleanup;full engine image predicted from input parser history/declared lifetimes/codepage copy rules and real OS critical sections,then engine explicitly unmapped before host retained storage disposal',
        'real public symbol setter receives independently predicted combined paths and compiled actual backend returnsFALSE,whole76byte symbol owner/copy/lock/backend identity preserved;no symbol lookup/network backend initialized'],
        boundaries=['original x86 reference only,not native whole-search implementation/editor integration;named provider ABI helpers extracted from frozen addon probe,new entry uses genuine complete startup',
        'existing frozen exit-registration capture records/runs real cache callbacks;empty cache/unmodified empty precache handlers/reference Connect profile,not complete normal engine bootstrap',
        'codepage global publication rules copy from genuine OS-derived544byte owner;non-ASCII internals/provider heaps/full writable provider images/GPU readiness not independently predicted',
        'normal original environment destruction UNVERIFIED;host disposal after unmap explicitly test-only;public nonfatal logging policy is declared input'],
        limitations=['bounded controlled ASCII explicit gameinfo,existing inline v1 archive,missing-file case and2selected option/environment profiles,not every startup branch',
        'outer10152880 two-read/ignored-error behavior,native filesystem/cache/search integration and full SFM workflows remain incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(protected),runs=len(runs)),indent=2))
if __name__=='__main__':main(sys.argv[1])
