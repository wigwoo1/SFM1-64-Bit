"""Complete original fresh CTFTeamSpawn factory composition versus owned x64."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261128-entity-retirement/verify-d60kpe2v/results.json'
PRIOR_SHA='698156bcf81e5ae37eeaa85cf4b04f01944fb551ab5a9d1a8dd78dd9d4ea8a61'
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
    for n in ('verify_team_spawn_fresh_factory.py','probe_team_spawn_fresh_factory.cpp','build_team_spawn_fresh_factory.cmd'):visit(ROOT/n)
    return out
def put(b,p,v):struct.pack_into('<I',b,p,v&0xffffffff)
def validate(data):
    at=cases=observations=0;seen=set();span=0x20038
    orders=((0,2048,1,1024,17),(2048,17,1024,1,0))
    names=((None,b'',b'info_player_teamspawn',b'INFO_PLAYER_TEAMSPAWN',b'custom_spawn'),(b'custom_spawn',b'CUSTOM_SPAWN',b'info_player_teamspawn',None,b''))
    while at<len(data):
        factoryMode,stream,provided,order,pattern=struct.unpack_from('<5I',data,at);at+=20;key=(factoryMode,stream,provided,order,pattern);assert key not in seen;seen.add(key)
        assert factoryMode<2 and stream<3 and provided<2 and order<2 and pattern<2
        indices=orders[order];classes={};ids=[];spellings=[];highest=0
        serials=[0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767 for i in range(8192)]
        records=bytearray(b'\xd3'*(2050*16+64))
        for index in indices:struct.pack_into('<4I',records,32+16*index,0x7fffffff,0xaabbccdd,0x12345678,0x11223344)
        for actor,index in enumerate(indices):
            priorSize=len(classes);text=names[pattern][actor];classId=0;spelling=None
            if text:
                folded=text.lower()
                if folded not in classes:classes[folded]=(len(classes)+1,text)
                classId,spelling=classes[folded]
            ids.append(classId);spellings.append(spelling);handle=index|(serials[index]<<16)
            oldHighest=highest;highest=max(highest,index)
            expectedEvents=[(0,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,0,priorSize,actor,actor,oldHighest),
                            (1,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,classId,len(classes),actor,actor,oldHighest),
                            (2,actor,index,handle,0xc40000,0,actor+1,classId,len(classes),actor+1,actor+1,highest),
                            (3,actor,index,handle,0xc40000,0,actor+1,classId,len(classes),actor+1,actor+1,highest)]
            actualEvents=[struct.unpack_from('<12I',data,at+j*48) for j in range(4)];at+=192
            assert actualEvents==expectedEvents,('independent full factory intermediate state',key,actor)
            observations+=4;actualOwner=data[at:at+span];at+=span;expectedOwner=bytearray(b'\xa5'*span);put(expectedOwner,0,0xe102)
            active=indices[:actor+1]
            for i,serial in enumerate(serials):
                entity=0;previous=i if i<2049 else 0xffffffff if i==2049 else i-1;following=i if i<2049 else 0xffffffff if i==8191 else i+1
                if i in active:
                    ordinal=active.index(i);entity=0xe200+ordinal;previous=active[ordinal-1] if ordinal else 0xffffffff;following=active[ordinal+1] if ordinal+1<len(active) else 0xffffffff
                struct.pack_into('<4I',expectedOwner,4+16*i,entity,serial,previous,following)
            struct.pack_into('<4I',expectedOwner,0x20004,active[0],active[-1],2049,8191);expectedOwner[0x20014:]=b'\0'*(span-0x20014);expectedOwner[0x20021:0x20024]=b'\xa5'*3
            struct.pack_into('<3I',expectedOwner,0x20014,highest,actor+1,actor+1)
            assert actualOwner==expectedOwner,('independent complete registered owner',key,actor)
            for i in range(actor+1):
                entity=data[at:at+0x500];at+=0x500;length=struct.unpack_from('<I',data,at)[0];at+=4
                actualSpelling=None if length==0xffffffff else data[at:at+length]
                if length!=0xffffffff:at+=length
                assert actualSpelling==spellings[i],('retained actual classname text/first spelling',key,actor,i)
                expected=bytearray(b'\xa5'*0x500);expected[64:64+0x3c8]=b'\0'*0x3c8
                fields={0:0xe109,12:0xe102,16:0xe103,0x14:0xe200+i,0x18:0xe300+indices[i],0x44:0xe105,0x50:0xe106,0x164:0xe107,0x168:0xe108,0x5c:0xe400+ids[i] if ids[i] else 0,0x40:0xffffffff,0x80:120,0xf4:0xffffffff,0xfc:0xffffffff,0x11c:0xc40000,0x22c:0x3f800000,0x240:0x3f800000,0x254:0x3f800000,0x264:0x3f800000,0x268:0x3f800000,0x328:32,0x32c:5,0x330:512,0x334:512,0x338:512}
                fields.update({p:0xffffffff for p in (0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c,0x3bc,0x3c0,0x3c4)})
                fields[0x354]=indices[i]|(serials[indices[i]]<<16)
                for p,v in fields.items():put(expected,64+p,v)
                struct.pack_into('<H',expected,64+0x18c,0xffff)
                assert entity==expected,('independent complete derived/base/zero/neighbor state',key,actor,i)
            struct.pack_into('<4I',records,32+16*index,4,serials[index]&1023,0xe500+actor,0xe200+actor)
            assert data[at:at+len(records)]==records,('independent all records/bindings/serials/guards',key,actor);at+=len(records)
        cases+=1
    assert at==len(data) and cases==len(seen)==48 and observations==960
    return cases,observations
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print('Run '+str(run),flush=True)
    fixture=(ROOT/'classname_pool_factory_test_fixture.h').read_text();accepted=(ROOT/'probe_classname_pool.cpp').read_text().split('int main(int argc,char** argv)',1)[0];assert fixture.split('\n',2)[2]==accepted
    frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2));guards={str(PRIOR):PRIOR_SHA};assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for name,h in prior['source_sha256'].items():assert sha(ROOT/name)==h;guards[str(ROOT/name)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    image,evidence=verify_installed_ranges(SERVER,run/'reference.local.txt',[
        ('complete derived factory',0x102e9fb0,0x102ea018),('complete factory networkable wrapper',0x102ea5a0,0x102ea5b8),('complete classname setter',0x100b7ed0,0x100b7f80),('complete notification initializer',0x1041ad20,0x1041ad36),('complete notification reset',0x10110840,0x101108a2),('complete notification entry',0x10110d80,0x10110d93),('complete notification update',0x10110c70,0x10110d71),('complete absent removal',0x10110330,0x10110399),('complete notification flags22',0x100cd1a0,0x100cd1f2),('complete notification flags23',0x100cd200,0x100cd27d),('complete handle getter',0x1002af00,0x1002af07),('complete virtual6C',0x1002ac90,0x1002ac91),('complete virtual158',0x102c93c0,0x102c93c3),('complete registered pool initializer',0x1041d6d0,0x1041d6f2),('complete classname intern wrapper',0x10155830,0x10155869),('complete insert search with lazy empty-node initialization',0x10372650,0x1037273c),('complete tree find with lazy empty-node initialization',0x103753b0,0x103754aa),('complete reserved registration',0x10111960,0x101119be),('complete list append/relink helper',0x10111620,0x1011167f),('complete actual entity handle setter',0x100b6fe0,0x100b7004),('complete actual identity getter',0x100db070,0x100db073),
        ('complete global OnAdd',0x1010ff20,0x1010ff9a),('complete base OnAdd no-op',0x1000f700,0x1000f703),('complete base list constructor',0x10111680,0x10111751),('complete registered global initializer',0x1041acc0,0x1041ad0f),('complete actual RandomInt wrapper',0x101fa290,0x101fa2a1),
        ('complete base entity construction',0x100c4660,0x100c4cef),('complete zero allocation',0x100b4670,0x100b4683),('complete zero provider wrapper',0x10173420,0x1017344f),('complete storage release',0x10173400,0x10173417),('complete network attach',0x10218a70,0x10218aac),('complete network owner getter',0x10170f40,0x10170f44)])
    assert image.word(0x1043cd0c)==0x1041ad20 and image.word(0x105a0208)==0x1047d4ec
    assert all(image.word(0x105a0208+p)==0 for p in range(0x4004,0x4018,4))
    assert image.word(0x10500354+0x6c)==0x1002ac90 and image.word(0x10500354+0x70)==0x100b7ed0 and image.word(0x10500354+0x158)==0x102c93c0 and image.word(0x10500354+8)==0x1002af00
    assert imported_service(image,0x1043c29c)==dict(module='vstdlib.dll',symbol='RandomInt',iat_va='0x1043c29c')
    for vt in (0x1046473c,0x10500354):assert image.word(vt+4)==0x100b6fe0 and image.word(vt+0x14)==0x100db070
    assert image.word(0x1047d4d0)==0x1010ff20 and image.word(0x1047d600)==0x1000f700 and image.word(0x104cff8c+0x1c)==0x10170f40 and image.word(0x1043cd04)==0x1041acc0 and image.word(0x105a01e0)==0x1060eeb8
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    build=subprocess.run(['cmd','/c',str(ROOT/'build_team_spawn_fresh_factory.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for arch in ('x86','x64'):
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={};runs=[];reference=None
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        exe=run/('team_spawn_fresh_factory_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.stdout,p.stderr);assert json.loads(p.stdout)==dict(cases=48,factories=240,observations=960,passed=True)
            data=output.read_bytes();cases,observations=validate(data)
            if reference is None:reference=data
            else:assert data==reference,('whole owner/entity/record/intermediate state mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output)));print('PASS complete spawn factory '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED COMPLETE FRESH TEAM SPAWN FACTORY',cases_per_run=cases,factories_per_run=240,observed_calls_per_run=observations,native_factory_callee_hooks=0,source_sha256=frozen,guards=guards,builds=builds,runs=runs,verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual complete102E9FB0 derived factory and102EA5A0 wrapper execute with actual zero allocation, full base construction, real pool/global owner/notification initialization, interning, pending-or-created record attachment, edict-index calculation, registration, record networkable binding, virtual6C and full100CD1A0/100CD200 notification bodies. Four entries only observe/resume. No classname, handle, registration or notification callee replaced.',
        '48scenarios, five entities each; direct/wrapper modes, three serial streams, pending/nonpending engine records, two index orders including0/2048 and null/empty/case-equivalent/custom classnames. Complete8192slot owner, whole constructed entities, actual retained classname text and all2050record/neighbor bytes independently checked at240snapshots. All960intermediate factory events independently reconstructed and matched twice per architecture. Caller input mutated, retained strings validated, logical removal precedes provider release, pool clear/destructor storage guards checked.',
        'Registered1041AD20 initialization/reset10110840 executes, writes8192FFFF position markers, preserves static interface and empties collection storage. Natural freshC40000flags use actual absent-removal notification branch; actual virtual158false/zero movement leaves flags unchanged. No constructor flag shortcut. This does not implement active think/movement collection entries, scheduling, or dynamic notifications.',
        'Underlying successful entity/string/node allocation/reallocation/release, retained engine record creation(-1), controlled RandomInt, atexit registration and declared clock/record-base/zero-origin/CPU inputs supplied. Pending record is a declared retained input consumed/cleared by actual setter; real producer ownership/allocation-failure/record-retirement/global game-system startup/shutdown remain unverified. Only successful fresh valid indices covered; no allocation-null guarantees.',
        'Owned logical factory composes native-width entity/record/pool identities and indexed ownership. It is not the original32bit C++ ABI; original+12interface adjustment is asserted only in reference wrapper while owned bindings use explicit native-width network identity. Authenticated lazy pool empty-node initialization checked exactly; whole private image outside declared owner/pool/pending and exact lazy marker writes and notification map/unrelated entity bytes preserved, original executable sections intact. Editor package/543dependencies unchanged; no GUI/original-file writes. Full keyvalue/Spawn/post-startup/player/world behavior and editor integration remain incomplete.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(status=receipt['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
