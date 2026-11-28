"""BSP props + retained hull assets + native ordered hull partition comparison."""
import argparse,hashlib,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
REG=ROOT.parent/'outputs/static-prop-partition-registration-20261016/verification-or1d0we6/results.json'
SCOPE=ROOT.parent/'outputs/studio-vcollide-read-20261016/verification-gr1jjsch/results.json'
HULL=TEST/'20261128-spatial-hull-partition/verify-wm_b48gf/results.json'
BOUNDS=TEST/'20261128-owned-hull-asset-bounds/verify-8a7yap_6/results.json'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(p.read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
    for n in ['verify_static_prop_hull_spatial.py','source_static_prop_hull_spatial_candidate.h','probe_static_prop_hull_spatial.cpp','build_static_prop_hull_spatial.cmd','probe_native_spatial_hull_partition.cpp','probe_static_prop_partition_registration_native.cpp','x64_fsin_cos.asm']:visit(ROOT/n)
    return files

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory))
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2)+'\n')
    receipts={str(p):sha(p) for p in [REG,SCOPE,HULL,BOUNDS]};registration,scope,hull,bounds=map(load,[REG,SCOPE,HULL,BOUNDS])
    guards={}
    for r in [hull,bounds]:
        for n,h in r['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
        for b in r['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    # Preserve old native registration exe and receipt, without pretending its
    # historical source closure represents the current point implementation.
    b=registration['executable'];assert sha(b['path'])==b['sha256'];guards[b['path']]=b['sha256']
    originals={**bounds['original_sha256'],**hull['original_sha256']};assert all(sha(p)==h for p,h in originals.items())
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    libs=run/'libraries';libs.mkdir()
    for lib in scope['libraries']:
        if Path(lib['source']).name.lower() not in ['tier0.dll','vphysics.dll']:continue
        assert sha(lib['source'])==lib['sha256'];shutil.copyfile(lib['source'],libs/Path(lib['source']).name);originals[lib['source']]=lib['sha256']
    build=subprocess.run(['cmd','/c',str(ROOT/'build_static_prop_hull_spatial.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    builds={}
    for name,log,machine,magic in [('static_prop_hull_spatial_x64','x64',0x8664,0x20b),('spatial_hull_partition_x86','partition',0x14c,0x10b),('registration_x86','registration',0x14c,0x10b)]:
        text=(run/(log+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',text,re.I),text
        exe=run/(name+'.exe');raw=exe.read_bytes();at=struct.unpack_from('<I',raw,60)[0];assert raw[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',raw,at+4)[0]==machine and struct.unpack_from('<H',raw,at+24)[0]==magic
        builds[name]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    assert not re.search(r'\bwarning\b|\berror\b',(run/'asm-build.log').read_text(),re.I)
    def execute(name,args,log):
        p=subprocess.run([builds[name]['executable'],*map(str,args)],capture_output=True,text=True,timeout=180);log.write_text(p.stdout+p.stderr);assert p.returncode==0,(name,p.stdout,p.stderr,str(log));return p.stdout.strip()
    cases=load(Path(registration['path'])/'cases.json');baseline=(Path(registration['path'])/'native-ordered.bin').read_bytes()
    assets={r['model']:r for r in scope['records']};dummy=next(r['phy'] for r in scope['records'] if r['phy'])
    manifest=[];native_registration=[];reg_count=0
    for i,r in enumerate(registration['records']):
        a=assets[r['model']]
        for k in ['mdl','phy']:
            if a[k]:
                expected_hash=scope['original_hashes'][a[k]];assert sha(a[k])==expected_hash;originals[a[k]]=expected_hash
        # Explicit fixtures, authenticated against prior completed-cache inputs;
        # this manifest is not a production cache-discovery implementation.
        manifest.extend([r['model'],a['mdl'],a['phy'] or '-',str(1 if a['phy'] else 2)])
        old=Path(r['path']);query=old/'queries.bin';expected=old/'native.bin';assert sha(expected)==r['sha256']
        indices=[j for j,c in enumerate(cases) if c['model']==i];assert len(indices)==r['queries']
        assert b''.join(baseline[j*56:(j+1)*56] for j in indices)==expected.read_bytes(),'aggregate native registration binding'
        for repeat in [1,2]:
            out=run/f'reg-{i:03d}-{repeat}.bin';execute('registration_x86',[GAME/'bin/engine.dll',libs,a['phy'] or dummy,query,out],run/f'reg-{i:03d}-{repeat}.local.log')
            assert out.read_bytes()==expected.read_bytes() and Path(str(out)+'.physics').read_bytes()==(old/'native.bin.physics').read_bytes()
        reg_count+=r['queries'];native_registration.append(dict(model=r['model'],queries=r['queries'],input_sha256=sha(query),native_sha256=sha(expected)))
    manifest_file=run/'models.local.txt';manifest_file.write_text('\n'.join(manifest)+'\n')
    states=bytearray();entries=[];disabled=0;nonsolid=0
    for i,c in enumerate(cases):
        if c['label']!='benchmark':continue
        row=baseline[i*56:(i+1)*56];registered,effective,mask=struct.unpack_from('<3I',row);ordinal=c['ordinal'];identity=((ordinal+1)<<32)|0xdecafbad;box=row[32:56]
        states.extend(struct.pack('<Q4I',identity,c['solid'],effective,len(entries) if registered else 65535,registered)+box)
        if registered:entries.append(struct.pack('<QI',identity,mask)+box)
        disabled+=c['solid']==6 and effective==0;nonsolid+=c['solid']==0
    assert len(entries)==145 and len(states)==485*48 and disabled==1 and nonsolid==339
    hcase=next(r for r in hull['scenarios'] if r['entities']==145);old=Path(hcase['path'])/'input.bin';assert sha(old)==hcase['fixture_sha256'];raw=old.read_bytes();n=struct.unpack_from('<I',raw)[0];queries=raw[4+n*36:];nq=struct.unpack_from('<I',queries)[0]
    query=run/'queries.local.bin';query.write_bytes(queries);fixture=run/'native-fixture.local.bin';fixture.write_bytes(struct.pack('<I',145)+b''.join(entries)+queries)
    records=[]
    for state in ['missing','empty']:
        mf=manifest_file
        if state=='empty':mf=run/'empty-models.local.txt';mf.write_text('\n'.join('3' if j%4==3 and x=='2' else x for j,x in enumerate(manifest))+'\n')
        for repeat in [1,2]:
            native=run/f'partition-{state}-{repeat}.bin';owned=run/f'owned-{state}-{repeat}.bin'
            execute('spatial_hull_partition_x86',[GAME/'bin/engine.dll',libs,fixture,native],run/f'partition-{state}-{repeat}.local.log')
            safety=execute('static_prop_hull_spatial_x64',[GAME/'tf_movies/maps/mtt_soldier.bsp',mf,query,owned],run/f'owned-{state}-{repeat}.local.log');assert 'safety=12' in safety
            assert owned.read_bytes()==native.read_bytes(),'full ordered hull lists'
            assert Path(str(owned)+'.registrations').read_bytes()==states,'physical bounds/disk/effective state/handles'
            assert Path(str(owned)+'.stored-boxes').read_bytes()==Path(str(native)+'.stored-boxes').read_bytes(),'padded bounds/masks/flags'
            records.append(dict(cache_fixture=state,repeat=repeat,ordered_sha256=sha(owned),stored_sha256=sha(str(owned)+'.stored-boxes'),registration_sha256=sha(str(owned)+'.registrations'),safety=safety))
    # Unsupported solids must reject transactionally rather than silently
    # disappearing from the map. Alter only a disposable copied BSP record.
    data=bytearray((GAME/'tf_movies/maps/mtt_soldier.bsp').read_bytes());g=struct.unpack_from('<I',data,568)[0]
    for j in range(struct.unpack_from('<I',data,g)[0]):
        tag,_,_,off,length=struct.unpack_from('<IHHII',data,g+4+16*j)
        if tag==0x73707270:break
    else:raise AssertionError('sprp absent')
    at=off+4+128*struct.unpack_from('<I',data,off)[0];at+=4+2*struct.unpack_from('<I',data,at)[0];at+=4;data[at+30]=2
    unsupported=run/'unsupported-solid.local.bsp';unsupported.write_bytes(data);out=run/'unsupported-output.bin'
    rejected=subprocess.run([builds['static_prop_hull_spatial_x64']['executable'],str(unsupported),str(manifest_file),str(query),str(out)],capture_output=True,text=True,timeout=60)
    (run/'unsupported.local.log').write_text(rejected.stdout+rejected.stderr)
    assert rejected.returncode!=0 and 'requires solid0/solid6' in rejected.stderr and not out.exists()
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in originals.items()) and all(sha(p)==h for p,h in receipts.items())
    assert all(sha(ROOT.parent/p)==h for p,h in deps.items())
    for lib in scope['libraries']:
        if (libs/Path(lib['source']).name).exists():assert sha(libs/Path(lib['source']).name)==lib['sha256']
    result=dict(status='VERIFIED PREPARED BSP HULL POPULATION AND ORDER',props=485,registered=145,nonsolid=339,missing_disabled=1,queries=nq,cache_fixture_states=2,repeats_per_fixture=2,fresh_original_registration_queries=reg_count,native_registration_repeats=2,native_registration=native_registration,records=records,builds=builds,source_sha256=frozen,guards=guards,accepted_receipts=receipts,original_sha256=originals,originals_unchanged=True,editor_dependencies_unchanged=543,editor_rebuilt=False,unsupported_solid_rejected_without_output=True,limits=['Original BSP supplies all 485 disk poses/model ordinals. Retained available hull assets compute actual bounds, without native boxes passed to owned process.','Missing/empty are explicit completed-cache fixtures authenticated to previous native registration inputs. General live/archive provider discovery is not established by loose-file absence.','Fresh original registration with recorded CreateHandle services and fresh original full hull partition execute in separate processes; this is not whole original engine startup.','Only solid0/solid6 one-solid assets; null-transform hulls, fixed insertion, full list/early-stop/coarse query controls from accepted benchmark corpus.','Surface lookup, world+prop trace merge, dynamic entities, spawn and editor integration remain later gates.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),queries=nq,props=485,registered=145)))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
