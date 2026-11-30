"""True-branch CreateEntityByName, pointer groups, unlink and index retirement."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from verify_team_factory_registry import registry_wire
from verify_team_entity_initialization import fresh
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
SERVER=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
PRIOR=TEST/'20261129-team-factory-registry/verify-cwptgcww/results.json'
PIN='c6aec3d11b9048a4ca6b366d23b7e17165d61aaf1e106c98e42e503e7451b9b9'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def closure():
    found={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in found:return
        found[name]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for p in ('verify_classname_index_creation.py','probe_classname_index_creation.cpp','build_classname_index_creation.cmd'):visit(ROOT/p)
    return found

def oracle():
    result=bytearray(registry_wire());history=[]
    orders=((0,2048,1,1024,17),(2048,17,1024,1,0));queries=(b'tf_team',b'TEAM_ALIAS_0',b'team_alias_138',b'TEAM_ALIAS_69',b'Tf_TeAm');removals=((2,0,4,3,1),(4,3,2,1,0))
    for stream in range(3):
        serials=[0 if stream==0 else 32767 if stream==1 else (i*17+123)&32767 for i in range(8192)]
        for provided in range(2):
            for order in range(2):
                for pattern in range(2):
                    indices=orders[order];classes={};spellings=[];ids=[];chains={};highest=0;done=0
                    records=bytearray([0xd3])*(2050*16+64)
                    for index in indices:struct.pack_into('<4I',records,32+16*index,0x7fffffff,0xaabbccdd,0x12345678,0x11223344)
                    def group_wire(retired=False):
                        groups=[] if retired else [(id,chain[0]+0xe200 if chain else 0) for id,chain in sorted(chains.items())]
                        history.append(dict(stream=stream,provided=provided,order=order,pattern=pattern,done=done,retired=retired,key_count=len(classes),groups=groups))
                        return struct.pack('<I',len(groups))+b''.join(struct.pack('<2I',*g) for g in groups)
                    def snap():
                        active=indices[:done];owner=bytearray([0xa5])*0x20038;struct.pack_into('<I',owner,0,0xe102)
                        for i,serial in enumerate(serials):
                            identity=0;previous=i if i<2049 else 0xffffffff if i==2049 else i-1;following=i if i<2049 else 0xffffffff if i==8191 else i+1
                            if i in active:
                                ordinal=active.index(i);identity=0xe200+ordinal;previous=active[ordinal-1] if ordinal else 0xffffffff;following=active[ordinal+1] if ordinal+1<len(active) else 0xffffffff
                            struct.pack_into('<4I',owner,4+16*i,identity,serial,previous,following)
                        struct.pack_into('<4I',owner,0x20004,active[0],active[-1],2049,8191);owner[0x20014:]=bytes(0x20038-0x20014);owner[0x20021:0x20024]=bytes([0xa5])*3;struct.pack_into('<3I',owner,0x20014,highest,done,done)
                        data=bytearray(owner)
                        for i in range(done):
                            a=fresh(0,120,0xa5);chain=chains[ids[i]];belongs=i in chain
                            previous=following=0
                            if belongs:
                                position=chain.index(i);previous=chain[position-1]+0xe200 if position else 0;following=chain[position+1]+0xe200 if position+1<len(chain) else 0
                            for off,v in {0x14:0xe200+i,0x18:0xe300+indices[i],0x5c:0xe400+ids[i],0x354:indices[i]|(serials[indices[i]]<<16),0x370:0xe600+ids[i] if belongs else 0xffffffff,0x374:previous,0x378:following}.items():struct.pack_into('<I',a,64+off,v)
                            data.extend(a+struct.pack('<I',len(spellings[i]))+spellings[i])
                        data.extend(records);return data
                    result.extend(group_wire());result.extend(struct.pack('<5I',1,stream,provided,order,pattern))
                    for actor,index in enumerate(indices):
                        old_size=len(classes);text=b'tf_team' if pattern else queries[actor]
                        if text.lower() not in classes:classes[text.lower()]=(len(classes)+1,text)
                        class_id,spelling=classes[text.lower()];ids.append(class_id);spellings.append(spelling);handle=index|(serials[index]<<16);old_highest=highest;highest=max(highest,index)
                        events=[(0,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,0,old_size,actor,actor,old_highest),
                          (1,actor,index,0xffffffff,0xc40000,index+1 if provided else 0,0,class_id,len(classes),actor,actor,old_highest),
                          (2,actor,index,handle,0xc40000,0,actor+1,class_id,len(classes),actor+1,actor+1,highest),
                          (3,actor,index,handle,0xc40000,0,actor+1,class_id,len(classes),actor+1,actor+1,highest)]
                        result.extend(b''.join(struct.pack('<12I',*e) for e in events));chains.setdefault(class_id,[]).insert(0,actor);done=actor+1
                        struct.pack_into('<4I',records,32+16*index,4,serials[index]&1023,0xe500+actor,0xe200+actor);result.extend(snap()+group_wire())
                    if (stream,provided,order,pattern)==(2,1,1,1):result.extend(registry_wire()+struct.pack('<I',0)+snap()+group_wire())
                    for selected in (*removals[order],removals[order][0],None):
                        if selected is not None:
                            chain=chains[ids[selected]]
                            if selected in chain:chain.remove(selected)
                        result.extend(snap()+group_wire())
                    result.extend(snap()+group_wire(True))
    assert len(history)==337
    return bytes(result),history

def verify_pointer_history(path,frames,image):
    table=[image.word(0x105f7420+4*i) for i in range(256)];assert sorted(table)==list(range(256))
    def hash_pointer(p):
        low,b1,b2,high=p&255,(p>>8)&255,(p>>16)&255,p>>24
        x=high^table[b1];y=b2^table[x];z=table[y]^b1;value=table[z]
        return (value<<8)|table[low^value]
    data=Path(path).read_bytes();at=0;last_case=None;keys={};collisions=0;max_bucket=0
    def take(n):
        nonlocal at
        assert at+n<=len(data);part=data[at:at+n];at+=n;return part
    for ordinal,f in enumerate(frames):
        frame,phase,done,count=struct.unpack('<4I',take(16));assert (frame,phase,done,count)==(ordinal,2 if f['retired'] else 1,f['done'],f['key_count'])
        case=tuple(f[k] for k in ('stream','provided','order','pattern'))
        if case!=last_case:keys={};last_case=case
        for expected_id in range(1,count+1):
            id,p=struct.unpack('<2I',take(8));assert id==expected_id and p and (id not in keys or keys[id]==p)
            assert p not in [v for k,v in keys.items() if k!=id];keys[id]=p
        retired=f['retired'];assert struct.unpack('<7I',take(28))==((0,0,0,0,0,0x10000,511) if retired else (0xe701,512,0,512,0xe701,0x10000,511))
        if retired:continue
        group_heads=dict(f['groups']);expected={}
        for id,p in sorted(keys.items()):expected.setdefault(hash_pointer(p)&511,[]).append((p,group_heads[id]))
        for bucket in range(512):
            rows=expected.get(bucket,[]);capacity=4 if rows else 0
            while capacity<len(rows):capacity*=2
            pointer=0xe800+bucket if rows else 0
            assert struct.unpack('<5I',take(20))==(pointer,capacity,0,len(rows),pointer),('bucket fields',ordinal,bucket)
            assert take(capacity*8)==b''.join(struct.pack('<2I',*row) for row in rows)+bytes([0xa5])*(capacity*8-len(rows)*8),('exact pointer key/head/untouched tail',ordinal,bucket)
            max_bucket=max(max_bucket,len(rows));collisions+=int(len(rows)>1)
    assert at==len(data)
    return dict(frames=len(frames),bytes=len(data),sha256=sha(path),pointer_table_sha256=hashlib.sha256(b''.join(struct.pack('<I',v) for v in table)).hexdigest(),observed_collision_frames=collisions,max_distinct_keys_in_bucket=max_bucket)

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        for k,hk in [('output','sha256'),('log','log_sha256')]:guards[r[k]]=r[hk]
    for k in ('expected','frames'):guards[prior[k]]=prior[k+'_sha256']
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(SERVER,run/'index-reference.local.txt',[
      ('whole registered index initializer',0x1041ad40,0x1041ad70),('whole index constructor',0x10111540,0x10111618),('whole bucket-vector initialization',0x1022f1c0,0x1022f263),
      ('whole pointer hash',0x10389bc0,0x10389c0d),('whole pointer-key lookup',0x10110260,0x101102d3),('whole group append',0x1019e080,0x1019e0e9),('whole8byte bucket growth',0x103dbe00,0x103dbe92),
      ('whole outer CreateEntityByName',0x1016fe60,0x1016feda),('whole positive indexing and notification',0x101113a0,0x1011147c),('whole unlink and notification',0x10110430,0x101104e2),
      ('whole index bucket clear',0x102b5980,0x102b59d9),('whole registered index destructor',0x10432f00,0x10432f14),('whole top-vector reset and bucket retirement',0x1019d510,0x1019d5a4),('whole top-vector storage retirement',0x1019d7e0,0x1019d83f)])
    assert image.word(0x1043cd10)==0x1041ad40 and 0x1043c2ac<=0x1043cd10<0x1043f560
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    want,frames=oracle();(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n')
    build=subprocess.run(['cmd','/c',str(ROOT/'build_classname_index_creation.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        assert not re.search(r'\bwarning\b|\berror\b',(run/(arch+'-build.log')).read_text(),re.I)
        exe=run/('classname_index_creation_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [n.lower() for n in imp]==['kernel32.dll']
        if arch=='x64':assert all(n not in b.lower() for n in (b'server.dll',b'engine.dll',b'tier0.dll',b'vstdlib.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            output=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(SERVER) if arch=='x86' else '-',str(output)],capture_output=True,text=True,timeout=120);log=run/f'{arch}-{repeat}.local.log';log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(registrations=140,lookups=283,epochs=24,factories=120,missing_warnings=1,passed=True)
            assert output.read_bytes()==want,('independent complete indexed creation/unlink state',arch,repeat)
            record=dict(architecture=arch,repeat=repeat,output=str(output),sha256=sha(output),log=str(log),log_sha256=sha(log))
            if arch=='x86':
                pointer_file=Path(str(output)+'.index.local.bin');record.update(pointer_output=str(pointer_file),pointer_evidence=verify_pointer_history(pointer_file,frames,image))
            runs.append(record);print(f'PASS {arch} repeat={repeat}:120indexed creations,337state snapshots',flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED TRUE-BRANCH ENTITY CREATION, CLASSNAME INDEX AND UNLINK; FULL MANAGER UNVERIFIED',source_sha256=frozen,guards=guards,builds=builds,runs=runs,
      expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),verified_spans=evidence,
      editor_dependencies_unchanged=543,editor_rebuilt=False,epochs_per_run=24,factories_per_run=120,intermediate_factory_observations_per_run=480,index_snapshots_per_run=337,
      limits=[
        'Actual registered initializer1041AD40/constructor10111540,512buckets,real pointer hash10389BC0,exact-pointer key lookup10110260,real append1019E080,whole outer1016FE60(true),real index101113A0 and unlink10110430,registered index destructor execute. No false-branch bypass or injected membership/create result.',
        'Hash INPUT is the interned name POINTER,not string contents. Native allocation-dependent bucket/slot handles checked against actual header/buckets/key/links;independent Python reads original table privately and predicts every28byte header/all512bucket20byte controls/capacity/all8byte rows/untouched tails for337snapshots per reference run from recorded real pointer values. No original table/code arrays copied into owned code. Observed collisions only as recorded;dense collision/growth beyond4distinct keys per bucket unverified.',
        'Independent semantic oracle matches337logical states,all8192owner slots,all2050records,guarded5team arenas,480intermediate factory observations,exact grouping/previous-next links and empty groups retained after unlink. Mixed aliases/repeated identical classname,3serial input streams,explicit-record-index and allocate-any-index requests,2entity index orders,2removal orders cover head/middle/tail,repeated and null unlink. Factory registry cleanup leaves active index/classname state intact.',
        'Owned index borrows native-width stable classname/entity bindings and uses pointer-equality map plus logical group ordinals. Original process-local bucket IDs are deliberately normalized only in private comparison wire,not serialized or claimed as owned64ABI. Pointer hash layout differs legitimately with address width/allocation;state/entity/record/factory/key/links checked before normalization. Index requires empty entity-list listeners;positive listener dispatch/registration not proven.',
        'Index destroyed only AFTER unlinking every entity and BEFORE retiring classname pool. It frees tracking arrays,not keys/entities. Actual reserved slot removal then declared raw storage release;actual C++ entity/team destructor,engine edict retirement,renaming/reindexing/arbitrary invalid references/allocation failure/concurrency remain unverified. Owned active-clear and duplicate-add refusal preserve group/binding identities;original invalid cases not executed.',
        'Real unchanged factory/constructor/owner/pool/notification components reused. Explicit retained storage/record/clock/serial services and atexit bookkeeping remain fixture boundaries. Whole original final image permits checked index/header and previously authenticated owners/registry/pool/notification/lazy state;all reference code RX/intact,allocations balanced/redzones/retired poison. Standard owned container internals lack custom redzones. No server DllMain/CRT/game-world/editor startup claim.',
        'Fresh strict builds twice per architecture,zero warnings. All prior accepted sources/artifacts and543editor dependencies unchanged,no editor rebuild/original write/SFM GUI/control/dependency install/publication. Network0.75scheduling/full manager/rules/world/editor integration remain incomplete. Full goal remains active.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),source_files=len(frozen),protected=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
