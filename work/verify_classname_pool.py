"""Actual global classname pool initialization, interning, growth and lifetime."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-factory-attachment/verify-xnukbbhk/results.json'
PRIOR_SHA='9748d8be00f46fa981fec5901dab65a02d4e4cefc002726fc7463e2c3f6f6713'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p);text=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',text,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for n in ('verify_classname_pool.py','probe_classname_pool.cpp','build_classname_pool.cmd'):visit(ROOT/n)
    return out
def corpus():
    first=[None,'','info_player_teamspawn','INFO_PLAYER_TEAMSPAWN','Info_Player_TeamSpawn','z','A','a','a0','A0','a*','A*','item#0','ITEM#0',' space','\tname','\x80a','\x80A','\xff','ABC\x80','abc\x80']
    first += [f'class_{j:04d}_alpha' for j in range(600)]
    first += [f'CLASS_{j:04d}_ALPHA' for j in reversed(range(600))]
    first += ['long_'+'x'*2048,'LONG_'+'X'*2048,None,'']
    second=[None,'','INFO_PLAYER_TEAMSPAWN','info_player_teamspawn','Class_reborn','CLASS_REBORN']+[f'reused_{j:03d}' for j in range(70)]+['REUSED_000']
    return [[None if s is None else s.encode('latin1') for s in seq] for seq in (first,second)]
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete registered global pool initializer',0x1041d6d0,0x1041d6f2),('complete pool constructor',0x1038bb70,0x1038bbce),('complete wrapper',0x10155830,0x10155869),('complete pool intern',0x1038bbe0,0x1038bc71),
        ('complete string duplicate',0x100018a0,0x100018e8),('complete default comparator',0x1038ba70,0x1038ba90),('complete ASCII comparison',0x10381690,0x1038170e),
        ('complete tree find',0x103753b0,0x103754aa),('complete insert search',0x10372650,0x1037273c),('complete node allocation',0x10043f50,0x10044050),('complete insert/fixup entry',0x1037aae0,0x1037ab58),('complete node growth',0x103d87d0,0x103d8876),
        ('complete string clear',0x1038bb10,0x1038bb6c),('complete first inorder',0x10155a30,0x10155af7),('complete next inorder',0x10155b00,0x10155cf8),('complete tree clear',0x10376830,0x103768e2),('complete pool destructor',0x1038bbd0,0x1038bbe0),('complete tree destructor',0x1037b4f0,0x1037b554),
        ('registered shutdown context STATIC ONLY',0x10434090,0x104340a4)])
    assert image.word(0x1043d260)==0x1041d6d0
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    rows=corpus();wire=struct.pack('<I',len(rows))
    for seq in rows:
        wire+=struct.pack('<I',len(seq))
        for token in seq:wire+=struct.pack('<i',-1 if token is None else len(token))+(token or b'')
    input=run/'input.local.bin';input.write_bytes(wire);guards[str(input)]=sha(input)
    build=subprocess.run(['cmd','/c',str(ROOT/'build_classname_pool.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('classname_pool_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(input),str(output)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr)
            summary=json.loads(p.stdout);assert summary==dict(calls=1302,epochs=2,passed=True,node_reallocations=12 if arch=='x86' else 0)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('exact pointer-identity/text/count/clear stream mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),summary=summary));print('PASS classname ownership '+arch+' repeat='+str(repeat),flush=True)
    at=calls=0;next_identity=1;epoch_unique=[];fold=bytes(c+32 if 65<=c<=90 else c for c in range(256))
    for epoch,seq in enumerate(rows):
        expected={}
        for index,token in enumerate(seq):
            kind,actualEpoch,actualIndex,identity,count,length=struct.unpack_from('<6I',reference,at);at+=24;spelling=reference[at:at+length];at+=length
            assert (kind,actualEpoch,actualIndex)==(1,epoch,index)
            if not token:expected_identity=0;expected_spelling=b''
            else:
                key=token.translate(fold)
                if key not in expected:expected[key]=(next_identity,token);next_identity+=1
                expected_identity,expected_spelling=expected[key]
            assert identity==expected_identity and spelling==expected_spelling and count==len(expected),('independent first spelling/equality',epoch,index)
            calls+=1
        assert struct.unpack_from('<4I',reference,at)==(2,epoch,len(expected),0);at+=16;epoch_unique.append(len(expected))
    assert at==len(reference) and calls==1302 and epoch_unique==[612,72] and next_identity-1==684
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED CLASSNAME POOL OWNERSHIP AND LIFETIME',calls_per_run=calls,unique_strings_per_epoch=epoch_unique,string_allocations_including_destructor_case=685,native_moving_node_reallocations=12,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual registered initializer1041D6D0, constructor1038BB70(mode0), wrapper10155830, intern1038BBE0, real string allocation/copy and tree lookup/insertion/rotation/growth execute intact. Only underlying allocate/reallocate/free storage and atexit registration are host services. No desired string/tree answers supplied.',
        'Actual clear1038BB10 and direct pool destructor1038BBD0 execute, including live-string destructor cleanup and tree-buffer release. Initial/repeated empty clear, reinsertion after clear, caller-buffer mutation, first-spelling/equal-pointer retention,12forced-moving node reallocations and poisoned retired blocks verified. All685string allocations and node storage released without guard damage.',
        'Owned x64 owns stable native char pointers in an independent map with ASCII-only folded keys, preserving first spelling. It reproduces wrapper semantics, not original16bit tree topology/capacity/ABI or direct raw-pool empty insertion. Native and owned result identity/text/count/lifetime streams match; internal node allocation counts intentionally differ.',
        'Successful allocations and corpus up to612unique names per epoch only. Original capacity exhaustion/allocator failures, concurrent access, unbounded binary encodings or lifetime after clear are not certified. Returned pointers expire at clear/destruction; host must outlive pool and release without throwing.',
        'CRT registration link statically checked. Full DLL/game-system startup/shutdown is not executed; registered global shutdown10434090 additionally calls system cleanup, whereas this gate executes the real pool destructor directly. Complete classname setter, derived factory, owner slot/list/serial registration/retirement, actual player/world state and editor integration remain incomplete. No original GUI or file writes.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
