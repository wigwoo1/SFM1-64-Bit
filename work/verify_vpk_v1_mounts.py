"""Genuine installed VPK add/remove/enumerate/readback vs owned native64 v1.

Owned fixtures only. Original binary bodies authenticate version1 selection and
mount ownership;public independent format cross-reference,not copied code:
https://github.com/ValvePython/vpk/blob/master/vpk/__init__.py
No version2/external chunk/editor/whole startup claim.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile,zlib
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests');BIN=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-addon-list-maintenance2/verify-kai0mueb/results.json';PIN='822f5b96d93aacab211945f09ee47290e498a021083a9522091ebd8e9db7db7e'
FILES=('source_vpk_v1_archive_candidate.h','probe_vpk_v1_mounts.cpp','build_vpk_v1_mounts.cmd','verify_vpk_v1_mounts.py')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def u(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    if isinstance(s,str):s=s.encode('ascii')
    return u(len(s))+s

def package(records):
    tree=bytearray();data=bytearray();groups={}
    for path,value,preload in records:
        directory,sep,filename=path.rpartition('/');stem,dot,extension=filename.rpartition('.')
        if not dot:stem,extension=filename,' '
        groups.setdefault(extension,{}).setdefault(directory or ' ',[]).append((stem,value,preload))
    for extension,paths in sorted(groups.items()):
        tree+=extension.encode()+b'\0'
        for directory,files in sorted(paths.items()):
            tree+=directory.encode()+b'\0'
            for stem,value,preload in sorted(files):
                assert 0<=preload<=len(value)
                tree+=stem.encode()+b'\0'+struct.pack('<IHHIIH',zlib.crc32(value),preload,0x7fff,len(data),len(value)-preload,0xffff)+value[:preload];data+=value[preload:]
            tree+=b'\0'
        tree+=b'\0'
    tree+=b'\0';return u(0x55aa1234,1,len(tree))+tree+data

def fixtures(root):
    a={'shared.txt':b'owned package A\n','nested/split.txt':b'preload-A|remaining-contents\n','preload.txt':b'all preload A\n','zero.dat':b'','only_a.txt':b'only-A\0binary\xff'}
    b={'shared.txt':b'owned package B\n','nested/split.txt':b'preload-B|different-body\n','preload.txt':b'all preload B\n','zero.dat':b'','only_b.txt':b'only-B\n'}
    for name,records in [('a',a),('b',b)]:
        values=[(path,value,len(value) if path=='preload.txt' else 10 if path=='nested/split.txt' else 0) for path,value in records.items()];(root/(name+'.vpk')).write_bytes(package(values))
    (root/'empty.vpk').write_bytes(package([]));(root/'guard.keep').write_bytes(b'owned archive guard\n')
    small=package([('one.txt',b'test',1)]);meta=12+len(b'txt\0 \0one\0')
    def changed(at,value):
        data=bytearray(small);data[at:at+len(value)]=value;return bytes(data)
    negatives=[b'',changed(0,u(0)),changed(4,u(2)),changed(8,u(0xffffffff)),small[:17],u(0x55aa1234,1,1)+b'x',u(0x55aa1234,1,11)+b'txt\0 \0one\0\0',changed(meta+16,b'\0\0'),changed(meta+6,b'\0\0'),changed(meta+8,u(0xffffffff)),changed(meta+4,b'\xff\xff'),package([('one.txt',b'first',0),('one.txt',b'second',0)]),u(0x55aa1234,1,2)+b'\0\0',package([('../escape.txt',b'bad',0)]),package([('x'*241+'.txt',b'bad',0)]),package([('odd'+chr(0xe9)+'.txt',b'bad',0)])]
    for i,data in enumerate(negatives):(root/f'bad{i}.vpk').write_bytes(data)
    state=[];wire=bytearray();sets={'a.vpk':a,'b.vpk':b};queries=['shared.txt','nested/split.txt','preload.txt','zero.dat','only_a.txt','only_b.txt','missing.txt']
    operations=[None,('add','a.vpk',1),('add','b.vpk',1),('add','a.vpk',0),('lower-add','a.vpk',1),('remove','a.vpk'),('remove','a.vpk'),('add','a.vpk',0),('remove','absent.vpk'),('add','empty.vpk',1),('remove','b.vpk'),('remove','a.vpk'),('remove','a.vpk')]
    for phase,operation in enumerate(operations):
        if operation:
            op,name,*position=operation
            if op=='remove':
                if name in state:state.remove(name)
            elif name!='empty.vpk' and (op=='add' or name not in state):state.insert(len(state) if position[0]==1 else 0,name)
        wire+=u(phase,len(state))+b''.join(text(v) for v in state)
        for query in queries:
            value=next((sets[name][query] for name in state if query in sets[name]),None);wire+=u(value is not None)+(text(value) if value is not None else b'')
    return bytes(wire),{str(p):sha(p) for p in root.iterdir()}

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;r=json.loads(PRIOR.read_text());protected=dict(r['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in r['builds'].values():protected[b['executable']]=b['sha256']
    for row in r['runs']:
        protected[row['wire']]=row['sha256']
        if row['physical']:protected[row['physical']]=row['physical_sha256']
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
    fs,evidence=verify_installed_ranges(BIN/'filesystem_stdio.dll',run/'whole-vpk-services.local.txt',[
        ('whole public AddVPKFile',0x10008d40,0x10008f11),('whole public RemoveVPKFile',0x10005ae0,0x10005bdf),('whole public GetVPKFileNames',0x10008f20,0x10008ff4),
        ('whole real packed-store constructor/header reader',0x1002f670,0x1002fb9b),('whole actual empty-archive predicate',0x1002d500,0x1002d50d),('whole packed-store directory index initializer',0x1002e010,0x1002e11f),
        ('whole absolute path preparation',0x10025920,0x10025ac7),('whole ASCII lowercasing including locale alternative',0x100448f5,0x10044952),('whole path lowercasing adapter',0x10024f50,0x10024f59),('whole case-sensitive string comparison',0x10024e80,0x10024eb7)])
    assert [fs.word(0x10048074+i*4) for i in (110,111,112)]==[0x10008d40,0x10005ae0,0x10008f20]
    assert fs.string(0x1004a100)=='%s_dir.vpk' and fs.string(0x1004a1ac)=='Unknown version %d for vpk %s'
    for at,target in [(0x10008de0,0x1002f670),(0x10008ded,0x1002d500),(0x10008e00,0x1002f1b0),(0x10005b8d,0x1002f1b0),(0x1002fb6a,0x1002e010)]:transfer(fs,at,target)
    libs=run/'providers';libs.mkdir()
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        dest=libs/name;shutil.copyfile(BIN/name,dest);protected[str(BIN/name)]=protected[str(dest)]=sha(dest)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_vpk_v1_mounts.cmd'),str(run)],capture_output=True,text=True,cwd=ROOT,timeout=300);(run/'build-console.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    builds={};runs=[];expected=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/f'{arch}-build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/f'vpk_v1_mounts_{arch}.exe';digest=verify_pe(exe,machine,magic);listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/f'{arch}-imports.local.txt').write_text(listing);dlls=[s.lower() for s in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert b'filesystem_stdio.dll' not in exe.read_bytes().lower()
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            current=run/f'{arch}-{repeat}';current.mkdir();root=current/'fixtures';root.mkdir();wanted,immutable=fixtures(root);protected.update(immutable);wire=current/'actual.bin';(current/'expected.bin').write_bytes(wanted)
            p=subprocess.run([str(exe),str(libs) if arch=='x86' else '-',str(root),str(wire)],cwd=current,capture_output=True,text=True,input='',timeout=90,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(passed=True,states=13);assert not p.stderr,p.stderr
            actual=wire.read_bytes();assert actual==wanted,(arch,repeat,len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None))
            for path,h in immutable.items():assert sha(path)==h,path
            runs.append(dict(architecture=arch,repeat=repeat,wire=str(wire),sha256=sha(wire),states=13,native_rejections=16 if arch=='x64' else 0));expected=dict(bytes=len(wanted),sha256=hashlib.sha256(wanted).hexdigest());print(f'PASS{arch}repeat{repeat}:13mount/order/duplicate/remove/readback states',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    result=dict(status='VERIFIED_BOUNDED_GENUINE_VPK_V1_MOUNTS_AND_NATIVE64_ARCHIVE_OWNERS',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,filesystem_spans=evidence,expected=expected,editor_dependencies_unchanged=543,editor_rebuilt=False,
        verified=['normally loaded copied original filesystem uses whole actual public archive add/remove/names and packed-store constructor/directory index;actual GAME rb Open/Read/Close reads owned archive bytes,not fake mount callbacks or opaque extension specimens',
        'owned independent native64 version1 inline/preload archive and mount ownership with actual read-only file adapter;2architectures x2runs x13states,7queries each,independent Python result;tail/head order,mixed-case add duplicates/lowercase add deduplicates,remove consumes first match only,missing/repeated remove,empty archive ignored,shared/unique/nested/preload/split/zero/binary/missing file results;16native malformed/unsupported input refusals preserve mounted state per run',
        'original GetVPKFileNames returned strings/vector retired through actual matching provider IMemAlloc Free,all archive records explicitly removed before DLL teardown;provider executable bytes and fixture input hashes unchanged'],
        boundaries=['original provider heaps/whole writable state or all OS handle counts not independently instrumented;no claim full provider heap balance from selected engine allocator count0',
        'admitted bounded ordinary ASCII version1 inline archive snapshots only;native rejects unsupported version/external chunks/unsafe extents,does not extract or write;CRC metadata present in valid fixtures but checksum validation is not implemented/claimed'],
        limitations=['external numbered chunks/version2/Unicode/archive corruption/concurrent changes/large files and combined loose/VPK filesystem precedence remain unverified',
        'whole10171150 addon adjustment and its registry/list/cache composition,whole10172200/outer10152880,production native filesystem/editor integration/full SFM remain incomplete'],format_cross_reference='https://github.com/ValvePython/vpk/blob/master/vpk/__init__.py')
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=expected),indent=2))
if __name__=='__main__':main(sys.argv[1])
