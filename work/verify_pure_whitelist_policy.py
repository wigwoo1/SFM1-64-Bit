"""Effective disk/CRC policy, real absolute conversion and native typed ownership."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_pure_whitelist_rules import fixtures as rule_fixtures,oracle as rule_oracle,input_bytes,authenticate as rules_authenticate
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-crc3/verify-patetq1l/results.json'
PIN='052b4a97a8d2e5590c93fed1d91a092c0324a259ddbc98aaff6f128a1aa1005f'
REPORT=dict(passed=True,profiles=3,states=21)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*v):return struct.pack('<'+'I'*len(v),*v)
def text(s):
    b=s.encode('ascii');return uint(len(b))+b
def norm(s):return s.lower().replace('/','\\')

def fixtures():
    cases=rule_fixtures()
    for case in cases:
        original=case['queries']; extra=['','sound','models','materials','SOUND','soundx/file','model/file','materialsX/a','config/file','./materials/file','/materials/file','\\models\\file','C:/outside/missing.bin']
        for name in ['sound','models','materials']:
            for spelling in [name,name.upper(),name.title()]:
                for slash in ['/','\\']:
                    extra += [spelling+slash,spelling+slash+'missing.file',spelling+slash+'deep'+slash+'file']
        relative=original+extra+['models/deep/','materials/sub/','materials/sub/deep/','materials/sub/deep\\']
        absolute=[]
        for query in original[:14]+['models/hero.mdl','models/missing.mdl','materials/sub/exact.vmt','materials/sub/deep/b.vmt','missing/file','cfg/exact.cfg','long/'+('x'*254)]:
            absolute += ['@ROOT@/'+query,'@ROOT_UPPER@\\'+query.upper().replace('/','\\'),'@OUTSIDE@/'+query]
        absolute+=['@ROOT@','@OUTSIDE@','@ROOT@/alive.txt']
        case['queries']=relative+absolute
    return cases

def oracle(cases):
    # Reuse the frozen independent rule-parser model, with no query predictions.
    raw,prior=rule_oracle([dict(batches=c['batches'],queries=[]) for c in cases]);at=0
    def number():
        nonlocal at
        v=struct.unpack_from('<I',raw,at)[0];at+=4;return v
    def string():
        nonlocal at
        n=number();v=raw[at:at+n].decode('ascii');at+=n;return v
    output=bytearray();queries=conversions=0
    for _ in range(21):
        profile,phase,live,sequence,mode,count=[number() for _ in range(6)];rows=[]
        output+=uint(profile,phase,live,sequence,mode,count)
        for _ in range(count):
            category=number();key=string();seq,disk,crc=number(),number(),number()
            rows.append(dict(category=category,key=key,sequence=seq,disk=disk,crc=crc))
            output+=uint(category)+text(key)+uint(seq,disk,crc)
        assert number()==0
        active=cases[profile]['queries'] if live else [];output+=uint(len(active))
        for query in active:
            absolute=query.startswith(('@ROOT@','@ROOT_UPPER@','@OUTSIDE@','/','\\')) or (len(query)>1 and query[1]==':')
            success=False;converted='@unchanged@';path=query[:259]
            for marker in ('@ROOT@','@ROOT_UPPER@'):
                if query.startswith(marker) and len(query)>len(marker) and query[len(marker)] in '/\\':success=True;path=norm(query[len(marker)+1:])[:259];converted=path
            normalized=norm(path);separator=normalized.rfind('\\',0,max(0,len(normalized)-1));directory=normalized[:separator+1] if separator>=0 else ''
            eligible=[r for r in rows if (not absolute or success) and ((r['category']==0 and norm(r['key'])==normalized) or (r['category']==2 and directory and norm(r['key'])==directory) or (r['category']==1 and r['key'] and directory.startswith(norm(r['key']))))]
            winner=max(eligible,key=lambda r:r['sequence']) if eligible else None
            restricted=any(norm(query).startswith(prefix+'\\') for prefix in ['sound','models','materials'])
            disk=not restricted if mode else not winner or bool(winner['disk']);crc=not mode and winner is not None and bool(winner['crc'])
            output+=uint(winner is not None,winner['sequence'] if winner else 0,winner['disk'] if winner else 0,winner['crc'] if winner else 0,disk,crc,restricted)
            n=(1 if mode else 3) if absolute else 0;output+=uint(n)
            for _ in range(n):output+=uint(success)+text(converted)
            conversions+=n;queries+=1
        warnings=[string() for _ in range(number())];output+=uint(len(warnings))+b''.join(text(s) for s in warnings)
    assert at==len(raw)
    return bytes(output),dict(queries=queries,conversions=conversions,warnings=prior['warnings'])

def authenticate(run):
    previous=rules_authenticate(run)
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'effective-policy.local.txt',[
      ('whole effective disk policy',0x101b3500,0x101b353d),('whole effective CRC policy',0x101b3540,0x101b3569),
      ('whole all-mode prefix predicate',0x101b1b60,0x101b1c16),('whole ASCII case-insensitive comparison',0x10250250,0x102502ce),
      ('whole absolute path predicate',0x10251260,0x10251282),('whole directory extractor',0x10250ee0,0x10250f4e)])
    names=[im.string(im.word(0x1040b0a8+4*i)) for i in range(3)];assert names==['sound','models','materials']
    transfer(im,0x101b3513,0x101b1b60);transfer(im,0x101b1bc5,0x10250250)
    fs,paths=verify_installed_ranges(GAME/'filesystem_stdio.dll',run/'real-path-conversion.local.txt',[
      ('whole full-to-relative adapter',0x10001b00,0x10001b1f),('whole search-root conversion',0x10003eb0,0x100040f9)])
    assert fs.word(0x10048074+0x94)==0x10001b00 and fs.word(0x10048074+0x168)==0x10003eb0
    return dict(prior=previous,effective_spans=spans,path_spans=paths,restricted_prefixes=names,scope='whole populated owner and actual embedded disk/CRC interfaces,all-mode helper and real single-directory path conversion;no retained callback service/full map-name startup')


def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for entry in prior['builds'].values():protected[entry['executable']]=entry['sha256']
    def visit(p):
        p=Path(p).resolve()
        if str(p) in protected:return
        protected[str(p)]=sha(p)
        if p.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
                if (p.parent/(module+'.py')).exists():visit(p.parent/(module+'.py'))
    for name in ['source_pure_whitelist_policy_candidate.h','probe_pure_whitelist_policy.cpp','build_pure_whitelist_policy.cmd','verify_pure_whitelist_policy.py']:visit(ROOT/'work'/name)
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:protected[str(GAME/name)]=sha(GAME/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:
        p=libs/name;shutil.copyfile(GAME/name,p);protected[str(p)]=sha(GAME/name)
    cases=fixtures();fixture=run/'fixture.bin';fixture.write_bytes(input_bytes(cases));protected[str(fixture)]=sha(fixture)
    want,details=oracle(cases);(run/'expected.bin').write_bytes(want);(run/'expected-states.local.json').write_text(json.dumps(details,indent=2)+'\n')
    files=run/'disposable-files';files.mkdir();alive=files/'alive.txt';alive.write_bytes(b'borrowed filesystem alive\n');protected[str(alive)]=sha(alive)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_pure_whitelist_policy.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('pure_whitelist_policy_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(fixture),str(wire),str(files)]
            p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=90,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==REPORT;actual=wire.read_bytes()
            if actual!=want:raise AssertionError((arch,repeat,'independent state/lookup/diagnostic mismatch',len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
            if arch=='x64':assert actual==(run/f'x86-{repeat}.bin').read_bytes()
            runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}: 21states, {details["queries"]} policy queries, {details["conversions"]} actual path conversions, caller bytes/ownership/cleanup',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_EFFECTIVE_WHITELIST_POLICY_AND_REAL_ABSOLUTE_CONVERSION',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(bytes=len(want),sha256=hashlib.sha256(want).hexdigest(),queries=details['queries'],warnings=details['warnings'],conversions=details['conversions'],profiles=3,states=21),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=["genuine populated owner,whole disk/CRC wrappers,whole all-mode predicate and real directory-backed filesystem conversion;actual observers resume original instructions without changing returns","native typed policy/path service/rule owner have full-width real pointers and share the same borrowed filesystem authority;independent Python predicts all states/selected rules/results/path-call counts and relative output","sound/models/materials case-insensitive separator-boundary prefix policy;all-mode receives raw absolute names without conversion;default disk allow and CRC false for unmatched/conversion-failed paths;real conversion does not require file existence","whole directory extractor starts before final character: trailing separator matches parent-directory wildcards while exact-key lookup preserves full normalized path;new typed facade corrects this case without editing frozen prior owner","fresh strict x86/x64 zero warnings twice each;guarded allocations/caller bytes/code/provider/whole-engine CRT-NIL lifetimes preserved"],
      limitations=["single directory root and ASCII paths;generic multi-root/archive/links/Unicode/path-ID and failing allocation profiles not established","not RegisterFileWhitelist retention/full map-name/server/entity/world/editor integration;original read-only and editor dependencies unchanged"])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))

if __name__=='__main__':main(sys.argv[1])
