"""Whole original addon-list maintenance/I/O vs owned64 logical maintenance.

Physical original persistence is checked separately. Native plan never writes
files and is not presented as a native filesystem/editor integration.
"""
import copy,hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-addon-registry-transfer2/verify-oeqx4i3m/results.json';PIN='7162f7ca7000341712fdab39f18ac2683043194fe165a787b9b26eceeb19ba64'
FILES=('source_addon_list_maintenance_candidate.h','probe_addon_list_maintenance.cpp','build_addon_list_maintenance.cmd','verify_addon_list_maintenance.py')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(value):
    if isinstance(value,str):value=value.encode('ascii')
    return u(len(value))+value
def block(key,children=()):return dict(key=key,kind=0,children=list(children))
def scalar(key,value):return dict(key=key,kind=2 if value!='' and re.fullmatch(r'-?\d+',value) else 1,value=int(value) if value!='' and re.fullmatch(r'-?\d+',value) else value,children=[])
def tree_wire(n):return text(n['key'])+u(n['kind'])+(text(n['value']) if n['kind']==1 else u(n['value']&0xffffffff) if n['kind']==2 else b'')+u(len(n['children']))+b''.join(tree_wire(c) for c in sorted(n['children'],key=lambda c:c['key']))
def saved_text(n,indent=0):
    prefix='\t'*indent;out=prefix+'"'+n['key']+'"\n'+prefix+'{\n'
    for child in n['children']:
        if child['children']:out+=saved_text(child,indent+1)
        elif child['kind']==2 or child['kind']==1 and child['value']!='':out+='\t'*(indent+1)+'"'+child['key']+'"\t\t"'+str(child['value'])+'"\n'
    return out+prefix+'}\n'
def serialized_tree(n):
    n=copy.deepcopy(n);n['children']=[serialized_tree(c) if c['children'] else c for c in n['children'] if c['children'] or c['kind']==2 or c['kind']==1 and c['value']!=''];return n
def input_text(n):
    def row(q):return '"'+q['key']+'" '+('{ '+' '.join(row(c) for c in q['children'])+' }' if q['kind']==0 else '"'+str(q['value'])+'"')
    return (row(n)+'\n').encode('ascii')

def profiles():
    return [
        dict(root=None,packages=[],directories=[]),
        dict(root=block('AddonList'),packages=[],directories=[]),
        dict(root=block('AddonList',[scalar('stale','1')]),packages=[],directories=[]),
        dict(root=None,packages=['p.vpk'],directories=[]),
        dict(root=None,packages=[],directories=[('.hidden',True),('Alpha',True),('ExampleAddon',True),('ignored',False)]),
        dict(root=block('CustomRoot',[scalar('packed.vpk','0'),scalar('Alpha','7'),scalar('stale','1'),scalar('ExampleAddon','1')]),packages=['packed.vpk'],directories=[('Alpha',True),('ExampleAddon',True),('packed',True)]),
        dict(root=block('AddonList',[block('p.vpk',[scalar('note','keep')]),scalar('stale','2')]),packages=['p.vpk'],directories=[]),
        dict(root=block('AddonList',[scalar('aLpHa','0')]),packages=[],directories=[('Alpha',True)]),
        dict(root=block('AddonList',[scalar('p.vpk','')]),packages=['p.vpk'],directories=[]),
        dict(root=None,packages=[],directories=[('exampleaddon',True)]),
        dict(root=block('AddonList'),packages=['p.vpk'],directories=[]),
        dict(root=block('AddonList',[scalar('stale','1')]),packages=[],directories=[]),
    ]

def oracle(profile,index):
    root=copy.deepcopy(profile['root']) if profile['root'] is not None else block('AddonList');loose=[name for name,info in profile['directories'] if not name.startswith('.') and info and name+'.vpk' not in profile['packages']]
    for name in loose+profile['packages']:
        if not any(child['key'].lower()==name.lower() for child in root['children']):root['children'].append(scalar(name,'0' if name in loose and name=='ExampleAddon' else '1'))
    root['children']=[child for child in root['children'] if child['key'] in loose or child['key'] in profile['packages']]
    disposition=int(not root['children']);initial=None if profile['root'] is None else input_text(profile['root'])
    saves=int(not disposition);removes=int(disposition and initial is not None);save_result=(0 if index==10 else 1) if saves else 0xffffffff
    physical=initial if index>=10 else saved_text(root).encode('ascii') if saves else None
    reloaded=profile['root'] if index>=10 else serialized_tree(root) if saves else None
    plan=u(index,disposition)+tree_wire(root)
    actual=u(index,saves,saves,disposition,removes,save_result,int(physical is not None))+(text(physical)+tree_wire(reloaded) if physical is not None else b'')
    return plan,actual,physical

def create_fixtures(directory):
    immutable={};before={};after={};wanted=bytearray();physical=bytearray()
    for index,p in enumerate(profiles()):
        case=directory/f'case{index}';(case/'addons').mkdir(parents=True);(case/'guard.keep').write_bytes(b'owned case guard\n');immutable[str(case/'guard.keep')]=sha(case/'guard.keep')
        for name in p['packages']:(case/'addons'/name).write_bytes(b'owned opaque addon filename specimen\n');immutable[str(case/'addons'/name)]=sha(case/'addons'/name)
        for name,info in p['directories']:
            (case/'addons'/name).mkdir()
            if info:
                q=case/'addons'/name/'addoninfo.txt';q.write_bytes(b'owned metadata existence fixture\n');immutable[str(q)]=sha(q)
        if p['root'] is not None:(case/'addonlist.txt').write_bytes(input_text(p['root']))
        plan,state,persisted=oracle(p,index);wanted+=plan;physical+=state
        before[index]=None if p['root'] is None else hashlib.sha256(input_text(p['root'])).hexdigest();after[index]=None if persisted is None else hashlib.sha256(persisted).hexdigest()
    return immutable,before,after,bytes(wanted),bytes(physical)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in prior['builds'].values():protected[b['executable']]=b['sha256']
    for row in prior['runs']:protected[row['report']]=row['sha256'];protected[row['wire']]=row['wire_sha256']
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
    engine,spans=verify_installed_ranges(BIN/'engine.dll',run/'whole-maintenance.local.txt',[
        ('whole addon-list maintenance',0x101708d0,0x1017114c),('whole KeyValues SaveToFile',0x10254410,0x1025448e),
        ('whole recursive text serialization,admitted types exercised',0x10252ad0,0x102531ca),('whole indentation writer',0x102529c0,0x10252a13),
        ('whole CUtlString exact memory equality',0x102587a0,0x10258832),('whole CUtlString wrapper equality',0x10258850,0x10258859),('whole CUtlString exact C-string equality',0x10258860,0x102588ac),
        ('whole first-child accessor',0x10252670,0x1025267b),('whole next-peer accessor',0x10252680,0x1025268b),
        ('whole lowIO initializer',0x102f11a2,0x102f13e7),('whole lowIO retirement',0x102f13e7,0x102f143a),('whole stdio initializer',0x102e2e45,0x102e2ef6),('whole stdio retirement',0x102e2ef6,0x102e2f16),('whole actual CRT document reader',0x10171fc0,0x101720c7),
        ('whole actual dynamic/static lock retirement',0x102f61ba,0x102f6211),('whole actual lock leave wrapper',0x102f6211,0x102f6228),('whole lazy dynamic lock allocation with exception cleanup',0x102f6228,0x102f62ea),('whole actual lock enter wrapper',0x102f62ea,0x102f631d)])
    assert all(engine.word(0x10416af0+slot*8)==engine.word(0x10416af4+slot*8)==0 for slot in (11,19))
    transfer(engine,0x102f6270,0x1019d6c0);transfer(engine,0x102f61da,0x1019d6e0);transfer(engine,0x102f6300,0x102f6228)
    assert [engine.string(p) for p in (0x103549e0,0x10354a00,0x10354a10,0x10354a18,0x103b7268,0x103279f8,0x103279fc)]==['ExampleAddon','addoninfo.txt','%s.vpk','AddonList','"\t\t"','\t','}\n']
    transfer(engine,0x10171021,0x10254410);transfer(engine,0x10254474,0x10252ad0);transfer(engine,0x10258854,0x102587a0)
    assert imported_service(engine,0x1031a480)['symbol']=='DevMsg'
    fs,fs_spans=verify_installed_ranges(BIN/'filesystem_stdio.dll',run/'whole-file-exists.local.txt',[
        ('whole secondary FileExists',0x1000caa0,0x1000cda5),('whole primary RemoveFile',0x10006890,0x1000697c)])
    assert fs.word(0x1004802c+0x28)==0x1000caa0 and fs.word(0x10048074+18*4)==0x10006890 and fs.string(0x100476a4)=='CBaseFileSystem::FileExists'
    libs=run/'providers';libs.mkdir()
    for name in ('engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        target=libs/name;shutil.copyfile(BIN/name,target);protected[str(BIN/name)]=protected[str(target)]=sha(target)
    pe=engine.u32(60);at=engine.offset(engine.base+engine.u32(pe+24+104));imports=[]
    while engine.u32(at+12):
        module=engine.string(engine.base+engine.u32(at+12));original=engine.u32(at);first=engine.u32(at+16);i=0
        while engine.word(engine.base+original+i*4):
            if module.lower()=='kernel32.dll':imports.append(imported_service(engine,engine.base+first+i*4))
            i+=1
        at+=20
    import_file=run/'imports.local.txt';import_file.write_text(''.join(f'{int(p["iat_va"],16):x} {p["symbol"]}\n' for p in imports));protected[str(import_file)]=sha(import_file)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_addon_list_maintenance.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[];expected_summary=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'addon_list_maintenance_{arch}.exe';digest=verify_pe(exe,machine,magic)
        listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(listing);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert b'engine.dll' not in exe.read_bytes().lower()
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            current=run/f'{arch}-{repeat}';current.mkdir();fixtures=current/'fixtures';immutable,before,after,wanted,physical=create_fixtures(fixtures);protected.update(immutable)
            (current/'expected-plan.bin').write_bytes(wanted);(current/'expected-physical.bin').write_bytes(physical);wire=current/'actual-plan.bin';args=[str(exe),str(libs/'engine.dll'),str(libs),str(import_file)] if arch=='x86' else [str(exe),'-','-','-'];args += [str(fixtures),str(wire)]
            p=subprocess.run(args,cwd=current,capture_output=True,text=True,input='',timeout=120,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            lines=p.stdout.splitlines();assert json.loads(lines[-1])==dict(passed=True,cases=12)
            allowed={f'Unable to remove {fixtures/"case11/addonlist.txt"}!':2,f'KeyValues::SaveToFile: couldn\'t open file "{fixtures/"case10/addonlist.txt"}" in path "NULL".':2}
            for line in lines[:-1]:assert line in allowed and allowed[line]>0,line;allowed[line]-=1
            assert wire.read_bytes()==wanted,(arch,repeat,len(wire.read_bytes()),len(wanted),next((i for i,(a,b) in enumerate(zip(wire.read_bytes(),wanted)) if a!=b),None))
            if arch=='x86':assert Path(str(wire)+'.physical.bin').read_bytes()==physical,(arch,repeat,len(Path(str(wire)+'.physical.bin').read_bytes()),len(physical),next((i for i,(a,b) in enumerate(zip(Path(str(wire)+'.physical.bin').read_bytes(),physical)) if a!=b),None))
            for index,digest_after in (after if arch=='x86' else before).items():
                output=fixtures/f'case{index}/addonlist.txt';assert (sha(output) if output.exists() else None)==digest_after,(arch,repeat,index)
            for path,digest_input in immutable.items():assert sha(path)==digest_input,path
            runs.append(dict(architecture=arch,repeat=repeat,wire=str(wire),sha256=sha(wire),physical=str(wire)+'.physical.bin' if arch=='x86' else None,physical_sha256=sha(str(wire)+'.physical.bin') if arch=='x86' else None,cases=12,persistence_executed=arch=='x86',runtime_warning_lines=len(lines)-1))
            expected_summary=dict(plan_bytes=len(wanted),plan_sha256=hashlib.sha256(wanted).hexdigest(),physical_bytes=len(physical),physical_sha256=hashlib.sha256(physical).hexdigest());print(f'PASS {arch} repeat{repeat}:12whole-maintenance/owned-plan states;'+('actual persistence/reload/failure and selected I/O lifetime verified' if arch=='x86' else 'original-independent native logical plan;input files unchanged'),flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    for build in builds.values():assert sha(build['executable'])==build['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_ADDON_LIST_MAINTENANCE_IO_AND_NATIVE64_LOGICAL_PLAN',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,engine_spans=spans,filesystem_spans=fs_spans,expected=expected_summary,editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['complete original101708D0 executes with genuine engine CRT TLS/locks,quote converter,lowIO/stdio initialization and retirement,real private filesystem and actual FileExists/RemoveFile/wb Open/Write/Close;all selected node/payload/string/vector/I/O owners balance,actual file persistence and genuine reload checked against independent expected bytes/trees',
        '12states:missing/empty/stale lists,new packages,eligible/ignored/dot loose folders,exact ExampleAddon default0 and lowercase variant default1,package-over-loose suppression,existing disabled/custom values/root/nested block preservation,case-sensitive pruning versus case-insensitive lookup,empty-string serialization omission,locked write and locked deletion failures preserving original file bytes',
        'owned64 pure maintenance plan uses existing typed KeyValues carrier and parser,actual native filesystem inventory supplied by test adapter,no original runtime inputs/imports;logical output matches original and independent Python,fresh strict0warning x86/x64 builds,two repeats each,native plan performs no writes/deletions'],
        boundaries=['guarded allocator/KV node storage with real symbol provider plus authenticated OS/tier0 services are explicit reference fixture inputs;normally initialized copied filesystem used,not a fake successful provider',
        'separate genuine-I/O profile does not remove/relax frozen whole-cache/whole-engine-image gates;this probe checks selected ownership,known I/O/quote fields and executable integrity,NOT every writable engine/provider byte',
        'native plan separates intended document/action from persistence outcome;actual filesystem persistence integration is unimplemented,not silently reported as native write success'],
        limitations=['ordinary bounded ASCII KeyValues block roots/filenames and selected12states;unsupported directives/numeric formats/large inventories/Unicode/concurrency/VPK archive validation remain unverified',
        'whole outer10171150 adjustment,registry transfer inside it,loose/VPK mount changes and whole10172200/outer10152880 startup remain incomplete;independent native filesystem/cache/editor integration and full SFM compatibility not achieved'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=expected_summary),indent=2))
if __name__=='__main__':main(sys.argv[1])
