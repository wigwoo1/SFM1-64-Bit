"""Actual constructed entity team transfer through real server/engine accessor."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
ENGINE=SERVER.parents[2]/'bin/engine.dll'
PRIOR=TEST/'20261128-team-spawn-factory/verify-kwcyh1zo/results.json'
PRIOR_SHA='35769d5256dc04a25d48aefa1fea34371ea2925c7a72fb1928dbde9a1e9e9bf3'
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
    for n in ('verify_constructed_entity_change_accessor.py','probe_constructed_entity_change_accessor.cpp','build_constructed_entity_change_accessor.cmd'):visit(ROOT/n)
    return out
def put(b,p,v):struct.pack_into('<I',b,p,v&0xffffffff)
def baselines(raw):
    at=0;out={}
    while at<len(raw):
        mode,stream,provided,order,pattern=struct.unpack_from('<5I',raw,at);at+=20
        for actor in range(5):
            at+=192;start=at;at+=0x20038;entityOffsets=[]
            for i in range(actor+1):
                entityOffsets.append(at-start);at+=0x500;length=struct.unpack_from('<I',raw,at)[0];at+=4
                if length!=0xffffffff:at+=length
            recordOffset=at-start;at+=2050*16+64
            if mode==1 and pattern==0 and actor==4:out[(stream,provided,order)]=(raw[start:at],entityOffsets,recordOffset)
    assert at==len(raw) and len(out)==12
    return out
def validate(data,base):
    at=cases=observations=0;seen=set();orders=((0,2048,1,1024,17),(2048,17,1024,1,0));requests=(0,2,2,0,-1,32767,-2147483648,2147483647,0,0)
    while at<len(data):
        stream,provided,order=struct.unpack_from('<3I',data,at);at+=12;key=(stream,provided,order);assert key not in seen;seen.add(key);assert key in base
        baseline,entityOffsets,recordOffset=base[key];expected=bytearray(baseline);accessors=bytearray(b'\xd7'*(2050*4+64));teams=[0]*5;flags=[4]*5
        for actor,index in enumerate(orders[order]):
            for transition,requested in enumerate(requests):
                actualActor,actualTransition,actualIndex,actualRequested,n=struct.unpack_from('<5I',data,at);at+=20
                old=teams[actor];changed=old!=requested;marker=0x5100+transition
                assert (actualActor,actualTransition,actualIndex,actualRequested,n)==(actor,transition,index,requested&0xffffffff,3 if changed else 0)
                struct.pack_into('<H',accessors,34+4*index,marker)
                if changed:flags[actor]|=0x101
                expectedEvents=[(stage,actor,index,old&0xffffffff,requested&0xffffffff,flags[actor],0xd7d7,marker) for stage in range(3)] if changed else []
                actualEvents=[struct.unpack_from('<8I',data,at+j*32) for j in range(n)];at+=n*32
                assert actualEvents==expectedEvents,('actual server/engine/index call order and pre-assignment state',key,actor,transition)
                observations+=n;teams[actor]=requested;put(expected,entityOffsets[actor]+64+0x1ec,requested);put(expected,recordOffset+32+16*index,flags[actor])
                if changed:struct.pack_into('<H',accessors,34+4*index,0)
                assert data[at:at+len(expected)]==expected,('whole freshly constructed entity/record/owner/classname baseline',key,actor,transition);at+=len(expected)
                assert data[at:at+len(accessors)]==accessors,('whole engine accessor table and guard state',key,actor,transition);at+=len(accessors)
        cases+=1
    assert at==len(data) and cases==len(seen)==12 and observations==1260
    return cases,observations
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    fixture=(ROOT/'team_spawn_change_accessor_test_fixture.h').read_text();accepted=(ROOT/'probe_team_spawn_fresh_factory.cpp').read_text().split('int main(int argc,char** argv)',1)[0];assert fixture.split('\n',2)[2]==accepted
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for name,h in prior['source_sha256'].items():assert sha(ROOT/name)==h;guards[str(ROOT/name)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    previous=prior['runs'][0];assert sha(previous['output'])==previous['sha256'];guards[previous['output']]=previous['sha256'];base=baselines(Path(previous['output']).read_bytes())
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete actual ChangeTeam',0x100c11c0,0x100c120c),('complete actual server accessor bridge',0x10141ff0,0x10142002),('actual server engine interface acquisition',0x10146ea5,0x10146eb7),('complete derived factory',0x102e9fb0,0x102ea018),('complete factory networkable wrapper',0x102ea5a0,0x102ea5b8),('complete classname setter',0x100b7ed0,0x100b7f80),('complete notification initializer',0x1041ad20,0x1041ad36),('complete notification reset',0x10110840,0x101108a2),('complete notification entry',0x10110d80,0x10110d93),('complete notification update',0x10110c70,0x10110d71),('complete absent removal',0x10110330,0x10110399),('complete notification flags22',0x100cd1a0,0x100cd1f2),('complete notification flags23',0x100cd200,0x100cd27d),('complete handle getter',0x1002af00,0x1002af07),('complete virtual6C',0x1002ac90,0x1002ac91),('complete virtual158',0x102c93c0,0x102c93c3),('complete registered pool initializer',0x1041d6d0,0x1041d6f2),('complete classname intern wrapper',0x10155830,0x10155869),('complete insert search with lazy empty-node initialization',0x10372650,0x1037273c),('complete tree find with lazy empty-node initialization',0x103753b0,0x103754aa),('complete reserved registration',0x10111960,0x101119be),('complete list append/relink helper',0x10111620,0x1011167f),('complete actual entity handle setter',0x100b6fe0,0x100b7004),('complete actual identity getter',0x100db070,0x100db073),
        ('complete global OnAdd',0x1010ff20,0x1010ff9a),('complete base OnAdd no-op',0x1000f700,0x1000f703),('complete base list constructor',0x10111680,0x10111751),('complete registered global initializer',0x1041acc0,0x1041ad0f),('complete actual RandomInt wrapper',0x101fa290,0x101fa2a1),
        ('complete base entity construction',0x100c4660,0x100c4cef),('complete zero allocation',0x100b4670,0x100b4683),('complete zero provider wrapper',0x10173420,0x1017344f),('complete storage release',0x10173400,0x10173417),('complete network attach',0x10218a70,0x10218aac),('complete network owner getter',0x10170f40,0x10170f44)])
    assert image.word(0x1043cd0c)==0x1041ad20 and image.word(0x105a0208)==0x1047d4ec
    assert all(image.word(0x105a0208+p)==0 for p in range(0x4004,0x4018,4))
    assert image.word(0x10500354+0x6c)==0x1002ac90 and image.word(0x10500354+0x70)==0x100b7ed0 and image.word(0x10500354+0x158)==0x102c93c0 and image.word(0x10500354+8)==0x1002af00
    assert imported_service(image,0x1043c29c)==dict(module='vstdlib.dll',symbol='RandomInt',iat_va='0x1043c29c')
    for vt in (0x1046473c,0x10500354):assert image.word(vt+4)==0x100b6fe0 and image.word(vt+0x14)==0x100db070
    assert image.word(0x1047d4d0)==0x1010ff20 and image.word(0x1047d600)==0x1000f700 and image.word(0x104cff8c+0x1c)==0x10170f40 and image.word(0x1043cd04)==0x1041acc0 and image.word(0x105a01e0)==0x1060eeb8
    engine,engineEvidence=verify_installed_ranges(ENGINE,run/'engine-reference.local.txt',[
        ('complete engine accessor',0x1012ada0,0x1012adbc),('complete validated record index',0x101b17c0,0x101b17ee),('complete engine interface factory',0x1012a190,0x1012a196),('complete interface registration',0x1030c010,0x1030c025)])
    assert engine.base==0x10000000
    assert image.string(0x10495ce0)==engine.string(0x1034bb28)=='VEngineServer022'
    assert engine.word(engine.word(0x10402a1c)+0x180)==0x1012ada0 and image.word(0x10500354+0x17c)==0x100c11c0
    assert any(Path(p).resolve()==ENGINE.resolve() and sha(ENGINE)==h for p,h in guards.items()),'original engine must already be guarded'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_constructed_entity_change_accessor.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('constructed_change_accessor_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(ENGINE) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=12,team_calls=600,notifications=420,passed=True)
            data=output.read_bytes();cases,observations=validate(data,base)
            if reference is None:reference=data
            else:assert data==reference,('whole owner/entity/record/intermediate state mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS real constructed team/accessor '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED CONSTRUCTED TEAM TRANSFER WITH REAL ENGINE ACCESSOR',cases_per_run=cases,constructed_entities_per_run=60,team_calls_per_run=600,changed_team_notifications_per_run=420,observed_calls_per_run=observations,native_team_accessor_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,engine_verified_spans=engineEvidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual complete CTFTeamSpawn factories construct/register60entities using real validated pool/owner/notification lifecycle and retained provider record storage. Actual derived virtual17C dispatches100C11C0; actual10141FF0 server bridge calls the real relocated VEngineServer022 object virtual180=1012ADA0, which calls real101B17C0 index calculation. Three hardware entries observe/resume only; no team/accessor/index result supplied by a callback.',
        '12batches x5actors x10sequential team calls, three serial streams, supplied/created records and two orders including0/last-valid2048. Zero/equal/repeated/nonzero/negative/extreme teams. All8192owner slots, whole five entity/classname states,2050record entries,2050accessors and neighbor guards compared independently at600snapshots. Changed420calls yield1260observed server/engine/index events; unchanged calls make no accessor call and preserve supplied marker. Upper16 accessor reset, lower16 preserved, edict flags OR101 and old-team-before-reset order verified.',
        'Engine image mapped with Windows relocation using test-only legacy DONT_RESOLVE_DLL_REFERENCES: no DllMain/engine startup/import dependencies loaded; tier0/vstdlib absence asserted before/after. Only authenticated leaf valid-index accessor/factory methods run; both server/engine executable sections and complete module images preserved during team transfer. This is not a production DLL-loading strategy or normal original engine runtime.',
        'Underlying engine record/accessor arrays/count2049 are declared retained host storage inputs, not proof of engine allocation, accessor initialization or retirement. Owned record ordinal comes from native-width record storage, bounds-checked logical lookup returns four-byte entry. Invalid indices excluded on original side; engine error-warning/out-of-range behavior not claimed. Record/object/pool lifetimes and provider cleanup asserted.',
        'Owned native64 test runs without original DLL inputs and retains pointers above4GiB. No editor dependency change/rebuild, no original GUI/file writes. This gate verifies actual ChangeTeam, NOT derived Spawn: actual Spawn90=102E9DD0 additionally needs game-rule hull data, world hull trace/filter and further state. Keyvalue initialization, full derived Spawn, player/world startup and editor integration remain incomplete.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
