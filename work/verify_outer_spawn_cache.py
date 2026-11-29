"""Full outer selector/cache + actual lookup/chooser/eligibility/occupancy chain."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from derive_outer_spawn_cache_fixture import fixture,lookup_fixture
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261128-spawn-lookup-live-geometry/verify-wird3ajp/results.json'
PRIOR_SHA='ebf278591d20d0184265ee036409dd99d6520ff6b8a489a376ac77431e5a552b'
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
    for n in ('verify_outer_spawn_cache.py','probe_outer_spawn_cache.cpp','build_outer_spawn_cache.cmd','probe_spawn_lookup_eligibility.cpp'):visit(ROOT/n)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA}
    assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h,p;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    for n,h in prior['artifact_sha256'].items():assert sha(PRIOR.parent/n)==h;guards[str(PRIOR.parent/n)]=h
    assert (ROOT/'outer_spawn_cache_services_test_fixture.h').read_text()==fixture()
    assert (ROOT/'outer_entity_lookup_services_test_fixture.h').read_text()==lookup_fixture()
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    entities=TEST/'20261128-spawn-lookup-eligibility/verify-4ekkifnd/map-entities.local.bin';assert str(entities) in guards
    server=GAME/'tf/bin/server.dll'
    image,evidence=verify_installed_ranges(server,run/'native-reference.local.txt',[
        ('complete outer selector',0x10317d70,0x10317eea),('complete owner resolution helper',0x10010090,0x100100bc),
        ('complete classname lookup',0x1010f010,0x1010f094),('complete classname matcher',0x100b5d30,0x100b5db3),
        ('complete chooser',0x10315f80,0x1031607f),('complete eligibility',0x102f9b00,0x102f9d1b),
        ('complete occupancy',0x10268120,0x10268234),('actual predicate',0x10142f50,0x10142f55),('actual player mask',0x101b9f60,0x101b9f66)])
    assert image.word(0x1050eaac+0x68c)==0x10317d70
    p=subprocess.run(['cmd','/c',str(ROOT/'build_outer_spawn_cache.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stdout+p.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('outer_cache_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(entities),str(output)],capture_output=True,text=True,timeout=300)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=1512,passed=True),p.stdout
            raw=output.read_bytes()
            if reference is None:reference=raw
            elif raw!=reference:
                first=next((i for i,(a,b) in enumerate(zip(raw,reference)) if a!=b),None)
                raise AssertionError(('full outer/cache/event mismatch',arch,repeat,'first_byte',first,'sizes',len(raw),len(reference)))
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS outer cache '+arch+' repeat='+str(repeat),flush=True)
    at=cases=successes=failures=retained=warnings=world_calls=type_calls=lookups=folds=handles=strict=relaxed=cache_updates=0;seen=set();cache_coverage=set();world_coverage=set()
    while at<len(reference):
        row=struct.unpack_from('<15I',reference,at);at+=60
        permutation,team,cache,present,world,pattern,occupancy,zero,selected,typed,*tail=row;caches=tail[:4];n=tail[4]
        key=tuple(row[:8]);assert key not in seen;seen.add(key)
        assert permutation<3 and team<4 and cache<6 and present<2 and world<5 and pattern in (1,2,4,5) and occupancy<4 and zero<2 and selected<=98 and (typed<=97 or typed==99)
        words=struct.unpack_from('<'+'I'*n,reference,at);at+=4*n;flags=struct.unpack_from('<97I',reference,at);at+=388;assert not any(flags)
        initial=0xffffffff if cache==0 else 0x70061 if cache==3 else ((8 if cache==2 else 7)<<16)|(94 if cache==4 else 78)
        initial_caches=[0x11110000,0x22220001,0x33330002,0x44440003];initial_caches[team]=initial
        assert all(caches[t]==initial_caches[t] for t in range(4) if t!=team)
        i=0;request_previous=[];outer_cast=[];warning_events=[];world_events=[];eligible_success=[];outer_at=None
        while i<len(words):
            kind=words[i]
            if outer_at is not None:assert kind in (10,11),'no chooser activity after outer type assignment'
            if kind==3:handles+=1;assert 1<=words[i+1]<=97;i+=2
            elif kind==4:folds+=1;assert words[i+1]<128;i+=2
            elif kind==5:i+=1
            elif kind==8:type_calls+=1;assert 1<=words[i+1]<=97 and words[i+2]<2;i+=3
            elif kind==9:lookups+=1;request_previous.append(words[i+1]);assert words[i+1]<=97;i+=2
            elif kind==6:
                identity,group,mask=words[i+1:i+4];fraction,allsolid,startsolid=words[i+16:i+19]
                assert identity in (79,94,95,96) and group in (0,8) and mask==0x201400b
                assert fraction==(0x3f800000 if occupancy&(1 if group==0 else 2) else 0) and allsolid==startsolid==0
                strict+=group==0;relaxed+=group==8
                if fraction==0x3f800000 and not zero and identity!=95:eligible_success.append(identity)
                i+=19
            elif kind==10:world_calls+=1;world_events.append(words[i+1]);assert words[i+1]==(98 if world==0 else 0);i+=2
            elif kind==11:warnings+=1;warning_events.append(words[i+1]);assert words[i+1]==int(team>=2);i+=2
            elif kind==12:
                outer_at=i;identity,result=words[i+1:i+3];outer_cast.append((identity,result));assert result==(identity if pattern!=5 else 0);i+=3
            else:raise AssertionError(('unrecognized event or missing/dirty service',kind))
        assert i==len(words)
        if team<2:
            assert not request_previous and not outer_cast and not eligible_success and typed==99 and caches==initial_caches
            assert selected==(98 if world==0 else 0)
            assert len(warning_events)==int(world!=0) and len(world_events)==(1 if world==0 else 2 if world==4 else 0)
        else:
            assert request_previous and len(outer_cast)==1
            resolved=79 if cache==1 else 95 if cache==4 else 0;assert request_previous[0]==resolved,'actual outer serial/index resolution'
            cache_coverage.add((cache,resolved));identity,result=outer_cast[0];assert typed==result
            if present:
                assert identity in (79,94,95,96) and selected==identity and not warning_events and not world_events
            else:
                assert identity==result==0 and selected==(98 if world==0 else 0) and len(warning_events)==1
                assert len(world_events)==int(world in (0,4))
            assert len(eligible_success)<=1
            if eligible_success:
                successes+=1;cache_updates+=1;assert selected==eligible_success[0] and caches[team]==(0x70000|(selected-1))
            else:
                failures+=1;retained+=int(present);assert caches==initial_caches
        world_coverage.add((team>=2,present,world));cases+=1
    assert at==len(reference) and cases==1512 and len(seen)==1512 and all((successes,failures,retained,warnings,world_calls,type_calls,lookups,folds,handles,strict,relaxed))
    assert cache_coverage=={(0,0),(1,79),(2,0),(3,0),(4,95),(5,0)}
    assert all((False,1,w) in world_coverage and (True,0,w) in world_coverage for w in range(5))
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED OUTER SPAWN CACHE WITH ACTUAL INNER POLICIES',cases_per_run=cases,successful_chooser_cases=successes,failed_chooser_cases=failures,failed_retained_nonnull=retained,cache_update_cases=cache_updates,warning_calls=warnings,world_callbacks=world_calls,eligibility_type_calls=type_calls,lookup_calls=lookups,fold_calls=folds,handle_reads=handles,strict_traces=strict,relaxed_traces=relaxed,builds=builds,runs=runs,source_sha256=frozen,guards=guards,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original outer selector/cache serial checks/typed assignment execute with actual lookup/matcher/chooser/eligibility/occupancy/predicate/mask. Owned side composes checked helpers, including server handle resolution. No supplied chooser result or selected ID.',
        'Stable table/serials/list/team/type/disabled state, ASCII folding, dynamic cast, standing bounds, world edict/networkable callbacks and final trace responses are explicit services. Only clean transforms and no linked missing slots.',
        'One shared fixture CEntInfo table authenticates valid/stale/sentinel/null/untruncated stored serial cases; ignored inner lookup serials do not prove real allocation, retirement, ownership or lifetime.',
        'This gate supplies final traces. Real geometry has a separate accepted actual-lookup gate; outer-selector live geometry composition, real startup/team/cache provenance, dynamic actors and editor acceptance remain incomplete.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
