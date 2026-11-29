"""Intact lookup/chooser/eligibility/occupancy vs owned x64, clean stable state."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIORS={
 '20261128-spawn-lookup-traversal/verify-u0m7usek/results.json':'2b23dcaeab30d0eab53b87b308d9de3fcbac9f7690c3822e32d1facd978c4ddb',
 '20261128-spawn-selection-composition/verify-l3ctp447/results.json':'dc9514351725bc7a1a02586c1e667e5c8279073905e3457ae35924c6b04e9179',
}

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
    for n in ('verify_spawn_lookup_eligibility.py','probe_spawn_lookup_eligibility.cpp','build_spawn_lookup_eligibility.cmd'):visit(ROOT/n)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(exist_ok=True,parents=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    guards={}
    for name,h in PRIORS.items():
        p=TEST/name;assert sha(p)==h;prior=json.loads(p.read_text());guards[str(p)]=h
        for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
        for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
        for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server=GAME/'tf/bin/server.dll';bsp=GAME/'tf_movies/maps/mtt_soldier.bsp'
    assert str(server) in guards and str(bsp) in guards
    data=bsp.read_bytes();offset,size=struct.unpack_from('<2I',data,8);assert data[:4]==b'VBSP' and offset+size<=len(data)
    entities=[dict(re.findall(r'"([^"\r\n]*)"\s*"([^"\r\n]*)"',row)) for row in re.findall(r'\{([^{}]*)\}',data[offset:offset+size].decode('ascii'))]
    assert len(entities)==93 and all('classname' in e for e in entities)
    names=[e['classname'] for e in entities];query=run/'map-entities.local.bin';payload=struct.pack('<I',len(names))
    for entity,name in zip(entities,names):
        raw=name.encode('ascii');position=[float(x) for x in entity.get('origin','0 0 0').split()];assert len(position)==3;payload+=struct.pack('<I',len(raw))+raw+struct.pack('<3f',*position)
    query.write_bytes(payload);guards[str(query)]=sha(query)
    hints=sorted({0,len(names),len(names)+1,len(names)+2,len(names)+3,len(names)+4}|{i for i,n in enumerate(names,1) if n=='info_player_teamspawn'})
    expected=3*len(hints)*3*4*8*4*2
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    image,evidence=verify_installed_ranges(server,run/'native-reference.local.txt',[
        ('complete classname lookup',0x1010f010,0x1010f094),('complete classname matcher',0x100b5d30,0x100b5db3),
        ('complete chooser',0x10315f80,0x1031607f),('complete eligibility',0x102f9b00,0x102f9d1b),
        ('complete strict occupancy',0x10268120,0x10268234),('actual player mask',0x101b9f60,0x101b9f66),('actual spawn predicate',0x10142f50,0x10142f55)])
    assert image.word(0x10444f40)==0x3f000000 and image.word(0x10445660)==0x80000000
    assert image.word(0x1050eaac+0x2b4)==0x101b9f60
    p=subprocess.run(['cmd','/c',str(ROOT/'build_spawn_lookup_eligibility.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('lookup_eligibility_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(query),str(output)],capture_output=True,text=True,timeout=300)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=expected,passed=True),p.stdout
            raw=output.read_bytes()
            if reference is None:reference=raw
            elif raw!=reference:
                first=next((i for i,(a,b) in enumerate(zip(raw,reference)) if a!=b),None)
                raise AssertionError(('complete result/event mismatch',arch,repeat,'first_byte',first,'sizes',len(raw),len(reference)))
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS composed '+arch+' repeat='+str(repeat),flush=True)
    at=cases=hits=folds=handles=lookups=bounds=types=strict=relaxed=clear=blocked=disabled_skips=untyped_accepts=zero_rejects=team_rejects=0
    fixture_names=names+['info_player_teamspawn']*3+['<null>'];trace_results=set();seen=set();null_requests=0
    while at<len(reference):
        row=struct.unpack_from('<10I',reference,at);at+=40
        permutation,previous,serial,team,pattern,occupancy,zero,selected,success,n=row
        assert permutation<3 and previous in hints and serial<3 and team<4 and pattern<8 and occupancy<4 and zero<2 and success<2
        assert tuple(row[:7]) not in seen;seen.add(tuple(row[:7]))
        events=struct.unpack_from('<'+'I'*n,reference,at);at+=4*n
        flags=struct.unpack_from('<'+'I'*len(fixture_names),reference,at);at+=4*len(fixture_names);assert not any(flags)
        i=0
        while i<len(events):
            kind=events[i]
            if kind==3:handles+=1;assert 1<=events[i+1]<=len(fixture_names);i+=2
            elif kind==4:folds+=1;assert events[i+1]<128;i+=2
            elif kind==5:bounds+=1;i+=1
            elif kind==8:types+=1;assert 1<=events[i+1]<=len(fixture_names) and events[i+2]<2;i+=3
            elif kind==9:lookups+=1;null_requests+=events[i+1]==0;assert events[i+1]<=len(fixture_names);i+=2
            elif kind==6:
                identity,group,mask=events[i+1:i+4];fraction,allsolid,startsolid=events[i+16:i+19]
                assert fixture_names[identity-1]=='info_player_teamspawn' and group in (0,8) and mask==0x201400b
                assert fraction==(0x3f800000 if occupancy&(1 if group==0 else 2) else 0) and allsolid==startsolid==0
                strict+=group==0;relaxed+=group==8;clear+=fraction==0x3f800000;blocked+=fraction==0;trace_results.add((group,fraction));i+=19
            else:raise AssertionError(('unexpected event or dirty/missing service',kind))
        assert i==len(events) and selected<=len(fixture_names)
        if selected:assert fixture_names[selected-1]=='info_player_teamspawn'
        if zero:assert not success;zero_rejects+=1
        if pattern==4:assert not success;disabled_skips+=1
        if pattern==0 and team!=0:assert not success;team_rejects+=1
        if success:
            assert not zero and selected
            chosen_team=0 if pattern==0 else 2 if pattern in (1,4,5,6) else 3 if pattern==2 else selected%4 if pattern==3 else 2 if selected%2 else 3
            typed=not(pattern==5) and (pattern!=6 or selected%2==0)
            disabled=pattern in (4,5) or pattern==6 and selected%3==0 or pattern==7 and selected%2==0
            assert chosen_team==team and not(typed and disabled)
            untyped_accepts+=not typed and disabled
        cases+=1;hits+=success
    assert at==len(reference) and cases==expected and len(seen)==expected
    assert all((folds,handles,lookups,bounds,types,strict,relaxed,clear,blocked,hits,disabled_skips,untyped_accepts,zero_rejects,team_rejects))
    assert trace_results=={(0,0),(0,0x3f800000),(8,0),(8,0x3f800000)} and null_requests>len(hints)*3*4*8*4*2
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED ACTUAL LOOKUP CHOOSER ELIGIBILITY OCCUPANCY COMPOSITION',cases_per_run=cases,successful=hits,lookup_calls=lookups,null_lookup_requests=null_requests,fold_calls=folds,handle_reads=handles,type_services=types,bounds_services=bounds,strict_traces=strict,relaxed_traces=relaxed,clear_traces=clear,blocked_traces=blocked,disabled_rejection_cases=disabled_skips,untyped_disabled_successes=untyped_accepts,zero_origin_failure_cases=zero_rejects,team_mismatch_failure_cases=team_rejects,bsp_entities=len(names),previous_hints=hints,builds=builds,runs=runs,source_sha256=frozen,guards=guards,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original lookup/matcher/chooser/eligibility/strict occupancy/predicate/player-mask execute together unchanged; owned x64 composes four previously checked policy helpers. No selected ID, eligibility answer or strict occupancy answer is supplied.',
        'Stable entity list/handles/team/disabled state, ASCII folding, dynamic cast, bounds and final trace responses are explicit services. Only clean transforms and no missing entity slots are admitted. Dirty/missing-slot handling has separate accepted evidence.',
        'Authored93BSP classname/origin records plus controlled alternatives; three declared list orders do not establish actual runtime entity creation order. Outer selector/cache and live initialization/lifetime are not covered.',
        'Actual geometry composition with this list provider, dynamic occupants, runtime startup and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),cases=cases)))

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
