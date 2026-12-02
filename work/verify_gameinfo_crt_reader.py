"""Genuine lowIO -> stdio -> document read -> retirement; owned64 comparison."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-filesystem-startup-audit1/audit-__wdtfhf/results.json';PIN='f68d0e38da6e869e965bd8268dd0374ce40708b93617c23190259f19ee85615d'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*values):return struct.pack('<'+'I'*len(values),*values)
def text(s):b=s.encode('ascii');return u(len(b))+b
def node(key,children=None,value=None):return dict(key=key,children=children or [],value=value)
def tree(n):
    value=n['value'];return text(n['key'])+u(1 if value is not None else 0)+(text(value) if value is not None else b'')+u(len(n['children']))+b''.join(tree(c) for c in n['children'])
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    def visit(path):
        p=Path(path).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.cpp','.h'):
            for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/name)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(name+'.py')).exists():visit(p.parent/(name+'.py'))
    for name in ['source_gameinfo_document_reader_candidate.h','probe_gameinfo_crt_reader.cpp','build_gameinfo_crt_reader.cmd','verify_gameinfo_crt_reader.py']:visit(ROOT/'work'/name)
    for p,h in protected.items():assert sha(p)==h,p
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-reader-io.local.txt',[
      ('whole lowIO initializer',0x102f11a2,0x102f13e7),('whole lowIO retirement',0x102f13e7,0x102f143a),
      ('whole stdio initializer',0x102e2e45,0x102e2ef6),('whole stdio retirement',0x102e2ef6,0x102e2f16),
      ('whole explicit document reader',0x10171fc0,0x101720c7),('whole CRT fopen',0x102e0621,0x102e0638),
      ('whole LoadFromBuffer wrapper',0x10256060,0x10256118),('whole buffer parser',0x10255be0,0x10256056),('whole tokenizer',0x102523e0,0x10252594)])
    transfer(im,0x102e449c,0x102f11a2);transfer(im,0x102e4505,0x102f13e7);assert im.word(0x1031bd84)==0x102e2e45 and im.word(0x1031bda0)==0x102e2ef6
    transfer(im,0x10172095,0x10256060);transfer(im,0x102560e9,0x10255be0);transfer(im,0x10255c97,0x102523e0);transfer(im,0x10255e07,0x102523e0)
    libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll']:
        shutil.copyfile(GAME/name,libs/name);protected[str(GAME/name)]=protected[str(libs/name)]=sha(GAME/name)
    pe=im.u32(60);at=im.offset(im.base+im.u32(pe+24+104));rows=[]
    while im.u32(at+12):
        module=im.string(im.base+im.u32(at+12));first=im.u32(at+16);original=im.u32(at);i=0
        while im.word(im.base+original+i*4):
            if module.lower()=='kernel32.dll':rows.append(imported_service(im,im.base+first+i*4))
            i+=1
        at+=20
    imports=run/'imports.local.txt';imports.write_text(''.join(f'{int(r["iat_va"],16):x} {r["symbol"]}\n' for r in rows));protected[str(imports)]=sha(imports)
    fixtures=run/'files';fixtures.mkdir();large='A'*9000
    payloads={'basic.txt':'"GameInfo" { "type" "multiplayer_only" }','nested.txt':'"GameInfo" { "FileSystem" { "SearchPaths" { "Game" "|gameinfo_path|." } } }','large.txt':'"Long" { "text" "'+large+'" }','empty.txt':'','invalid.txt':'}','whitespace.txt':' \t\r\n\v\f','comment.txt':'// no root\n// another comment','name.txt':'BareHeader','quoted-name.txt':'"Quoted Header"','quoted-empty.txt':'""','open.txt':'{','name-comment.txt':'Named // trailing comment'}
    expected=[node('GameInfo',[node('type',value='multiplayer_only')]),node('GameInfo',[node('FileSystem',[node('SearchPaths',[node('Game',value='|gameinfo_path|.')])])]),node('Long',[node('text',value=large)]),node(''),node('}'),node(''),node(''),node('BareHeader'),node('Quoted Header'),node(''),node('{'),node('Named'),None]
    for name,data in payloads.items():p=fixtures/name;p.write_bytes(data.encode('ascii'));protected[str(p)]=sha(p)
    want=b''.join(u(i,int(n is not None))+(tree(n) if n else b'') for i,n in enumerate(expected));(run/'expected.bin').write_bytes(want)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_gameinfo_crt_reader.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'gameinfo_crt_reader_{arch}.exe';digest=verify_pe(exe,machine,magic)
        imported=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
        (run/f'{arch}-imports.local.txt').write_text(imported);dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imported,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in [b'engine.dll',b'tier0.dll',b'vstdlib.dll'])
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll'),str(libs),str(imports),str(fixtures),str(wire)] if arch=='x86' else [str(exe),'-','-','-',str(fixtures),str(wire)]
            p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout[-1200:],p.stderr)
            assert json.loads(p.stdout.strip().splitlines()[-1])==dict(passed=True,files=len(expected))
            actual=wire.read_bytes();assert actual==want,(arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            runs.append(dict(architecture=arch,repeat=repeat,bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}:{len(expected)}files,real read/parse/cleanup',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for b in builds.values():assert sha(b['executable'])==b['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_GENUINE_CRT_FILE_READER_AND_NATIVE64_DOCUMENTS',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,spans=spans,kernel_imports=rows,expected=dict(files=len(expected),bytes=len(want),sha256=hashlib.sha256(want).hexdigest()),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['genuine lowIO/stdio startup and reverse teardown,actual descriptor/stream owners and complete stream pointer table;whole document reader uses real OS read-only open/read/close observed without return substitution;actual parsed node/payload inspection and deletion,all selected guarded storage balanced',
      'native actual file reads reuse existing owned complete-body parser plus a bounded header adapter;valid nested and9000byte scalar trees,zero-byte/trivia-only/single-token-header acceptance and missing-file outputs match original and independent Python;fresh strict x86/x64 zero warnings,two runs each,native no original runtime inputs/imports'],
      limitations=['bounded ASCII explicit small-file corpus;general malformed/partial/multiple-root/directive/binary grammar,CRT inherited descriptor variants/failure/concurrency and native original CRT ABI not established',
      'I/O owner and document cleanup proven,not independent complete engine-image byte prediction or global provider-heap instrumentation;whole gameinfo section/search startup/second-read tracking/map/server/world/editor workflows still unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))
if __name__=='__main__':main(sys.argv[1])
