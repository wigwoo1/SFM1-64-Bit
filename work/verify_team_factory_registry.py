"""Genuine registered team creation, name ownership and registry retirement."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from verify_team_entity_initialization import fresh
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261129-team-entity-initialization/verify-vw1q92hx/results.json'
PIN='a1005f76bb60f6cacc5a194167fbdd93a92b8cb60f80e541b8d9acfbcf4b2742'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    out={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in out:return
        out[n]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for n in ('verify_team_factory_registry.py','probe_team_factory_registry.cpp','build_team_factory_registry.cmd'):visit(ROOT/n)
    return out

def check_fixture_promotion():
    s=(ROOT/'team_spawn_change_accessor_test_fixture.h').read_text()
    s=s.replace('// Exact accepted full-factory pre-main fixture, kept frozen by verifier.','// Team factory test fixture promoted from accepted spawn fixture; verifier checks exact transforms.')
    s=s.replace('source_team_spawn_fresh_factory_candidate.h','source_team_entity_fresh_factory_candidate.h').replace('SourceTeamSpawnFreshStateCandidate','SourceTeamEntityFreshFactoryStateCandidate').replace('0x3c8','0x42c').replace('0x10500354','0x1051291c')
    a='for(unsigned j=0;j<3;++j)put<uint32_t>(e,0x3bc+j*4,s.derivedReferences[j]);e[0x3ac]=s.disabled?1:0;'
    b='for(const auto& v:s.vectors)require(!v.data&&!v.cache&&!v.capacity&&!v.grow&&!v.count,"fresh team vectors");for(char c:s.name)require(c==0,"fresh inline team name");require(!s.slot3f4&&!s.slot3f8&&!s.slot3fc&&!s.slot400&&!s.index&&!s.color&&!s.slot420&&!s.slot424,"fresh team fields");put<uint32_t>(e,0x428,s.reference428);'
    assert a in s and s.replace(a,b)==(ROOT/'team_entity_factory_test_fixture.h').read_text()

def registry_wire():
    names=sorted(['tf_team']+['team_alias_'+str(i) for i in range(139)])
    return struct.pack('<I',140)+b''.join(struct.pack('<II',len(n),1)+n.encode('ascii') for n in names)

def oracle():
    result=bytearray(registry_wire());frames=[]
    orders=((0,2048,1,1024,17),(2048,17,1024,1,0));queries=(b'tf_team',b'TEAM_ALIAS_0',b'team_alias_138',b'TEAM_ALIAS_69',b'Tf_TeAm')
    for stream in range(3):
        serials=[0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767 for i in range(8192)]
        for provided in range(2):
            for order in range(2):
                result.extend(struct.pack('<5I',1,stream,provided,order,0));indices=orders[order];classes={};spellings=[];ids=[];highest=0
                records=bytearray([0xd3])*(2050*16+64)
                for index in indices:struct.pack_into('<4I',records,32+16*index,0x7fffffff,0xaabbccdd,0x12345678,0x11223344)
                for actor,index in enumerate(indices):
                    old_size=len(classes);text=queries[actor]
                    if text.lower() not in classes:classes[text.lower()]=(len(classes)+1,text)
                    class_id,spelling=classes[text.lower()];ids.append(class_id);spellings.append(spelling);handle=index|(serials[index]<<16);old_highest=highest;highest=max(highest,index)
                    events=[(0,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,0,old_size,actor,actor,old_highest),
                      (1,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,class_id,len(classes),actor,actor,old_highest),
                      (2,actor,index,handle,0xc40000,0,actor+1,class_id,len(classes),actor+1,actor+1,highest),
                      (3,actor,index,handle,0xc40000,0,actor+1,class_id,len(classes),actor+1,actor+1,highest)]
                    result.extend(b''.join(struct.pack('<12I',*e) for e in events));active=indices[:actor+1]
                    owner=bytearray([0xa5])*0x20038;struct.pack_into('<I',owner,0,0xe102)
                    for i,serial in enumerate(serials):
                        identity=0;previous=i if i<2049 else 0xffffffff if i==2049 else i-1;following=i if i<2049 else 0xffffffff if i==8191 else i+1
                        if i in active:
                            ordinal=active.index(i);identity=0xe200+ordinal;previous=active[ordinal-1] if ordinal else 0xffffffff;following=active[ordinal+1] if ordinal+1<len(active) else 0xffffffff
                        struct.pack_into('<4I',owner,4+16*i,identity,serial,previous,following)
                    struct.pack_into('<4I',owner,0x20004,active[0],active[-1],2049,8191);owner[0x20014:]=bytes(0x20038-0x20014);owner[0x20021:0x20024]=bytes([0xa5])*3;struct.pack_into('<3I',owner,0x20014,highest,actor+1,actor+1)
                    snap=bytearray(owner)
                    for i in range(actor+1):
                        a=fresh(0,120,0xa5)
                        for off,v in {0x14:0xe200+i,0x18:0xe300+indices[i],0x5c:0xe400+ids[i],0x354:indices[i]|(serials[indices[i]]<<16)}.items():struct.pack_into('<I',a,64+off,v)
                        snap.extend(a+struct.pack('<I',len(spellings[i]))+spellings[i])
                    struct.pack_into('<4I',records,32+16*index,4,serials[index]&1023,0xe500+actor,0xe200+actor);snap.extend(records);result.extend(snap)
                    frames.append(dict(stream=stream,provided=provided,order=order,actor=actor,index=index,handle=handle,classname=spelling.decode('ascii'),pool_size=len(classes),events=events))
                if (stream,provided,order)==(2,1,1):result.extend(registry_wire()+struct.pack('<I',0)+snap)
    assert len(frames)==60
    return bytes(result),frames

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();check_fixture_promotion();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        for key,hkey in [('output','sha256'),('log','log_sha256')]:guards[r[key]]=r[hkey]
    for k in ('input','expected','frames'):guards[prior[k]]=prior[k+'_sha256']
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(SERVER,run/'registry-reference.local.txt',[
      ('whole registered factory initializer',0x1042dc70,0x1042dc88),('whole lazy registry getter',0x10266af0,0x10266b20),('whole registry constructor',0x10266a10,0x10266a70),
      ('whole Install wrapper',0x10266ad0,0x10266ae7),('whole copied-name insertion',0x10266a70,0x10266acf),('whole pair insertion',0x102669a0,0x10266a10),
      ('whole factory Find',0x10266700,0x10266747),('whole factory Create',0x10260cc0,0x10260cf6),('whole name comparator',0x10001950,0x10001980),('whole ASCII compare',0x10381690,0x1038170e),
      ('whole exit callback',0x10436ff0,0x10437004),('whole owned-name retirement',0x102666a0,0x102666fb),('whole tree storage retirement',0x10266630,0x10266694),
      ('exact shared tree field and rotation helper region',0x102653e0,0x10265500),('whole insertion search',0x10265500,0x102655e8),('exact rotation worker region',0x102655f0,0x102657d0),
      ('whole tree lookup',0x10265850,0x10265946),('exact tree in-order traversal helper region',0x10265950,0x10265c06),('whole tree reset',0x10265c10,0x10265cbf),
      ('whole insertion rebalancing',0x10265cc0,0x102662a6),('whole node link',0x10266470,0x102664e4),('whole node allocation and free-node reuse',0x10373230,0x1037332f),('whole16byte vector growth',0x101abdb0,0x101abe52),
      ('whole real team factory',0x1032c7a0,0x1032c7d7),('whole real PostConstructor',0x100b7ed0,0x100b7f80),('whole derived team constructor',0x1032c300,0x1032c3d9),('whole base team constructor',0x102343b0,0x1023444a),('whole registered classname pool initializer',0x1041d6d0,0x1041d6f2)])
    assert image.word(0x1043ef90)==0x1042dc70 and 0x1043c2ac<=0x1043ef90<0x1043f560
    slots={0:0x10266ad0,4:0x10260cc0,12:0x10266700};assert all(image.word(0x104e6ff8+o)==v for o,v in slots.items())
    assert image.word(0x105eec78)==0x105128ac and image.word(0x105128ac)==0x1032c7a0
    for o in (4,8,0x14,0x6c,0x70,0x158):assert image.word(0x1051291c+o)==image.word(0x10500354+o)
    # The whole Insert/Find code contains the exact declared lazy marker fields;
    # reference final-image assertions independently check their actual values.
    assert all(any(hex(address)[2:].upper() in row['instruction'] for e in evidence for row in e['instructions']) for address in (0x1066d380,0x1066d384,0x1066d388))
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    want,frames=oracle();(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n')
    p=subprocess.run(['cmd','/c',str(ROOT/'build_team_factory_registry.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        assert not re.search(r'\bwarning\b|\berror\b',(run/(arch+'-build.log')).read_text(),re.I)
        exe=run/('team_factory_registry_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [n.lower() for n in imp]==['kernel32.dll']
        if arch=='x64':assert all(n not in b.lower() for n in (b'server.dll',b'engine.dll',b'vstdlib.dll',b'tier0.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);log=run/f'{arch}-{repeat}.local.log';log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(registrations=140,lookups=283,epochs=12,factories=60,missing_warnings=1,passed=True)
            assert output.read_bytes()==want,('independent complete registry/factory/owner/classname/record/notification mismatch',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),log=str(log),log_sha256=sha(log)));print(f'PASS {arch} repeat={repeat}:140registrations,283lookups,60real-or-owned team creations',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED REGISTERED TEAM FACTORY AND REGISTRY OWNERSHIP; FULL MANAGER UNVERIFIED',source_sha256=frozen,guards=guards,builds=builds,runs=runs,
      expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),verified_spans=evidence,editor_dependencies_unchanged=543,editor_rebuilt=False,
      registrations_per_run=140,lookups_per_run=283,factories_per_run=60,epochs_per_run=12,observations_per_run=240,missing_factory_warnings_per_run=1,
      limits=[
        'Actual CRT-table registered1042DC70,real lazy registry constructor/Install/copy/tree search/link/rebalance/growth/Find/Create/destructor execute.140unique nonempty ASCII names borrow one genuine static team factory;native128->256capacity and moving retained realloc,complete32byte header/live and retired fields,all140node16byte fields,ordered reachability/parents/colors/black depths,exclusive copied names,unused capacity tail/redzones/retired poison checked. Exact original RB shape versus owned standard containers is NOT claimed.',
        'Original query spelling is passed to real1032C7A0 then full team constructors and actual100B7ED0PostConstructor/network attachment/owner registration/notifications.60positive creations across3serial streams/2record supply modes/2orders,12epochs;no fake dictionary or factory answers. One actual missing Create emits diagnostic and returns null;Find null/empty/missing checked. Host allocation/record/clock/serial services and atexit bookkeeping are declared fixture boundaries;normal server DllMain/CRT/full startup are NOT executed.',
        'Independent oracle matches complete8192slot owner/all5guarded objects/all2050records/240intermediate observations/first-spelling classname retention. Source query mutation cannot change names. Registry cleanup while5entities remain alive releases registry names/node storage without destroying borrowed factory or separate entity classname copies. Original retired dictionary cache retains freed address as opaque and is never dereferenced or invoked.',
        'All retained allocator blocks released with guards/poison;real reserved slot removal precedes acknowledged raw storage release. Actual C++ team/entity destructor,edict retirement,classname grouping/index insertion,network0.75scheduling and complete manager/defaults/rules/world remain UNVERIFIED. Global owner/notification exit callbacks are recorded but not executed;no whole application shutdown claim.',
        'Owned64 composes existing pool/base/team/network/reserved registration/notification/retirement primitives. Registry stores native-width borrowed factories and owns a separate name pool;standard map/vector internals lack custom physical redzones. Checked entity/record/state/factory/copied-name identities above4GiB and high-width interface values before wire normalization. Duplicate/null/empty/non-ASCII installs conservatively rejected before mutation;original invalid-install behavior/allocation failure/concurrency/multiple factory classes/restart remain outside domain.',
        'Whole original final image permits only checked registry/classname/owner/notification state and exact constructor vptr/lazy sentinel writes. Earlier partial runs exposed test assumptions:pool lazy marker not initialized on first name;pre-startup final snapshot also needed real pool-interface constructor write and actual registry lazy sentinel. These were authenticated from complete unchanged instructions,not fixed by forcing original state or broad ignoring. Final native/owned preflight and strict suite match. All old accepted sources/artifacts and543editor deps unchanged;no editor rebuild/original write/SFM GUI/control/dependency change/upload. Full goal incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),source_files=len(frozen),protected=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
