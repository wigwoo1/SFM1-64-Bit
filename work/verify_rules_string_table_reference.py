"""Authenticate and execute the genuine rules-publication table dependency.

This gate proves an original x86 service only. It does not run the public rules
creation wrapper and must not be reported as a native x64 implementation.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-native-unified-final-rules/verify-2r8nmi1e/results.json'
PIN='13eb0b48e636c96858c63b918b0fac6e37c9fcd32ee564db1dd8268e88851b5b'
DUMP=Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    """Authored from whole constructor stores and one-entry publication contract.

    All 64 original table-owner bytes are checked, including allocation poison
    in the three untouched flag-word bytes. Pointer tokens label actual checked
    class/name/dictionary identities, not a claim about native representation.
    """
    owner=bytearray(64)
    for offset,value in ((0,0x701),(8,0x702),(0xc,1),(0x1c,0xa5a5a5a0),(0x38,0x703)):
        struct.pack_into('<I',owner,offset,value)
    result=bytearray();labels=[]
    def text(value):return struct.pack('<I',len(value))+value
    for phase,payload in enumerate((None,b'CTFGameRules\0',b'CTFGameRules\0',b'cTfGaMeRuLeS\0')):
        labels.append((len(result),f'phase {phase} header/count/open/live heap owners'))
        # CRT thread + table/name/dictionary/container vector; adding an entry
        # retains tree storage, its copied key, and its copied user-data owner.
        result+=struct.pack('<4I',phase,1,0,5 if payload is None else 8)
        labels.append((len(result),f'phase {phase} complete original owner'))
        result+=owner
        result+=text(b'GameRulesCreation')+struct.pack('<4I',0,0 if payload is None else 1,1,0)
        if payload is not None:
            labels.append((len(result),f'phase {phase} actual key/copied classname data'))
            result+=text(b'classname')+text(payload)
    assert len(result)==558
    return bytes(result),labels

def guards():
    assert sha(PRIOR)==PIN
    prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for name,digest in protected.items():assert sha(name)==digest,name
    def visit(path):
        path=Path(path).resolve()
        if str(path) in protected:return
        protected[str(path)]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                sibling=path.parent/(module+'.py')
                if sibling.exists():visit(sibling)
    for name in ('probe_rules_string_table_reference.cpp','build_rules_string_table_reference.cmd','verify_rules_string_table_reference.py'):visit(ROOT/'work'/name)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543
    for name,digest in deps.items():assert sha(ROOT/name)==digest;protected[str(ROOT/name)]=digest
    return protected

def authenticate(run):
    engine=GAME/'bin/engine.dll';server=GAME/'tf/bin/server.dll'
    e,engine_spans=verify_installed_ranges(engine,run/'engine-service-ranges.local.txt',[
        ('complete registered container initializer',0x1030fc60,0x1030fc76),
        ('complete interface registration initializer',0x1030fc80,0x1030fc95),
        ('complete interface registry insertion',0x10251cc0,0x10251ce2),
        ('complete interface registry lookup',0x10251cf0,0x10251d5e),
        ('complete singleton getter',0x101ae710,0x101ae716),
        ('complete container constructor',0x101aa8d0,0x101aa8f6),
        ('complete creation window setter',0x101a8fe0,0x101a8fed),
        ('complete create table method',0x101ae150,0x101ae258),
        ('complete find table by name',0x101a9790,0x101a97d9),
        ('complete find table by index',0x101a97e0,0x101a97ff),
        ('complete table count getter',0x101ae870,0x101ae874),
        ('complete table constructor',0x101ad830,0x101ad970),
        ('complete add string method',0x101a9260,0x101a947b),
        ('complete string user data getter',0x101a8e10,0x101a8e42),
        ('complete copied user data comparison and replacement',0x101ae660,0x101ae706),
        ('complete change notification',0x101a8dc0,0x101a8e06),
        ('complete dictionary lookup',0x101ad500,0x101ad59e),
        ('complete dictionary insertion',0x101ad730,0x101ad795),
        ('complete dictionary key hash',0x101ac610,0x101ac69c),
        ('complete table deleting destructor',0x101a9200,0x101a9252),
        ('complete dictionary destructor',0x101ad7a0,0x101ad800),
        ('complete dictionary deleting destructor',0x101ad800,0x101ad821),
        ('complete remove all tables',0x101a9e90,0x101a9edf),
        ('complete container destructor',0x101aa900,0x101aa91e),
        ('complete registered container cleanup',0x10318390,0x1031839a)])
    s,server_spans=verify_installed_ranges(server,run/'server-publication-ranges.local.txt',[
        ('complete rules registration initializer',0x1042c100,0x1042c115),
        ('complete rules registry insertion',0x10151920,0x10151942),
        ('complete creation table helper',0x10151950,0x10151970),
        ('complete public rules creation wrapper STATIC ONLY',0x10151970,0x10151a22),
        ('complete post-create target STATIC ONLY',0x1002ac90,0x1002ac91)])
    assert e.word(0x1031b7c8)==0x1030fc60 and e.word(0x1031b7cc)==0x1030fc80
    assert e.string(0x1035db80)==s.string(0x10495cb4)=='VEngineServerStringTable001'
    assert s.string(0x10496b7c)=='GameRulesCreation' and s.string(0x104655c0)=='classname'
    assert e.word(0x101ae711)==0x10665658
    assert e.word(0x1035d5bc+4)==0x101ae150 and e.word(0x1035d32c+0x20)==0x101a9260
    for table,type_name in ((0x1035d5bc,'.?AVCNetworkStringTableContainer@@'),(0x1035d32c,'.?AVCNetworkStringTable@@'),(0x1035d88c,'.?AVCNetworkStringDict@@')):
        assert e.string(e.word(e.word(table-4)+12)+8)==type_name
    assert s.word(0x10506404+0x204)==0x1002ac90
    assert s.b[s.offset(0x1002ac90):s.offset(0x1002ac90)+1]==b'\xc3'
    return dict(engine=engine_spans,server=server_spans,engine_sha256=sha(engine),server_sha256=sha(server))

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve())
    directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    protected=guards();evidence=authenticate(run)
    for name,source in (('engine.dll',GAME/'bin/engine.dll'),('server.dll',GAME/'tf/bin/server.dll')):
        shutil.copyfile(source,run/name);assert sha(run/name)==sha(source);protected[str(run/name)]=sha(source)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_rules_string_table_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr)
    log=(run/'build.log').read_text() if (run/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log,build.stdout,build.stderr)
    assert not re.search(r'\b(?:warning|error)\s+[A-Z]?\d+',log,re.I),log
    exe=run/'rules_string_table_reference_x86.exe';exe_hash=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,timeout=60,check=True).stdout
    (run/'imports.local.txt').write_text(imports)
    dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    expected,labels=oracle();(run/'expected.bin').write_bytes(expected);(run/'wire-labels.local.json').write_text(json.dumps(labels,indent=2))
    runs=[]
    for repeat in range(2):
        out=run/f'state-{repeat}.bin'
        p=subprocess.run([str(exe),str(run/'engine.dll'),str(run/'server.dll'),str(out)],cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        report=json.loads(p.stdout);assert report==dict(passed=True,snapshots=4,publications=3,tables=1,native64=False,public_rules_wrapper_executed=False),report
        actual=out.read_bytes()
        if actual!=expected:
            at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
            raise AssertionError(dict(first_difference=at,label=next((label for offset,label in reversed(labels) if offset<=at),'header'),actual_size=len(actual),expected_size=len(expected)))
        runs.append(dict(repeat=repeat,result=report,wire_sha256=sha(out)))
    changed=[name for name,digest in protected.items() if sha(name)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_RULES_STRING_TABLE_SERVICE',verified_utc=datetime.now(timezone.utc).isoformat(),
        executable=str(exe),executable_sha256=exe_hash,build_warnings=0,direct_imports=dlls,runs=runs,
        wire_bytes=len(expected),wire_sha256=sha(run/'expected.bin'),static_evidence=evidence,guarded_inputs=protected,
        editor_dependencies_unchanged=543,editor_rebuilt=False,native64_implementation=False,public_rules_wrapper_executed=False,
        verified=['actual engine CRT initialization and retirement; original modules read-only, cloned only to private D outputs',
          'actual registered singleton constructor, cleanup registration, interface registration/lookup and missing-interface result',
          'actual rebased server CTF factory registration and entire original server table-creation helper calls genuine engine table creator',
          'actual one-entry GameRulesCreation table, name/index lookup and invalid index guards; live container creation window opened/closed by original setter',
          'three actual AddString calls with classname and original query spelling as copied user data; mutation of supplied first buffer cannot modify stored copy',
          'identical payload preserves storage, changed payload retires previous allocation, readback compares all bytes including terminator',
          'four complete64byte owner snapshots/padding and logical API results match a separate558byte authored expectation twice',
          'actual registered destructor retires table, dictionary, copied names/user data and container vector; all heap owners balanced and redzones/retired poison intact',
          'entire rebased server image matches independently predicted initial bytes except five exactly predicted data values; both original executable sections unchanged'],
        limitations=['x86 original reference dependency only; no native string-table implementation or public rules creation wrapper execution',
          'one table, capacity1, server-side publication, tick0, fixed user data0/0, no callbacks, no client-side/baseline/network serialization domain',
          'creation-disabled/duplicate-table/full-table/null-string/error/allocation-failure cases are not executed; do not infer safe behavior from happy-path success',
          'complete selected function spans authenticated; not a general whole-engine data-image oracle, full dictionary tree/unused-capacity oracle or general teardown proof',
          'server retains original table pointer after engine retirement; stale identity checked only, never dereferenced; cross-world replacement/full editor integration remains unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=exe_hash,wire_sha256=result['wire_sha256'],guarded_inputs=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
