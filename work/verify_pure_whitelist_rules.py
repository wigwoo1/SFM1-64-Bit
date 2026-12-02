"""Paired populated whitelist owner, caller KeyValues and relative lookup gate.

No original application launch. Original modules are copied read-only to the
dedicated private test directory; no original machine code is embedded here.
This does not execute the enclosing map-name or complete map-start routines.
"""
import hashlib,json,random,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer
from audit_standard_entity_creation_dependencies import initial_image_word

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-server-storage3/verify-p180b10r/results.json'
PIN='9ddd0edb7ac46109dbc00bd8656d876d4410c35da23b5be4e2eb039e28332328'
REPORT=dict(passed=True,profiles=3,states=21)

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*values):return struct.pack('<'+'I'*len(values),*values)
def text(s):
    b=s.encode('ascii');return uint(len(b))+b

def fixtures():
    rules=[('materials/...','from_steam',1),('materials/*.*','allow_from_disk',1),
      ('materials/sub/*.*','check_crc',1),('materials/sub/exact.vmt','allow_from_disk+check_crc',1),
      ('materials/sub/...','from_steam+ALLOW_FROM_DISK+check_crc',1),
      ('models/...','ALLOW_FROM_DISK+CHECK_CRC',1),('models/hero.mdl','FROM_STEAM',1),
      ('cfg/exact.cfg','check_crc',1),('...','allow_from_disk',1),('*.*','check_crc',1),
      ('unknown/file','odd+allow_from_disk+other',1),('space/file',' allow_from_disk +check_crc',1),
      ('empty/file','+++',1),('long/'+('x'*254),'allow_from_disk',1),
      ('truncated/'+('y'*265),'check_crc',1)]
    tokens=['from_steam','allow_from_disk','check_crc','allow_from_disk+check_crc','from_steam+check_crc','++allow_from_disk++','']
    for i in range(24):
        for j,suffix in enumerate(['...','*.*','exact.vmt']):rules.append((f'assets/pack{i:02}/'+suffix,tokens[(i+j)%len(tokens)],1))
    queries=['materials/a.vmt','materials/sub/exact.vmt','materials/sub/deep/b.vmt','models/hero.mdl','models/deep/item.mdl','cfg/exact.cfg','missing/file','root.file','unknown/file','space/file','empty/file','new/item','a/deep/file','empty']
    queries+=['long/'+('x'*254),'truncated/'+('y'*270)]
    for i in range(24):
        for suffix in ['exact.vmt','other.vmt','deep/exact.vmt','deep/more/other','EXACT.VMT','deeper/file']:
            queries.append(f'assets/pack{i:02}/'+suffix)
    queries+=['MATERIALS\\SUB\\EXACT.VMT','MODELS\\HERO.MDL','materials\\sub\\unknown','cfg/other','assets/pack01x/other']
    result=[]
    for profile in range(3):
        ordered=list(rules)
        if profile==1:ordered.reverse()
        if profile==2:random.Random(0x57544c).shuffle(ordered)
        batches=[ordered[:43]+[('skipped_block','',0)],ordered[43:]+[('skipped_second_block','',0)],
          [('materials/sub/exact.vmt','CHECK_CRC',1),('materials/...','allow_from_disk',1),('new/*.*','from_steam',1),('empty','',1),('a/...','++allow_from_disk++check_crc++',1)]]
        result.append(dict(batches=batches,queries=queries))
    return result

def input_bytes(cases):
    b=uint(len(cases))
    for case in cases:
        for batch in case['batches']:
            b+=uint(len(batch))
            for key,value,kind in batch:b+=text(key)+text(value)+uint(kind)
        b+=uint(len(case['queries']))+b''.join(text(q) for q in case['queries'])
    return b

def oracle(cases):
    wire=bytearray();details=[];query_count=warning_count=0
    for profile,case in enumerate(cases):
        sequence=0;mode=0;records=[]
        for phase in range(7):
            warnings=[]
            if phase in (1,2,4):
                for key,value,kind in case['batches'][2 if phase==4 else phase-1]:
                    if kind==0:continue
                    name=key[:259].replace('/','\\');parts=[s for s in value.split('+') if s];folded={s.lower() for s in parts}
                    for token in parts:
                        if token.lower() not in ('from_steam','allow_from_disk','check_crc'):warnings.append('Unknown modifier in whitelist file: '+token+'.\n')
                    disk=int('allow_from_disk' in folded);crc=int('check_crc' in folded)
                    if 'from_steam' in folded and (disk or crc):
                        disk=crc=0;warnings+=['Whitelist: from_steam not compatible with other modifiers (used on '+name+').\n','           Other markers removed.\n']
                    pieces=name.rsplit('\\',1);base=pieces[-1];category=1 if base=='...' else 2 if base=='*.*' else 0
                    stored=(pieces[0]+'\\' if len(pieces)==2 else '') if category else name
                    assert all((r['category'],r['key'].lower())!=(category,stored.lower()) for r in records)
                    records.append(dict(category=category,key=stored,sequence=sequence,disk=disk,crc=crc));sequence=(sequence+1)&65535
            if phase==3 or (phase==5 and profile==0):records=[];mode=1
            if phase==6:records=[];sequence=mode=0
            ordered=sorted(records,key=lambda r:(r['category'],r['key'].lower()))
            wire+=uint(profile,phase,int(phase!=6),sequence,mode,len(ordered))
            for r in ordered:wire+=uint(r['category'])+text(r['key'])+uint(r['sequence'],r['disk'],r['crc'])
            wire+=uint(len(case['queries']) if phase!=6 else 0)
            if phase!=6:
                for query in case['queries']:
                    path=query[:259].replace('/','\\').lower();at=path.rfind('\\');directory=path[:at+1] if at>=0 else ''
                    eligible=[r for r in records if (r['category']==0 and r['key'].lower()==path) or (r['category']==2 and directory and r['key'].lower()==directory) or (r['category']==1 and r['key'] and directory.startswith(r['key'].lower()))]
                    winner=max(eligible,key=lambda r:r['sequence']) if eligible else None
                    wire+=uint(int(winner is not None),winner['sequence'] if winner else 0,winner['disk'] if winner else 0,winner['crc'] if winner else 0);query_count+=1
            wire+=uint(len(warnings))+b''.join(text(s) for s in warnings);warning_count+=len(warnings)
            details.append(dict(profile=profile,phase=phase,rules=len(ordered),sequence=sequence,all_mode=mode,warnings=warnings))
    return bytes(wire),dict(states=details,queries=query_count,warnings=warning_count)

def authenticate(run):
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-whitelist-services.local.txt',[
      ('whole factory',0x101b3570,0x101b35ba),('whole constructor',0x101b31a0,0x101b3252),
      ('whole release',0x101b35c0,0x101b35dc),('whole destructor',0x101b3260,0x101b32c8),
      ('whole populated rules parser',0x101b36b0,0x101b3978),('whole rule lookup',0x101b3390,0x101b34f7),
      ('whole candidate priority selector',0x101b3130,0x101b319e),('whole all-files clearing policy',0x101b2d30,0x101b2d54),
      ('whole tree key and rule cleanup',0x101b2cd0,0x101b2d2d),('whole copied key/rule tree insertion',0x101b3600,0x101b36ac),
      ('whole case-insensitive key comparator',0x1000ce30,0x1000ce60),('whole KeyValues string setter',0x102536e0,0x10253701),
      ('whole FirstInorder with genuine lazy NIL sentinel initialization',0x101b2540,0x101b25d9),
      ('whole engine interface forwarding getter identifying the filesystem global',0x1005bac0,0x1005bae2)])
    strings={hex(a):im.string(a) for a in [0x1035e65c,0x1035e668,0x1035e780,0x1031e4bc,0x10335b64,0x1034e108,0x1035e754,0x1035e708,0x1035e6e0]}
    assert list(strings.values())[:6]==['from_steam','allow_from_disk','check_crc','+','...','*.*']
    for at,target in [(0x101b3587,0x101b31a0),(0x101b35cc,0x101b3260),(0x101b3921,0x101b3600),(0x101b3443,0x101b3130),(0x101b3465,0x101b3130)]:transfer(im,at,target)
    assert im.word(0x101b3224)==0x1035e698 and im.word(0x101b322e)==0x1035e6a4
    assert im.string(im.word(0x1005bac7))=='VFileSystem017' and im.word(0x1005badc)==0x10643f20
    assert im.word(0x1040e920)==im.word(0x1005bac7) and im.word(0x1040e924)==0x10694174
    nil_initial=[initial_image_word(im,0x10667cbc+i*4) for i in range(5)]
    assert all(item['value']=='0x0' for item in nil_initial)
    for at,target in [(0x101b2564,0x10667cbc),(0x101b256a,0x10667cc0),(0x101b2570,0x10667cc4),(0x101b2576,0x10667cc8),(0x101b255e,0x10667ccc)]:assert im.word(at)==target
    return dict(spans=spans,strings=strings,lazy_nil_initial=nil_initial,lazy_nil_final=[4294967295]*3+[1,1],filesystem_identity=dict(interface='VFileSystem017',runtime_global='0x10643f20',engine_forwarding_getter='0x1005bac0..0x1005bae1',tier_binding_row='0x1040e920',tier_alias_destination='0x10694174',correction='runtime global is filesystem,not game DLL;whole engine acquisition/Connect not executed'),scope='whole owner/parser/relative lookup/clear/destructor execute; absolute filesystem conversion,CRC,map-name wrapper not executed; genuine filesystem borrowed and independently exercised before/after each lifetime')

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
    for name in ['source_pure_whitelist_rules_candidate.h','probe_pure_whitelist_rules.cpp','build_pure_whitelist_rules.cmd','verify_pure_whitelist_rules.py']:visit(ROOT/'work'/name)
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:protected[str(GAME/name)]=sha(GAME/name)
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir()
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:
        p=libs/name;shutil.copyfile(GAME/name,p);protected[str(p)]=sha(GAME/name)
    cases=fixtures();fixture=run/'fixture.bin';fixture.write_bytes(input_bytes(cases));protected[str(fixture)]=sha(fixture)
    want,details=oracle(cases);(run/'expected.bin').write_bytes(want);(run/'expected-states.local.json').write_text(json.dumps(details,indent=2)+'\n')
    files=run/'disposable-files';files.mkdir();alive=files/'alive.txt';alive.write_bytes(b'borrowed filesystem alive\n');protected[str(alive)]=sha(alive)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_pure_whitelist_rules.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('pure_whitelist_rules_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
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
            runs.append(dict(architecture=arch,repeat=repeat,output=str(wire),bytes=len(actual),sha256=sha(wire)));print(f'PASS {arch} repeat{repeat}: 21states, {details["queries"]} real rule lookups, caller bytes/ownership/cleanup',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_POPULATED_PURE_WHITELIST_RULE_OWNERSHIP_AND_RELATIVE_LOOKUP',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(bytes=len(want),sha256=hashlib.sha256(want).hexdigest(),queries=details['queries'],warnings=details['warnings'],profiles=3,states=21),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole genuine factory/constructor,nonempty parser,relative lookup,all-files clear and populated/empty retirement execute;actual KeyValues nodes/strings and genuine borrowed initialized VFileSystem017;no fabricated original owner/tree/record state or success callbacks',
      'three order profiles and two accumulated batches,then clear/reparse,repeat clear or populated release;exact/directory/recursive rules,latest-sequence precedence,ASCII case/slash conversion,259byte truncation,unknown/conflicting/empty modifiers,skipped nested blocks;independent Python/native/original complete semantic stream',
      'whole factory140byte owner independently predicted including poison padding;all non-tree/sequence/mode bytes preserved throughout;all active tree nodes/copy keys/4byte rules uniquely reachable and counted;real guarded tree backing extents;all selected allocations and caller KeyValues/CRT retirement balanced;whole engine image outside authenticated lazy NIL sentinel and CRT changes unchanged,provider code unchanged;every live selected allocation and caller query byte unchanged across lookup batches',
      'every caller KeyValues node/payload byte unchanged by parser,then caller disposes all input nodes while owner keys/rules stay live;borrowed filesystem independently exercised before and after every owner lifetime;native fullwidth owner/records/keys/borrowed context above4GiB,no original runtime inputs/imports',
      'fresh strict x86/x64 buildszero warnings,two runs each;previous accepted artifacts and543editor dependencies unchanged;original read-only;no application/GUI launch or editor rebuild/runtime test'],
      limitations=['independent native typed rule service,not complete sv_pure,original ABI or full CGameServer/map startup;original140byte extent is observed factory allocation only;native STL index metadata uses normal native heap',
      'plain caller-built narrow-string KeyValues;actual whitelist LoadFromFile/config/missing file semantics,absolute conversion inside lookup,CRC caching and game-DLL flags/lifetimes remain pending;actual borrowed filesystem exercised separately,not a filesystem replacement',
      'all-mode flag/clear verified;effective all-files wrapper behavior not claimed by relative rule lookup;duplicate keys invoke original fatal-error path and remain untested;native duplicate/non-string/absolute refusals are explicit boundaries,not original invalid-input equivalence',
      'successful serialized allocations/distinct ASCII names and bounded sequence counts;refcountsharing,allocationfailure,transactionrollback,wrap,Unicode,threads/reentry/reinit,treeABI,full map/entity/world/editor/workflow compatibility unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))

if __name__=='__main__':main(sys.argv[1])
