"""Retained hull GetAABB, fresh original comparison and immutable trace replay."""
import argparse,ast,hashlib,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
BOUNDS=ROOT.parent/'outputs/physics-aabb-20261016/verification-9bd7o9m5/results.json'
STUDIO=TEST/'20261128-engine-studio-hull-clip/verify-gi708d61/results.json'
OWNER=TEST/'20261128-owned-studio-hull-asset/verify-mx_gg5q4/results.json'
PARTITION=TEST/'20261128-spatial-hull-partition/verify-wm_b48gf/results.json'
BASE=ROOT.parent/'outputs/native-vphysics-prop-trace-20261015/verification-rin0e0ci/results.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(p.read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text(encoding='utf-8-sig')
        for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/name)
    for name in ['verify_owned_hull_asset_bounds.py','probe_owned_hull_asset_bounds.cpp','probe_phy_aabb.cpp','probe_owned_studio_hull_asset.cpp','test_hull_asset_bounds.cpp','build_owned_hull_asset_bounds.cmd','x64_fsin_cos.asm']:visit(ROOT/name)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure()
    (run/'frozen-sources.local.json').write_text(json.dumps(frozen,indent=2)+'\n')
    refs={str(p):sha(p) for p in [BOUNDS,STUDIO,OWNER,PARTITION,BASE]}
    bounds,studio,owner,partition,base=map(load,[BOUNDS,STUDIO,OWNER,PARTITION,BASE])
    # Historical receipts retain their exact historical source hashes. The only
    # admitted code change in their current closure is the explicit hull bounds API.
    guards={}
    for receipt in [studio,owner,partition]:
        for name,h in receipt['source_sha256'].items():
            if name=='source_phy_hull_trace_candidate.h':continue
            assert sha(ROOT/name)==h,name
            guards[str(ROOT/name)]=h
        for b in receipt['builds'].values():
            assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    originals={**studio['original_sha256'],**partition['original_sha256']}
    assert all(sha(p)==h for p,h in originals.items())
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    libraries=run/'libraries';libraries.mkdir()
    for lib in base['libraries']:
        assert sha(lib['source'])==lib['sha256'];shutil.copyfile(lib['source'],libraries/Path(lib['source']).name)
        originals[lib['source']]=lib['sha256']
    b=subprocess.run(['cmd','/c',str(ROOT/'build_owned_hull_asset_bounds.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(b.stdout+b.stderr);assert b.returncode==0,b.stdout+b.stderr
    builds={}
    for name,log,machine,magic in [('owned_hull_asset_bounds_x64','x64',0x8664,0x20b),('hull_bounds_native_x86','x86',0x14c,0x10b),('owned_studio_hull_asset_x64','clip',0x8664,0x20b),('hull_asset_bounds_safety_x64','safety',0x8664,0x20b)]:
        text=(run/(log+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',text,re.I),text
        exe=run/(name+'.exe');raw=exe.read_bytes();at=struct.unpack_from('<I',raw,60)[0]
        assert raw[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',raw,at+4)[0]==machine and struct.unpack_from('<H',raw,at+24)[0]==magic
        builds[name]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    def execute(name,args,log):
        p=subprocess.run([builds[name]['executable'],*map(str,args)],capture_output=True,text=True,timeout=180)
        log.write_text(p.stdout+p.stderr);assert p.returncode==0,(name,p.stdout,p.stderr);return p.stdout.strip()
    models=[];total=0;safety_count=0
    assert len(bounds['records'])==61
    for i,m in enumerate(bounds['records']):
        original=next(x for x in base['models'] if x['model']==m['model']);phy=Path(original['phy']);mdl=Path(original['mdl'])
        assert sha(phy)==m['phy_sha256']==original['phy_sha256'] and sha(mdl)==original['mdl_sha256']
        originals[str(phy)]=sha(phy);originals[str(mdl)]=sha(mdl)
        old=Path(m['path']);query=old/'queries.bin';expected=old/'native.bin';assert sha(query)==m['query_sha256'] and sha(expected)==m['bounds_sha256']
        case=run/f'{i:03d}';case.mkdir();records=[]
        for repeat in [1,2]:
            for name,args in [('hull_bounds_native_x86',[libraries,phy,query]),('owned_hull_asset_bounds_x64',[libraries,phy,query])]:
                output=case/f'{name}-{repeat}.bin';tail=[mdl] if 'x64' in name else []
                execute(name,[*args,output,*tail],case/f'{name}-{repeat}.local.log')
                assert output.read_bytes()==expected.read_bytes(),('full24 bounds',i,name,repeat)
                records.append(dict(executable=name,repeat=repeat,sha256=sha(output)))
        safety=execute('hull_asset_bounds_safety_x64',[phy],case/'safety.local.log');assert safety==m['safety'];safety_count+=int(re.search(r'checks=(\d+)',safety)[1])
        total+=m['queries'];models.append(dict(model=m['model'],queries=m['queries'],input_sha256=sha(query),runs=records,safety=safety))
        print('PASS bounds model '+str(i+1),flush=True)
    replays=[];clip_count=0
    for i,m in enumerate(studio['models']):
        old=Path(m['path']);query=old/'queries.local.bin';assert sha(query)==m['input_sha256']
        asset=base['models'][i if i<61 else 0];phy=Path(asset['phy']) if i<61 else old/'controlled.local.phy';mdl=Path(asset['mdl']) if i<61 else old/'controlled.local.mdl'
        # Controlled copies were already accepted by the owner's immutable native
        # comparison; use the owner's byte-identical copies as an additional pin.
        if i>=61:
            copied=Path(owner['models'][i]['path']);assert phy.read_bytes()==(copied/'controlled.local.phy').read_bytes() and mdl.read_bytes()==(copied/'controlled.local.mdl').read_bytes()
        expected=next(x for x in m['runs'] if x['architecture']=='x86' and x['repeat']==1);records=[]
        for repeat in [1,2]:
            out=run/f'clip-{i:03d}-{repeat}.bin';execute('owned_studio_hull_asset_x64',['-',libraries,phy,mdl,query,out],run/f'clip-{i:03d}-{repeat}.local.log')
            for suffix,key in [('', 'record_sha256'),('.events','events_sha256'),('.contents','contents_sha256')]:
                baseline=Path(str(old/'x86-1.bin')+suffix);assert sha(baseline)==expected[key];assert Path(str(out)+suffix).read_bytes()==baseline.read_bytes(),(i,repeat,suffix)
            records.append(dict(repeat=repeat,trace_sha256=sha(out),contents_sha256=sha(str(out)+'.contents'),events_sha256=sha(str(out)+'.events')))
        clip_count+=m['coverage']['queries'];replays.append(dict(model=m['model'],path=str(old),input_sha256=sha(query),runs=records))
    assert total==20786 and safety_count==1769 and clip_count==103771
    assert closure()==frozen and all(sha(p)==h for p,h in refs.items()) and all(sha(p)==h for p,h in guards.items())
    assert all(sha(p)==h for p,h in originals.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for lib in base['libraries']:assert sha(libraries/Path(lib['source']).name)==lib['sha256']
    result=dict(status='VERIFIED HULL ASSET BOUNDS AND TRACE PRESERVATION',builds=builds,source_sha256=frozen,accepted_receipts=refs,guarded_sources_and_binaries=guards,models=models,studio_replays=replays,bounds_queries=total,bounds_repeats_per_architecture=2,safety_checks=safety_count,studio_queries=clip_count,studio_owned_repeats=2,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Only checked one-solid available hull assets; shared geometry/metadata supply bounds.','Fresh original GetAABB executes unchanged through private copied libraries; full24 bytes match old accepted native outputs.','Fresh owned studio trace replay uses old native outputs; native TraceBox was not rerun.','Actual BSP population, missing/cache policy, combined hull partition/world/prop tracing, spawn and editor integration remain separate gates.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),bounds_queries=total,studio_queries=clip_count,safety_checks=safety_count)))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)

