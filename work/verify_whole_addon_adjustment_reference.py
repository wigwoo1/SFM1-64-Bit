"""Whole original addon adjustment with genuine registry/I/O/VPK/cache owners.

Original reference composition only. No native whole-addon/editor integration
claim. Original installation read-only;all mutations disposableD fixtures.
"""
import copy,hashlib,json,re,shutil,struct,subprocess,sys,tempfile,winreg
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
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
PRIOR=TEST/'20261202-vpk-v1-mounts3/verify-6f1byjkj/results.json';PIN='4e2128ab17b5ecf359f22ed7ef997c87a953b3846f77ed748ceb72de6726299f'
FILES=('whole_addon_adjustment_reference_fixture.h','probe_whole_addon_adjustment_reference.cpp','build_whole_addon_adjustment_reference.cmd','verify_whole_addon_adjustment_reference.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    if isinstance(s,str):s=s.encode('ascii')
    return u(len(s))+s
def file_tree(root):return {p.relative_to(root).as_posix():p.read_bytes() for p in root.rglob('*') if p.is_file()}
def fixtures(root):
    files={
        'common/base/base_only.txt':b'base\n','common/keep.vpk':package([('keep_only.txt',b'keep\n',2)]),
        'case0/mod/addons/old.vpk':package([('old_only.txt',b'old\n',0)]),
        'case0/staging/addons/215/new.vpk':package([('new_only.txt',b'new\n',2)]),
        'case0/mod/addons/Alpha/addoninfo.txt':b'owned metadata presence\n','case0/mod/addons/Alpha/alpha_only.txt':b'alpha\n',
        'case0/mod/addons/ExampleAddon/addoninfo.txt':b'owned metadata presence\n','case0/mod/addons/ExampleAddon/example_only.txt':b'example\n',
        'case0/mod/addons/BlockDir/addoninfo.txt':b'owned metadata presence\n','case0/mod/addons/BlockDir/block_only.txt':b'block\n',
        'case0/mod/addons/Stale/guard.keep':b'loose stale guard\n','case1/mod/addons/Stale/guard.keep':b'empty stale guard\n',
        'case0/staging/addons/215/guard.keep':b'import guard\n','case1/staging/addons/215/guard.keep':b'empty import guard\n'}
    seed=block('CustomRoot',[scalar('old.vpk','0'),scalar('Alpha','7'),scalar('stale','1'),scalar('ExampleAddon','1'),block('BlockDir',[scalar('note','keep')])]);original_seed=copy.deepcopy(seed);empty=block('AddonList',[scalar('stale','1')]);files['case0/mod/addonlist.txt']=input_text(seed);files['case1/mod/addonlist.txt']=input_text(empty)
    for name,data in files.items():p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
    expected=dict(files);expected['case0/mod/addons/new.vpk']=expected.pop('case0/staging/addons/215/new.vpk');seed['children']=[v for v in seed['children'] if v['key']!='stale'];seed['children'].append(scalar('new.vpk','1'));expected['case0/mod/addonlist.txt']=saved_text(seed).encode('ascii');del expected['case1/mod/addonlist.txt']
    wire=bytearray()
    for phase in range(3):
        paths=['common/base']+(['case0/mod/addons/alpha','case0/mod/addons/exampleaddon'] if phase<2 else []);archives=['common/keep.vpk']+(['case0/mod/addons/new.vpk'] if phase<2 else [])
        wire+=u(phase,len(paths))+b''.join(text(v) for v in paths)+u(len(archives))+b''.join(text(v) for v in archives)
        for value in [b'base\n',b'alpha\n' if phase<2 else None,b'example\n' if phase<2 else None,None,None,b'new\n' if phase<2 else None,b'keep\n']:wire+=u(value is not None)+(text(value) if value is not None else b'')
        wire+=u(phase<2)+(text(expected['case0/mod/addonlist.txt']) if phase<2 else b'')
        wire+=u(*[(3,3,1,1,1),(3,3,0,0,1),(2,2,1,0,0)][phase])+u(1,1,1,1)
    token_history=bytearray(32768);context=[(0,None)]*64
    def frames(node,depth=0):
        k=depth*2;context[k]=(1,node['key']);context[k+1]=(2,None)
        for child in node['children']:
            context[k+1]=(1,child['key'])
            if child['kind']==0:context[k+1]=(2,None);frames(child,depth+1)
    documents=[(files['case0/mod/addonlist.txt'],original_seed)]+[(expected['case0/mod/addonlist.txt'],seed)]*3+[(files['case1/mod/addonlist.txt'],empty)]
    for source,tree in documents:
        for token in TOKEN.finditer(source.decode('ascii')):
            if token.group(0).startswith('//'):continue
            value=next(v for v in token.groups() if v is not None).encode('ascii');token_history[:len(value)+1]=value+b'\0'
        frames(tree)
    parser_oracle=bytes(token_history)+b''.join(u(kind)+(text(name) if kind==1 else b'') for kind,name in context)+u(len(documents))
    return files,expected,bytes(wire),parser_oracle
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in prior['builds'].values():protected[b['executable']]=b['sha256']
    for row in prior['runs']:protected[row['wire']]=row['sha256']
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
    engine,evidence=verify_installed_ranges(BIN/'engine.dll',run/'whole-adjustment.local.txt',[
        ('whole addon adjustment including actual registry/list/VPK/cache calls',0x10171150,0x1017158a),('whole first scalar child iterator',0x102526f0,0x10252711),('whole next scalar child iterator',0x10252720,0x10252741),
        ('whole stdio initializer',0x102e2e45,0x102e2ef6),('whole stdio retirement',0x102e2ef6,0x102e2f16),('whole lowIO initializer',0x102f11a2,0x102f13e7),('whole lowIO retirement',0x102f13e7,0x102f143a),
        ('whole nonlocking file close',0x102e037e,0x102e03eb),('whole stream buffer retirement',0x102f0b08,0x102f0b39),('whole actual lock cleanup',0x102f61ba,0x102f6211),
        ('whole openfile including successful-open counter',0x102f0c82,0x102f0f19),('whole getstream including initial minus1 descriptor',0x102f0f19,0x102f104c),('whole stream buffer acquisition/counter',0x102f7ece,0x102f7f17),
        ('whole parser retaining token history and clearing context',0x10255be0,0x10256056),('whole recursive diagnostic-frame producer',0x10254a20,0x10254efa),('whole tokenizer',0x102523e0,0x10252594)])
    for at,target in [(0x101712ef,0x101705f0),(0x101712fc,0x101708d0),(0x1017132a,0x10171fc0),(0x10171342,0x102526f0),(0x101713ce,0x10252720)]:transfer(engine,at,target)
    fs=Image(BIN/'filesystem_stdio.dll');assert imported_service(engine,0x1031a4e8)['symbol']==imported_service(fs,0x10046250)['symbol']=='g_pMemAlloc'
    libs=run/'providers';libs.mkdir();pending=list(MODULES)+['engine.dll'];copied=[];seen=set()
    while pending:
        name=pending.pop().lower()
        if name in seen:continue
        seen.add(name);source=BIN/name
        if not source.exists():continue
        dest=libs/name;shutil.copyfile(source,dest);protected[str(source)]=protected[str(dest)]=sha(dest);copied.append(name)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(source)],capture_output=True,text=True,check=True,timeout=60).stdout;pending.extend(re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I))
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            if module.lower()=='kernel32.dll':imports.append(imported_service(engine,engine.base+first+i*4))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(p["iat_va"],16):x} {p["symbol"]}\n' for p in imports));protected[str(import_file)]=sha(import_file)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_whole_addon_adjustment_reference.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'whole_addon_adjustment_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b);runs=[]
    for repeat in range(2):
        current=run/f'repeat{repeat}';current.mkdir();fixture=current/'fixtures';initial,expected,wanted,parser=fixtures(fixture);(current/'expected.bin').write_bytes(wanted);parser_path=current/'independent-parser-oracle.bin';parser_path.write_bytes(parser);protected[str(parser_path)]=sha(parser_path);seeds=current/'initial-files.local.json';seeds.write_text(json.dumps({p:hashlib.sha256(b).hexdigest() for p,b in initial.items()},indent=2)+'\n');protected[str(seeds)]=sha(seeds);report=current/'run.local.json'
        p=subprocess.run([str(exe),str(libs/'engine.dll'),str(libs),str(report),str(fixture),str(import_file),str(parser_path)],cwd=current,capture_output=True,text=True,input='',timeout=120,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(repeat,p.returncode,p.stdout,p.stderr)
        data=json.loads(report.read_text());assert data['passed'] and data['engine_connect'] and data['engine_disconnect'] and data['original_code_unchanged'] and data['registry_fixture_retired'] and data['whole_addon_calls']==3 and data['cache_cycles']==4 and not data['init_or_device_called'];assert data['bound_cells']==29 and len(data['queries'])==61
        lines=p.stdout.splitlines();assert json.loads(lines[-1])==dict(passed=True,bound_cells=29);warning=f'Unable to remove {str(fixture/"case0/mod/addons/new.vpk").lower()}!';assert len(lines[:-1])<=2 and all(line==warning for line in lines[:-1]),lines[:-1]
        wire=Path(str(report)+'.addon.bin');actual=wire.read_bytes();assert actual==wanted,(repeat,len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None));assert file_tree(fixture)==expected
        registry_name=Path(str(wire)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableAddon_\d+_\d+',registry_name)
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER,registry_name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned registry fixture remains')
        except FileNotFoundError:pass
        runs.append(dict(report=str(report),sha256=sha(report),wire=str(wire),wire_sha256=sha(wire),whole_calls=3,registry_fixture_retired=True,runtime_warning_lines=len(lines)-1));print(f'PASSoriginal repeat{repeat}:3whole addon adjustments,actual import/list/loose/VPK/cache and all transferred owners/full engine image',flush=True)
    for path,h in protected.items():assert sha(path)==h,path
    assert sha(exe)==digest;deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,h in deps.items():assert sha(ROOT/path)==h,path
    result=dict(status='VERIFIED_BOUNDED_WHOLE_ORIGINAL_ADDON_ADJUSTMENT_WITH_GENUINE_PROVIDER_OWNERS',verified_utc=datetime.now(timezone.utc).isoformat(),builds=dict(x86=dict(executable=str(exe),sha256=digest,warnings=0)),runs=runs,guarded_inputs=protected,connection_evidence=connection,adjustment_spans=evidence,copied_import_closure=sorted(copied),expected=dict(bytes=len(wanted),sha256=hashlib.sha256(wanted).hexdigest(),whole_calls=3),editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['whole10171150 executes actual isolated-registry import,real list reader/maintenance/save/delete,loose/VPK removal/addition and actual complete model/material cache pair INSIDE helper;public root names/archive list/content reads and physical file bytes match independent Python for first import,repeat and empty cleanup',
        'FS112 returns real provider-owned vector and strings;exact pointer provenance captured at actual return,engine allocator delegates only declared matching cross-provider frees to actual tier0 allocator;every transfer retired exactly once,unknown/double frees rejected;no manufactured FS output',
        'frozen4cache-cycle/full Connect/Disconnect checks plus new exact combined I/O/cache/thread/slab/lock identities and full byte windows/slab retained;actual registered cleanup and stdio/lowIO/CRT shutdown free selected owners and dynamic locks;entire private engine image independently predicted,executable bytes unchanged;fresh strict0warning x86 build,2runs'],
        boundaries=['original x86 reference only;no native whole adjustment/cache/import policy or editor integration added;earlier native64 archive/list components stay frozen',
        'current-thread hardware execution observations resume actual instructions and switch declared points by phase;only old explicit exit-registration capture boundary suppresses host registration as frozen fixture already records/executes real callbacks',
        'provider heaps/whole writable images/GPU/device readiness not independently verified;actual cross-provider frees balance declared outputs only'],
        limitations=['bounded ordinary ASCII,empty cache and owned inline version1 archives/controlled real registry input only;populated model/material caches and general addon configurations unverified',
        'original registry transfer delete-before-move hazard persists and must not be blindly enabled for user assets;native whole filesystem/cache/search integration and full10172200/outer10152880/server/world/editor/SFM remain incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
