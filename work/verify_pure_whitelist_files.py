"""Whole real file I/O, caller parser lifetime and populated whitelist composition.

Private original copies/fixtures/evidence stay on D; installation is read-only.
The complete map-name/CRC/server startup wrapper is a separate remaining gate.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from derive_pure_whitelist_files_fixture import fixture_source
from verify_pure_whitelist_rules import authenticate as authenticate_rules,fixtures as rule_fixtures
from verify_engine_keyvalues_buffer import verify_states,TOKEN,render,block,node,wire as tree_wire
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')
PRIOR=TEST/'20261202-whitelist-rules5/verify-1roo6m29/results.json'
PIN='80f61ff8c34198851e7a714cadf7b10ed45add6113e02a7d582e51e05788e546'
REPORT=dict(passed=True,profiles=3,files=24,states=24)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def uint(*values):return struct.pack('<'+'I'*len(values),*values)
def text(s):
    b=s.encode('ascii');return uint(len(b))+b

def fixtures():
    result=[]
    for index,prior in enumerate(rule_fixtures()):
        def root(name,rows):return block(name,*[node(k,v) if kind else block(k,node('ignored_nested_value','allow_from_disk')) for k,v,kind in rows])
        base=root('PureWhitelistBase',prior['batches'][0]);map_rules=root('PureWhitelistMap',prior['batches'][1]);empty=block('EmptyWhitelist')
        more=root('AdditionalWhitelist',[('additions/...','allow_from_disk',1),('additions/*.*','check_crc',1),('materials/sub/new/...','from_steam',1),('extra/exact.vmt','allow_from_disk+check_crc',1),('extra/empty','',1)])
        operations=[]
        def add(filename,root=None,exists=True,source=None,path_id=''):
            if source is None:source='// disposable owned whitelist\r\n'+render(root)+'\r\n// retained tail\r\n' if root is not None else ''
            operations.append(dict(filename=filename,contents=source,exists=exists,path_id=path_id,root=root))
        add('pure_server_whitelist.txt',base,path_id='game')
        add('maps/bench_whitelist.txt',map_rules)
        add('maps/zero_whitelist.txt')
        add('maps/missing_whitelist.txt',exists=False)
        add('maps/empty_whitelist.txt',empty)
        add('maps/more_whitelist.txt',more)
        add('maps/missing_again.txt',exists=False,path_id='game')
        add('maps/last_zero.txt')
        queries=prior['queries']+['additions/file','additions/deep/file','materials/sub/new/deep/file','extra/exact.vmt','extra/empty']
        result.append(dict(operations=operations,queries=queries))
    return result

def input_bytes(cases):
    data=uint(len(cases))
    for case in cases:
        data+=uint(len(case['operations']))
        for op in case['operations']:data+=text(op['filename'])+text(op['contents'])+uint(op['exists'])+text(op['path_id'])
        data+=uint(len(case['queries']))+b''.join(text(q) for q in case['queries'])
    return data

def oracle(cases):
    output=bytearray();parser_rows=[];frames=[];queries=warnings_total=0
    for profile,case in enumerate(cases):
        records=[];sequence=0;root_name=''
        for step,op in enumerate(case['operations']):
            loaded=bool(op['exists'] and op['contents']);diagnostics=[]
            tree=block(root_name)
            if loaded:
                assert op['root'] is not None
                tree=op['root'];root_name=tree['key'];parser_rows.append(dict(name=f'profile{profile}/'+op['filename'],source=op['contents'],roots=[tree],error=0))
                for item in tree['children']:
                    if item['kind']==0:continue
                    assert item['kind']==1
                    path=item['key'][:259].replace('/','\\');tokens=[s for s in item['literal'].split('+') if s];flags={s.lower() for s in tokens}
                    for token in tokens:
                        if token.lower() not in ('from_steam','allow_from_disk','check_crc'):diagnostics.append('Unknown modifier in whitelist file: '+token+'.\n')
                    disk=int('allow_from_disk' in flags);crc=int('check_crc' in flags)
                    if 'from_steam' in flags and (disk or crc):disk=crc=0;diagnostics+=['Whitelist: from_steam not compatible with other modifiers (used on '+path+').\n','           Other markers removed.\n']
                    at=path.rfind('\\');base=path[at+1:];category=1 if base=='...' else 2 if base=='*.*' else 0;key=path[:at+1] if category and at>=0 else '' if category else path
                    assert not any(r['category']==category and r['key'].lower()==key.lower() for r in records)
                    records.append(dict(category=category,key=key,sequence=sequence,disk=disk,crc=crc));sequence=(sequence+1)&65535
            ordered=sorted(records,key=lambda r:(r['category'],r['key'].lower()))
            output+=uint(profile,step,loaded)+tree_wire(tree)+uint(sequence,0,len(ordered))
            for r in ordered:output+=uint(r['category'])+text(r['key'])+uint(r['sequence'],r['disk'],r['crc'])
            output+=uint(len(case['queries']))
            for query in case['queries']:
                path=query[:259].replace('/','\\').lower();at=path.rfind('\\');directory=path[:at+1] if at>=0 else ''
                eligible=[r for r in records if (r['category']==0 and r['key'].lower()==path) or (r['category']==2 and directory and r['key'].lower()==directory) or (r['category']==1 and r['key'] and directory.startswith(r['key'].lower()))]
                winner=max(eligible,key=lambda r:r['sequence']) if eligible else None
                output+=uint(winner is not None,winner['sequence'] if winner else 0,winner['disk'] if winner else 0,winner['crc'] if winner else 0);queries+=1
            output+=uint(len(diagnostics))+b''.join(text(s) for s in diagnostics);warnings_total+=len(diagnostics)
            frames.append(dict(profile=profile,step=step,loaded=loaded,rules=len(ordered),sequence=sequence,warnings=diagnostics,root=root_name))
    return bytes(output),parser_rows,dict(frames=frames,queries=queries,warnings=warnings_total)

def verify_io(data,cases):
    assert len(data)==24*32
    phases=[]
    for i,(profile,op) in enumerate((p,op) for p,case in enumerate(cases) for op in case['operations']):
        p,step,size,aligned,alignment,capacity,read_count,phase=struct.unpack_from('<8I',data,i*32)
        assert (p,step)==(profile,i%8)
        if op['exists']:
            assert size==read_count==len(op['contents']) and phase==7
            assert aligned in (0,1)
            expected=size+2
            if aligned:assert alignment>0 and alignment&(alignment-1)==0;expected=(expected+alignment-1)&~(alignment-1)
            else:assert alignment==0
            assert capacity==expected
        else:assert (size,aligned,alignment,capacity,read_count,phase)==(0,0,0,0,0,8)
        phases.append(dict(profile=p,step=step,size=size,aligned=aligned,alignment=alignment,capacity=capacity,phase=phase))
    return phases

def authenticate(run):
    previous=authenticate_rules(run)
    im,spans=verify_installed_ranges(GAME/'engine.dll',run/'whole-whitelist-file-services.local.txt',[
      ('whole actual file overload',0x10255320,0x10255474),('whole actual input Clear',0x10253a20,0x10253a4f),
      ('whole quote-converter initializer',0x10312cb0,0x10312cd3)])
    for span in spans:assert span['instructions'][-1]['instruction'].strip().startswith('ret'),span
    transfer(im,0x10255434,0x10255be0)
    assert im.string(0x10324800)=='game'
    return dict(rules=previous,file_spans=spans,base_path_id=im.string(0x10324800),scope='whole standalone file loader/parser with actual primary/secondary filesystem,then whole populated rules parse;enclosing map-name/CRC/server startup not executed')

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
    for name in ['source_pure_whitelist_files_candidate.h','derive_pure_whitelist_files_fixture.py','pure_whitelist_files_test_fixture.h','probe_pure_whitelist_files.cpp','build_pure_whitelist_files.cmd','verify_pure_whitelist_files.py']:visit(ROOT/'work'/name)
    assert (ROOT/'work/pure_whitelist_files_test_fixture.h').read_bytes()==fixture_source().encode()
    for p,h in protected.items():assert sha(p)==h,p
    evidence=authenticate(run);libs=run/'providers';libs.mkdir();provider_dependencies={}
    for name in ['engine.dll','tier0.dll','vstdlib.dll','filesystem_stdio.dll']:
        original=GAME/name;protected[str(original)]=sha(original);p=libs/name;shutil.copyfile(original,p);protected[str(p)]=sha(original)
        if name!='engine.dll':
            raw=subprocess.run([str(DUMP),'/nologo','/dependents',str(p)],capture_output=True,text=True,check=True,timeout=45).stdout
            imports=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',raw,re.M|re.I)];assert all(n in ['tier0.dll','vstdlib.dll','kernel32.dll','user32.dll','advapi32.dll','wsock32.dll','shell32.dll','winmm.dll','ole32.dll','ws2_32.dll'] for n in imports),imports;provider_dependencies[name]=imports
    cases=fixtures();fixture=run/'fixture.bin';fixture.write_bytes(input_bytes(cases));protected[str(fixture)]=sha(fixture);want,parser_rows,details=oracle(cases);(run/'expected.bin').write_bytes(want);(run/'expected-files.local.json').write_text(json.dumps(details,indent=2)+'\n')
    files=run/'disposable-files';files.mkdir()
    for profile,case in enumerate(cases):
        root=files/f'profile{profile}';root.mkdir();p=root/'alive.txt';p.write_bytes(b'borrowed filesystem alive\n');protected[str(p)]=sha(p)
        for op in case['operations']:
            p=root/op['filename'];assert p.resolve().is_relative_to(root.resolve());p.parent.mkdir(parents=True,exist_ok=True)
            if op['exists']:p.write_bytes(op['contents'].encode('ascii'));protected[str(p)]=sha(p)
            else:assert not p.exists()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_pure_whitelist_files.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=run/('pure_whitelist_files_'+arch+'.exe');digest=verify_pe(exe,machine,magic)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/(arch+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        if arch=='x64':assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
        builds[arch]=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls)
        for repeat in range(2):
            wire=run/f'{arch}-{repeat}.bin';args=[str(exe),str(libs/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(fixture),str(wire),str(files)]
            p=subprocess.run(args,cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000);(run/f'{arch}-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'{arch}-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==REPORT;actual=wire.read_bytes()
            if actual!=want:raise AssertionError((arch,repeat,'file/tree/rule/lookup/diagnostic mismatch',len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None)))
            item=dict(architecture=arch,repeat=repeat,output=str(wire),bytes=len(actual),sha256=sha(wire))
            if arch=='x86':
                state=Path(str(wire)+'.parser-states');verify_states(state.read_bytes(),parser_rows);observations=Path(str(wire)+'.io');observed=verify_io(observations.read_bytes(),cases);(run/f'io-{repeat}.local.json').write_text(json.dumps(observed,indent=2)+'\n');item.update(parser_states_sha256=sha(state),io_sha256=sha(observations),actual_parses=len(parser_rows))
            else:assert actual==(run/f'x86-{repeat}.bin').read_bytes()
            runs.append(item);print(f'PASS {arch} repeat{repeat}: 24actual file states, {details["queries"]} lookups, reused caller tree/copy ownership/cleanup',flush=True)
    for p,h in protected.items():assert sha(p)==h,p
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    result=dict(status='VERIFIED_BOUNDED_REAL_PURE_WHITELIST_FILE_PARSER_RULE_COMPOSITION',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,guarded_inputs=protected,evidence=evidence,provider_dependencies=provider_dependencies,expected=dict(bytes=len(want),sha256=hashlib.sha256(want).hexdigest(),queries=details['queries'],warnings=details['warnings'],profiles=3,states=24,actual_parses=len(parser_rows)),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole original LoadFromFile and populated rule parser execute through real primary/secondary VFileSystem017 on disposable disk files;hardware observations resume real open/read/close/optimal-buffer allocation/free,no fabricated handles/buffers/success answers',
      'caller owns one actual reused KeyValues root per profile;actual Clear preserves name and clears children/type without clearing accumulated rule owner;all file-loaded caller nodes/strings unchanged during rule parsing;root/tree/rules/borrowed filesystem lifetimes and selected allocations/guards/retirement balanced',
      'three file/rule ordering profiles;24file states including12real parsed files,6zero-byte files and6missing files;original/native/Python full file result/input tree/rule order/relative lookup/diagnostic wire matches;165plus5queries per state;missing/zero files preserve rule state and caller root name',
      'independent retained token-buffer history and64diagnostic stack names/depth/errno checked for every actual parse;authored raw file bytes,read count,optimal buffer capacity/handle-close/free order checked;whole engine outside validated CRT/quote/NIL/parser/borrowed filename fields unchanged;all code/provider code unchanged',
      'native uses real disk reads,accepted owned KeyValues parser and frozen typed rule owner with fullwidth pointers/no original runtime;fresh strict x86/x64zero-warningbuilds,twiceeach;previous protected artifacts/543editorclosure unchanged;no original application interaction or original writes'],
      limitations=['plain well-formed single-root ASCII files and narrow-string rules,game or null path IDs with one configured root;generic search-path/VPK/Steam/Unicode/directives/conditions/malformed/multiroot/numeric rule conversions/partial-read races/failure rollback not newly verified',
      'standalone file/rule composition,not original map-name1011CF50 or whole map startup/native CGameServer;filesystem flag190/194/CRC101B3360,absolute lookup/effective wrappers,genuine client/pure-command/control/Connect acquisition remain separate gates',
      'actual original root ABI/provider retained parser globals observed only in private test;native semantic structures/index differ from original ABI;read-only input safeguards do not establish original invalid-input parity;editor/full world/workflows incomplete'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,protected=len(protected),expected=result['expected']),indent=2))

if __name__=='__main__':main(sys.argv[1])
