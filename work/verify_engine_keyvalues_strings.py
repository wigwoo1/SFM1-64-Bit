"""Verify non-null string ownership and record the engine-parser CRT prerequisite."""
import argparse,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-engine-keyvalues-lifetime/verify-kphav3vz/results.json'
PIN='8cb17d368f438fcfdf8df7acfc796924377b3f47a4c985d27351525ba2dd8186'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin')

def closure():
    out={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in out:return
        out[n]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for n in ('verify_engine_keyvalues_strings.py','probe_engine_keyvalues_strings.cpp','build_engine_keyvalues_strings.cmd'):visit(ROOT/n)
    return out

def expected():
    out=b''
    for scenario in range(4):
        for step in range(14):
            root='Root' if scenario<2 else 'root';names=[]
            if step!=13:names=[root]+(['Field'] if step>=1 else [])+(['Branch'] if step>=8 else [])+(['Leaf'] if step>=9 else [])
            out+=struct.pack('<3I',scenario,step,len(names))
            for key in names:
                kind=bits=peer=child=0;value=''
                if key==root:kind=int(step>=10);value='root text' if step>=10 else '';child=2 if step>=1 else 0
                elif key=='Field':
                    kind=2 if step==6 else 1;bits=0xffffffef if step>=6 else 0;peer=3 if step>=8 else 0
                    value='short' if step in (1,2) else 'x'*4096 if step==3 else '' if step<=5 else 'kept by integer' if step==6 else 'after integer' if step<12 else 'final'
                elif key=='Branch':child=4 if step>=9 else 0
                else:kind=1;value='nested/value // {}' if step<11 else ''
                k=key.encode();v=value.encode();out+=struct.pack('<I',len(k))+k+struct.pack('<2I',kind,bits)+struct.pack('<I',len(v))+v+struct.pack('<2I',peer,child)
    return out

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-strings-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:guards[r['output']]=r['sha256']
    for n,h in prior['reference_provider_copies'].items():guards[n]=h
    assert all(sha(p)==h for p,h in guards.items())
    # Reusable service fixture is promoted from owned test source, not a new
    # symbol implementation or an original-code array; frozen old probe intact.
    old=(ROOT/'probe_engine_keyvalues_lifetime.cpp').read_text();prefix=old[:old.index('void snapshot(')]
    assert (ROOT/'engine_keyvalues_reference_fixture.h').read_text().endswith(prefix)
    image,evidence=verify_installed_ranges(GAME/'engine.dll',run/'reference.local.txt',[
        ('whole SetString wrapper',0x102536e0,0x10253701),('whole narrow payload assignment',0x10252750,0x102527a8),
        ('whole recursive node and payload destructor',0x10252300,0x1025239e),
        ('whole KeyValues tokenizer',0x102523e0,0x10252594),('whole KeyValues block reader',0x10254a20,0x10254efa),
        ('whole CRT strtol wrapper',0x102dfb18,0x102dfb43),('whole CRT errno getter',0x102e8735,0x102e8748),
        ('whole CRT thread-data lookup/allocation',0x102ec7a3,0x102ec81c),('whole CRT getter resolution',0x102ec67e,0x102ec6b2),
        ('whole CRT multithread initializer',0x102ec9d3,0x102ecb4e)])
    services=[imported_service(image,a) for a in (0x1031a230,0x1031a074,0x1031a078,0x1031a07c,0x1031a080,0x1031a084,0x1031a0ec,0x1031a228)]
    assert [s['symbol'] for s in services]==['GetLastError','SetLastError','TlsFree','TlsSetValue','TlsGetValue','TlsAlloc','GetModuleHandleW','GetProcAddress']
    assert image.word(0x10416228)==image.word(0x1041622c)==0xffffffff
    assert image.word(0x103fc004)==0x10001000
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll'):
        p=libs/n;shutil.copyfile(GAME/n,p);copies[str(p)]=sha(p);assert sha(p)==sha(GAME/n)
    p=subprocess.run(['cmd','/c',str(ROOT/'build_engine_keyvalues_strings.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[];want=expected()
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('engine_keyvalues_strings_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=45);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(snapshots=56,passed=True);assert output.read_bytes()==want,('independent typed node/payload state',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED NARROW KEYVALUES STRING OWNERSHIP; PARSER EXECUTION UNVERIFIED',source_sha256=frozen,guards=guards,verified_spans=evidence,crt_imported_services=services,builds=builds,runs=runs,reference_provider_copies=copies,snapshots_per_run=56,nodes_per_reference_run=16,narrow_payload_allocations_per_reference_run=44,editor_dependencies_unchanged=543,editor_rebuilt=False,parser_executed=False,crt_requirement='Block reader calls actual strtol102DFB18/strtod102E2C5F for every scalar before type selection. errno102E8735 calls thread getter102EC7A3, which needs genuine TLS/FLS indices10416228/2C and encoded callbacks106C0DE4..F0. File state indices areFFFFFFFF; prior fixture does not initialize this lifetime.103FC004 is a file-backed indirect thunk pointer10001000, NOT a PE import. Actual initializer102EC9D3 resolves FLS callbacks, allocates indices and0x214 thread record via1019D720, initializes it through102EC6EF and registers it. Its allocator/locale/locks/encoded-pointer setup, cleanup102EC6B2/102EC836 and all parser transitive dependencies remain to authenticate before execution.',limits=[
        'Actual engine SetString/narrow assignment plus established node construction/symbols/FindKey/destructor execute; copied real symbol provider and separate guarded retained node/payload services. Complete engine image unchanged after explicit service bindings, engine/provider code intact. No DllMain/SFM/GUI/control.',
        'Four sequential root-case/poison scenarios: identical replacement,4096-byte string,empty/null payload source,case-insensitive key,integer overwrite then string overwrite,nested payloads,root scalar retaining children,final cleanup.16nodes and44narrow payload allocations retired per reference run. Every live allocation has exactly one reachable node/payload owner; exact NUL-terminated size,all reference node fields,source immutability and retained redzones/poison checked. Original SetInt retains a nonempty old payload until later string assignment or tree cleanup; owned logical carrier retains its text accordingly.',
        'Shared test header promotes existing authored node-probe services; frozen checkpoint remains unchanged. Owned64 reuses existing data/lookup with typed string/integer assignments and guarded root,reachable addresses above4GiB. std::vector/std::string internals have no custom redzones; logical output is not ABI or allocator equivalence.',
        'Parser outer/block/tokenizer and CRT thread routines only statically audited in this task. No original numeric parser call,raw document parsing,file read,schema registration,ConVar,subscription/dispatch or full editor workflow verified. Wide strings,embedded NUL,source-alias overwrite,allocation failure and malformed input excluded. No editor rebuild/dependency change or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
