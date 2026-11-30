"""Genuine engine KeyValues node lifetime with real symbols and guarded memory."""
import argparse,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-definition-loader/audit-7gic7t66/results.json'
PIN='9f266776327581e6acce2600248990154df4898b6a2ed1ea5fc4a3865ade9e98'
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
    for n in ('verify_engine_keyvalues_lifetime.py','probe_engine_keyvalues_lifetime.cpp','build_engine_keyvalues_lifetime.cmd'):visit(ROOT/n)
    return out

def expected():
    # Explicit milestone trees, independent of either implementation's lookup.
    def n(key,kind=0,bits=0,children=None):return dict(key=key,kind=kind,bits=bits,children=children or [])
    result=b''
    for scenario in range(4):
        root='Root' if scenario<2 else 'root';poison=0 if scenario&1 else 0xa5
        for step in range(14):
            children=[]
            if step>=1:children.append(n('Alpha',2,7 if step==1 else 9))
            if step>=3:children.append(n('Beta',2,0x80000000))
            if step>=4:
                gc=[]
                if step>=5:gc.append(n('Leaf',2,123 if step>=10 else 0x7fffffff))
                if step>=7:gc.append(n('Other',2,22))
                children.append(n('Group',2 if step==6 else 0,0xfffffffe if step>=6 else 0,gc))
            if step>=8:children.append(n('ALPHA',2,5))
            tree=n(root,2 if step>=11 else 0,100 if step>=11 else 0,children)
            nodes=[];links={}
            def visit(node):
                index=len(nodes)+1;nodes.append(node)
                child_ids=[visit(child) for child in node['children']]
                links[index]=[0,child_ids[0] if child_ids else 0]
                for a,b in zip(child_ids,child_ids[1:]):links[a][0]=b
                return index
            if step!=13:visit(tree)
            result+=struct.pack('<3I',scenario,step,len(nodes))
            for index,node in enumerate(nodes,1):
                wire=bytearray(36);struct.pack_into('<I',wire,12,node['bits']);wire[16]=node['kind'];struct.pack_into('<2I',wire,20,*links[index]);wire[32:36]=bytes([poison])*4
                key=node['key'].encode('ascii');result+=struct.pack('<I',len(key))+key+wire
    return result

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for name in ('engine.dll','tier0.dll','vstdlib.dll'):guards[str(GAME/name)]=sha(GAME/name)
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(GAME/'engine.dll',run/'reference.local.txt',[
        ('whole FindKey',0x102531f0,0x1025336c),('whole AddSubKey',0x10253370,0x1025339d),
        ('whole KeyValues allocation wrapper',0x10252880,0x10252898),('whole KeyValues constructor',0x10252950,0x102529b9),
        ('whole KeyValues name lookup',0x102523a0,0x102523cd),('whole KeyValues SetInt',0x102537a0,0x102537c0),
        ('whole KeyValues deleteThis',0x10253a70,0x10253a8e),('whole recursive KeyValues destructor',0x10252300,0x1025239e),
        ('memcpy wrapper',0x10250080,0x10250089),('successful cookie check',0x102de362,0x102de36c),
        ('complete strchr success prelude and body',0x102e11e0,0x102e12ae)])
    assert imported_service(image,0x1031a6a0)['symbol']=='KeyValuesSystem' and imported_service(image,0x1031a4e8)['symbol']=='g_pMemAlloc'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    libs=run/'providers';libs.mkdir();copies={}
    for name in ('tier0.dll','vstdlib.dll'):
        dest=libs/name;shutil.copyfile(GAME/name,dest);copies[str(dest)]=sha(dest);assert sha(dest)==guards[str(GAME/name)]
    p=subprocess.run(['cmd','/c',str(ROOT/'build_engine_keyvalues_lifetime.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[];want=expected()
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('engine_keyvalues_lifetime_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(dest)],capture_output=True,text=True,timeout=45);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(snapshots=56,passed=True);data=dest.read_bytes();assert data==want,('independent whole normalized nodes/tree/poison state',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest)));print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED ENGINE KEYVALUES GUARDED NODE AND REAL SYMBOL LIFETIME',source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,reference_provider_copies=copies,snapshots_per_run=56,scenarios_per_run=4,nodes_constructed_and_retired_per_reference_run=28,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual engine allocate/constructor/name/FindKey/SetInt/AddSubKey/recursive delete execute in sealed RX private image, no DllMain. Whole engine image unchanged after explicit two-IAT service bindings. Real copied tier0/vstdlib normally initialize only in reference probe; executable sections unchanged. No original SFM process/GUI/control.',
        'Explicit KeyValuesSystem proxy supplies guarded retained node alloc/free only and forwards CI lookup, CS name and combined symbols to genuine real provider with original receiver. No desired symbol/node answers, dictionary injection, skipped constructor or code patches. Distinct g_pMemAlloc provider supplies payload null-release service; non-null payload strings/wide strings and real provider node pool algorithm are NOT tested. Real symbol pool lifetime belongs to copied vstdlib, retained until all nodes are retired, then normal module unload.',
        'Four sequential root-case/prior-poison scenarios; integers including signed boundaries, case-insensitive replacement, nested creation, scalar-with-children state, parent-kind change, explicit duplicate peer, missing read-only and null-receiver lookup, slash recursion and full cleanup. All36 reference bytes per live node independently predicted after checking real packed symbols then normalizing name handles and child/peer links. Unwritten tail poison preserved. Retired allocation guards and node reachability/count balanced; no allocator failure tested.',
        'Owned x64 uses existing SourceMaterialPatchNodeCandidate/sourceMaterialPatchFindCandidate and typed integer assignments, no new parser or runtime engine dependency. Root has physical guards and every typed reachable node is above4GiB; standard-vector child allocations do not have custom redzones. Logical names/types/values/order/links match normalized reference states; this is not x64 ABI layout parity or original symbol implementation.',
        'Authenticates the executed valid-domain paths, not all FindKey inherited-chain, malformed/oversized path, parser/directive/string payload or failure branches. Full event file parser/ConVar/schema loading, persistent descriptors, subscriptions, dispatch, full rules/world startup and editor workflow remain incomplete. No editor rebuild/dependency change or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
