"""Actual ChangeTeam and complete base Spawn with null model/target services."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-spawn-startup-provenance/verify-fay5lkxj/results.json'
PRIOR_SHA='dd00225b6d88e03dccb1d0beacb5152ccab61a918662d60b4c2130d26b9b1599'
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
    for n in ('verify_entity_team_transfer.py','probe_entity_team_transfer.cpp','build_entity_team_transfer.cmd'):visit(ROOT/n)
    return out
def signed(n):return n if n<0x80000000 else n-0x100000000
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA}
    assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete team mutation',0x100c11c0,0x100c120c),('complete base Spawn',0x100c5310,0x100c537c),('runtime team getter',0x100b6440,0x100b6447)])
    assert image.word(0x10500354+0x17c)==0x100c11c0 and image.word(0x1046473c+0x17c)==0x100c11c0
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_entity_team_transfer.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('team_transfer_'+arch+'.exe');data=exe.read_bytes();pe=struct.unpack_from('<I',data,60)[0];assert data[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',data,pe+4)[0]==machine and struct.unpack_from('<H',data,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=60);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=1680,passed=True)
            data=output.read_bytes()
            if reference is None:reference=data
            else:assert data==reference,('full object/edict/accessor/event mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS team transfer '+arch+' repeat='+str(repeat),flush=True)
    at=cases=notifications=changes=zero_preserve=local_dirty=0;seen=set()
    while at<len(reference):
        mode,incoming,active,local,flags,network,n=struct.unpack_from('<7I',reference,at);at+=28
        key=(mode,incoming,active,local,flags,network);assert key not in seen;seen.add(key)
        assert mode<2 and signed(incoming) in (-2147483648,-1,0,1,2,3,2147483647) and signed(active) in (-1,0,1,2,3) and local in (0,1,2,255) and flags in (0,2,255) and network<2
        entity=reference[at:at+1024];edict=reference[at+1024:at+1040];accessor=reference[at+1040:at+1056];at+=1056;events=struct.unpack_from('<'+'I'*n,reference,at);at+=n*4
        changed=(mode==0 or incoming!=0) and incoming!=active;notify=changed and local==0 and network==1
        assert struct.unpack_from('<I',entity,0)[0]==0xe1 and struct.unpack_from('<I',entity,0x18)[0]==network
        assert struct.unpack_from('<I',entity,0x1e8)[0]==incoming and struct.unpack_from('<I',entity,0x1ec)[0]==(incoming if changed else active)
        assert entity[0x54]==local and entity[0x58]==(flags|1 if changed and local else flags)
        assert struct.unpack_from('<I',entity,0xb0)[0]==struct.unpack_from('<I',entity,0xdc)[0]==0
        assert struct.unpack_from('<I',edict)[0]==((0xa5000000|cases)|0x101 if notify else 0xa5000000|cases)
        assert struct.unpack_from('<H',accessor,2)[0]==(0 if notify else 0xd7d7)
        assert events==((1,(0xa5000000|cases)|0x101,active,0xd7d7) if notify else ())
        notifications+=notify;changes+=changed;local_dirty+=changed and local!=0;zero_preserve+=mode==1 and incoming==0;cases+=1
    assert at==len(reference) and cases==1680 and len(seen)==1680 and notifications==168 and changes==1344 and local_dirty==1008 and zero_preserve==120
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED ACTUAL INITIAL TO ACTIVE TEAM TRANSFER',cases_per_run=cases,team_mutations=changes,notification_accessor_calls=notifications,local_dirty_mutations=local_dirty,zero_initial_team_preservation_cases=zero_preserve,builds=builds,runs=runs,source_sha256=frozen,guards=guards,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Complete original ChangeTeam100C11C0 and base Spawn100C5310 execute together; team field writes are not supplied callbacks. Actual CTFTeamSpawn/base vtable17C targets checked. Owned x64 independently composes the two policies.',
        'Null targetname/model only; these other base Spawn services are explicitly absent, not implemented. Notification accessor10141FF0 is a declared host service; it records current flags/team and returns separate metadata storage, never sets desired team.',
        'Complete1024byte entity/16byte edict/16byte accessor state and events match. Only two declared fixture identity pointers are normalized after raw native state/guard assertions.',
        'Keyvalue parsing, complete constructor, allocation/list/string lifetime, actual player startup and later team changes remain incomplete. Authored TeamNum0 alone is not proof of actual active team. No editor integration.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
