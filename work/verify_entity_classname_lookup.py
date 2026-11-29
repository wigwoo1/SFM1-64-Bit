"""Actual original server classname lookup + matcher vs owned x64 stable host."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261128-stationary-registered-contact-batch/verify-c8lzdqvk/results.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',text,re.M):
                if (ROOT/(name+'.py')).is_file():visit(ROOT/(name+'.py'))
    for n in ('verify_entity_classname_lookup.py','probe_entity_classname_lookup.cpp','build_entity_classname_lookup.cmd'):visit(ROOT/n)
    return files
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(exist_ok=True,parents=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(PRIOR)=='3cc90d9a24672cf12d0f739d5757e69e70a215e534678a6d4e51ca2cbfe29435';prior=json.loads(PRIOR.read_text());guards={str(PRIOR):sha(PRIOR)}
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server=GAME/'tf/bin/server.dll';bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';guards[str(server)]=sha(server);assert str(bsp) in guards
    data=bsp.read_bytes();offset,size=struct.unpack_from('<2I',data,8);assert data[:4]==b'VBSP' and offset+size<=len(data)
    entities=[dict(re.findall(r'"([^"\r\n]*)"\s*"([^"\r\n]*)"',row)) for row in re.findall(r'\{([^{}]*)\}',data[offset:offset+size].decode('ascii'))]
    assert entities and all('classname' in row for row in entities)
    names=[e['classname'] for e in entities];query=run/'map-classnames.local.bin';payload=struct.pack('<I',len(names))
    for name in names:raw=name.encode('ascii');payload+=struct.pack('<I',len(raw))+raw
    query.write_bytes(payload);guards[str(query)]=sha(query)
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(server,run/'native-reference.local.txt', [('complete classname lookup',0x1010f010,0x1010f094),('complete classname matcher',0x100b5d30,0x100b5db3)])
    p=subprocess.run(['cmd','/c',str(ROOT/'build_entity_classname_lookup.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None;expected=3*3*(len(names)+4)*3*9*2
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('classname_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(query),str(output)],capture_output=True,text=True,timeout=180)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=expected,passed=True),p.stdout
            raw=output.read_bytes()
            if reference is None:reference=raw
            else:assert raw==reference,('full result/event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS classname '+arch+' repeat='+str(repeat),flush=True)
    at=cases=hits=warnings=folds=visits=handles=0
    while at<len(reference):
        permutation,hole,previous,serial,pattern,alias,selected,n=struct.unpack_from('<8I',reference,at);at+=32
        events=struct.unpack_from('<'+'I'*n,reference,at);at+=4*n;i=0
        while i<len(events):
            kind=events[i];assert kind in (1,2,3,4)
            visits+=kind==1;warnings+=kind==2;handles+=kind==3;folds+=kind==4;i+=2
        assert i==len(events)
        if previous and serial==2:assert selected==0
        if pattern==6:assert selected==0
        cases+=1;hits+=bool(selected)
    assert at==len(reference) and cases==expected and warnings and folds and handles and hits
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED ACTUAL CLASSNAME LOOKUP AND ASCII MATCHING',cases_per_run=cases,successful=hits,node_visits=visits,warnings=warnings,fold_calls=folds,handle_reads=handles,bsp_entities=len(names),builds=builds,runs=runs,source_sha256=frozen,guards=guards,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Original1010F010 and100B5D30 execute intact over stable CEntInfo lists populated from actual BSP classnames plus controls. Actual runtime creation/list order is not inferred from authored order.','Original handle virtual read, pointer fast path, list traversal, matcher and missing-slot branch execute. Host supplies stable handles, ASCII case folding and warning; non-ASCII/locale and invalid index outside0..8191 are not covered.','Handle serial bits are ignored by this lookup; this does not establish live entity lifetime or cache safety. No wrap occurs inside lookup; chooser handles restart separately.','Full chooser/cache/type/eligibility/geometry composition with this list provider, actual initialized teams and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),cases=cases)))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
