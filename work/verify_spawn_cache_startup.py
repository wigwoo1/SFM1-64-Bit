"""Execute intact cache initializer; authenticate CRT and authored-field provenance."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261128-outer-spawn-live-geometry/verify-7qgg5l4r/results.json'
PRIOR_SHA='75c07dd296ef163490d81e7539fd2f9247a32c5686abca3c5add144fc9377dbe'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);text=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for name in re.findall(r'^from (\w+) import ',text,re.M):
                if (ROOT/(name+'.py')).is_file():visit(ROOT/(name+'.py'))
    for n in ('verify_spawn_cache_startup.py','probe_spawn_cache_startup.cpp','build_spawn_cache_startup.cmd','audit_spawn_startup_provenance.py'):visit(ROOT/n)
    return files
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA}
    assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    for n,h in prior['artifact_sha256'].items():assert sha(PRIOR.parent/n)==h;guards[str(PRIOR.parent/n)]=h
    server=GAME/'tf/bin/server.dll';bsp=GAME/'tf_movies/maps/mtt_soldier.bsp'
    image,evidence=verify_installed_ranges(server,run/'reference.local.txt',[
        ('complete cache initializer',0x1042ceb0,0x1042cec8),('DLL entry',0x103f07e0,0x103f0803),
        ('CRT dispatch',0x103f06ea,0x103f07e0),('CRT attach',0x103f0586,0x103f06ea),('complete constructor loop',0x103f4bc9,0x103f4c60),
        ('factory registration',0x1042b090,0x1042b0a8),('factory wrapper',0x102ea5a0,0x102ea5b8),('complete derived creation',0x102e9fb0,0x102ea018),
        ('complete spawn datamap initializer',0x102ea5c0,0x102ea633),('base team descriptor stores',0x100c7a79,0x100c7b06),
        ('complete base spawn',0x100c5310,0x100c537c),('runtime team getter',0x100b6440,0x100b6447)])
    def call(site,target):
        at=image.offset(site);assert image.b[at]==0xe8 and site+5+struct.unpack_from('<i',image.b,at+1)[0]==target
    def mov(site,destination,value):
        at=image.offset(site);assert image.b[at:at+2]==b'\xc7\x05' and image.u32(at+2)==destination and image.u32(at+6)==value
    call(0x103f07f9,0x103f06ea);call(0x103f073e,0x103f0586);call(0x103f05f8,0x103f4bc9)
    assert image.word(0x103f4c17)==0x1043c2ac and image.word(0x103f4c1c)==0x1043f560
    assert 0x1043c2ac<=0x1043ee24<0x1043f560 and image.word(0x1043ee24)==0x1042ceb0
    assert image.word(0x1043eafc)==0x1042b090 and image.word(0x105eb724)==0x10500340 and image.word(0x10500340)==0x102ea5a0
    call(0x102ea5a9,0x102e9fb0);assert image.word(0x1042b098)==0x1050077c and image.string(0x1050077c)=='info_player_teamspawn'
    assert image.word(0x105a01e0)==0x1060eeb8 and image.string(0x105eb758+8)=='.?AVCTFTeamSpawn@@'
    assert image.word(0x10500354-4)==0x10571df4 and image.word(0x10571df4+12)==0x105eb758
    fields=[]
    for i in range(7):
        address=0x105eb7b4+60*i;row=[image.word(address+4*j) for j in range(15)]
        fields.append(dict(address=hex(address),kind=row[0],name=image.string(row[1]),offset=row[2],size=row[3]&65535,flags=row[3]>>16,key=image.string(row[4]),input_function=hex(row[6]) if row[6] else None,bytes=row[8]))
    assert fields[0]==dict(address='0x105eb7b4',kind=6,name='m_bDisabled',offset=0x3ac,size=1,flags=6,key='StartDisabled',input_function=None,bytes=1)
    mov(0x102ea60f,0x105eb718,0x10591380)
    mov(0x100c7a7f,0x10592604,0x104653cc);mov(0x100c7a89,0x10592608,0x1e8);mov(0x100c7a93,0x10592610,0x104653c4)
    assert image.string(0x104653cc)=='m_iInitialTeamNum' and image.string(0x104653c4)=='TeamNum'
    mov(0x100c7ab5,0x10592640,0x10464114);mov(0x100c7abf,0x10592644,0x1ec);assert image.string(0x10464114)=='m_iTeamNum'
    data=bsp.read_bytes();offset,size=struct.unpack_from('<2I',data,8);entities=[dict(re.findall(r'"([^"\r\n]*)"\s*"([^"\r\n]*)"',row)) for row in re.findall(r'\{([^{}]*)\}',data[offset:offset+size].decode('ascii'))]
    authored=[dict(ordinal=i,fields=e) for i,e in enumerate(entities) if e.get('classname') in ('worldspawn','info_player_start','info_player_teamspawn')];spawn=[e for e in authored if e['fields']['classname']=='info_player_teamspawn'];assert len(entities)==93 and len(spawn)==1 and spawn[0]['ordinal']==78 and spawn[0]['fields']['TeamNum']=='0' and spawn[0]['fields']['StartDisabled']=='0'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_spawn_cache_startup.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('cache_startup_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0];assert raw[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(server) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=30);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=16,passed=True)
            raw=output.read_bytes();assert len(raw)==16*36
            for seed in range(16):assert struct.unpack_from('<I',raw,seed*36)[0]==seed and struct.unpack_from('<4I',raw,seed*36+20)==(0xffffffff,)*4
            if reference is None:reference=raw
            else:assert raw==reference,'complete native/owned/repeat mismatch'
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)))
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    provenance=[
        dict(item='recent spawn caches',source='CRT slot1043EE24 ->1042CEB0; CRT loop103F4BC9',authored=None,established='Four UINT32_MAX handles immediately after this initializer',status='VERIFIED isolated execution and CRT registration; later state UNVERIFIED'),
        dict(item='authored TeamNum',source='BSP ordinal78; base descriptor stores100C7A7F..100C7A9D',authored='0',established='Key targets initial team offset1E8, not active team1EC',status='VERIFIED mapping; actual keyvalue dispatch UNVERIFIED'),
        dict(item='active team',source='getter100B6440; complete base spawn100C5310',authored=None,established='Base Spawn requests virtual17C only when initial team is nonzero',status='VERIFIED static branch; post-startup team UNVERIFIED'),
        dict(item='disabled',source='typedescription105EB7B4; derived creation102E9FB0',authored='StartDisabled=0',established='Key maps byte3AC; successful derived creation clears byte3AC after base constructor',status='VERIFIED static mapping/write; full creation/keyvalue/Spawn execution UNVERIFIED'),
        dict(item='entity table',source='file pointer105A01E0=1060EEB8',authored=None,established='Cache table and inline classname list share declared native owner',status='VERIFIED file pointer; constructor/serial/allocation/retirement UNVERIFIED'),
        dict(item='player/world/rules',source='runtime interfaces/BSS globals10635CA0/10636664',authored='worldspawn; no authored player entity in this corpus',established=None,status='UNVERIFIED post-startup provenance; cannot infer from image zeros or authored spawn')]
    result=dict(status='VERIFIED CACHE STARTUP; PARTIAL ENTITY STARTUP PROVENANCE',cases_per_run=16,builds=builds,runs=runs,source_sha256=frozen,guards=guards,verified_spans=evidence,authored=authored,spawn_fields=fields,provenance=provenance,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Only complete cache initializer executes; no original DLL startup/application/GUI. CRT invocation path is static evidence, not execution of all constructors.','Factory, datamap mapping and base Spawn branch are checked against installed code/data; allocation/base constructor/string interning/keyvalue dispatch/team change/Spawn/Activate and player startup remain unexecuted.','No editor integration or initialized entity provider; no runtime team/order/lifetime inferred from BSP or constructor defaults.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'),provenance=provenance),indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
