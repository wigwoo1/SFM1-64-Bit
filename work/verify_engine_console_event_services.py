"""Genuine registered console controls composed with real event files/listeners."""
import argparse,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_engine_keyvalues_buffer import cases as parser_cases,string,verify_states,block
from verify_event_listener_execution import Slots
from verify_event_schema_int32 import wire,typed
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-file-loading/verify-54p06j4z/results.json'
PIN='a1c170ef78e7e5224cba8f31bab1bb8b57b82f7daced3ad7b1e2390bf319514f'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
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
    for n in ('verify_engine_console_event_services.py','probe_engine_console_event_services.cpp','build_engine_console_event_services.cmd'):visit(ROOT/n)
    return out

def fixture():
    initial=next(r for r in parser_cases() if r['name']=='installed-modevents');initial=dict(initial,source=(GAME/'tf/resource/modevents.res').read_bytes().decode('ascii'))
    return initial

def oracle(initial):
    types=['local','string','float','long','short','byte','bool','uint64'];schemas=[]
    for s in initial['roots'][0]['children']:
        fields=[];local=False;reliable=True
        for f in s['children']:
            assert f['kind']==1 and f['value'] in types
            if f['key']=='local':local=False
            elif f['key']=='reliable':reliable=False
            else:fields.append(typed(f['key'],types.index(f['value'])))
        schemas.append(dict(name=s['key'],local=local,reliable=reliable,fields=block('descriptor',*fields)))
    assert len(schemas)==80
    globalSlots=Slots();members=[Slots() for _ in schemas];wrappers=[];phases=[0,0];wanted=struct.pack('<I',17);frames=[]
    for step in range(17):
        if step==1:phases[0]=1
        if step==2:phases[1]=1
        if step==15:phases[1]=2
        if step==16:phases[0]=2
        active=3<=step<=12;hadRegistration=step>=3;pending=1 if step==1 else 2 if step==2 else 0
        ids=[1,2,3] if active else [3]
        data=struct.pack('<6I',active,1 if active else 0xffffffff,int(hadRegistration),2 if hadRegistration else 1,pending,len(ids))+b''.join(struct.pack('<I',i) for i in ids)
        for i,phase in enumerate(phases):
            a=bytearray(88)
            if phase:
                nextID=(2 if i==0 else 3) if active else (1 if i and step<3 else 0)
                for at,value in {0:phase,4:nextID,8:int(active),12:0xe101+i,16:0xe201+i,24:0xe301,28:i+1,32:0xe401,36:0xe501+i if phase==1 else 0,40:2}.items():struct.pack_into('<I',a,at,value)
            data+=a
        for base,var in ([(1,1),(1,1),(2,2),(0,0),(3,0),(3,0)] if active else [(0,0)]*4+[(3,0),(3,0)]):data+=struct.pack('<II',base,var)
        result=1 if step in (3,4) else 80 if step==5 else 1 if step==8 else 0
        data+=struct.pack('<Ii',step,result)
        if step==6:wrappers.append([1,0,True]);globalSlots.append(1);members[0].append(1)
        if step==8:members[1].append(1)
        if step==9:wrappers.append([2,1,True]);globalSlots.append(2);members[0].append(2)
        if step in (10,11):
            ident=step-9;globalSlots.remove(ident)
            for m in members:m.remove(ident)
            wrappers[ident-1][2]=False
        if 5<=step<12:
            data+=globalSlots.wire()+struct.pack('<I',80)
            for s,slots in zip(schemas,members):data+=string(s['name'])+struct.pack('<II',s['local'],s['reliable'])+wire(s['fields'])+slots.wire()
        else:data+=struct.pack('<3I',0,0,0)
        data+=struct.pack('<I',len(wrappers))+b''.join(struct.pack('<3I',*w) for w in wrappers)
        wanted+=data;frames.append(dict(step=step,result=result,registered=active,module_id=1 if active else 0xffffffff,access_selected=hadRegistration,pending=pending,list=ids,phases=list(phases),descriptors=80 if 5<=step<12 else 0,wrappers=len(wrappers),live_wrappers=sum(w[2] for w in wrappers)))
    return wanted,frames

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        guards[r['output']]=r['sha256'];guards.update(r['disposable_files'])
        for k,h in [('state_output','state_sha256'),('observation_output','observation_sha256')]:
            if k in r:guards[r[k]]=r[h]
    for k in ('input','expected','frames'):guards[prior[k]]=prior[k+'_sha256']
    guards.update(prior['reference_provider_copies']);assert all(sha(p)==h for p,h in guards.items())
    engine,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'engine-reference.local.txt',[
        ('whole real module register',0x1024e470,0x1024e51c),('whole real module unregister',0x1024e520,0x1024e569),('whole actual engine Init wrapper',0x101ce440,0x101ce45b),('whole actual engine Shutdown wrapper',0x101ce460,0x101ce46f),('whole real fallback accessor',0x1024f340,0x1024f35a),('whole real node Init',0x1024e980,0x1024e993),('whole actual ConVar flags dispatch',0x1024e950,0x1024e960)])
    assert engine.string(engine.word(0x1040e8f0))=='VEngineCvar007' and engine.word(0x1040e8f4)==0x1069414c and engine.word(0x10412450)==0x103b6de8 and engine.word(0x103b6de8)==0x1024f340
    provider,pevidence=verify_installed_ranges(GAME/'bin/vstdlib.dll',run/'provider-reference.local.txt',[
        ('whole normally registered provider initializer',0x100227a0,0x100227b6),('whole interface registration initializer',0x100227c0,0x100227d5),('whole factory object getter',0x10001bd0,0x10001bd6),('whole provider constructor',0x10007410,0x100074db),('whole provider Connect',0x10001bf0,0x10001c30),('whole provider Disconnect',0x10001c30,0x10001c44),('whole provider own module registration',0x10010b70,0x10010c1c),('whole provider own module unregistration',0x10010c20,0x10010c69),('whole next module allocation',0x10001cc0,0x10001cca),('whole actual register command/base',0x100063f0,0x1000664f),('whole actual unregister module',0x10006e80,0x10006fb0),('whole actual name lookup',0x10003590,0x10003635),('whole variable lookup',0x10001cd0,0x10001d03),('whole split control finalize',0x100071b0,0x1000737b),('whole split module remove',0x100074e0,0x1000775f),('whole queued setter processing',0x10006d10,0x10006e1b)])
    methods={0:0x1bf0,1:0x1c30,8:0x1cc0,9:0x63f0,11:0x6e80,13:0x3590,15:0x1cd0,31:0x71b0,32:0x74e0,40:0x6d10}
    assert all(provider.word(0x10023754+i*4)==0x10000000+off for i,off in methods.items()) and provider.string(0x10023384)=='VEngineCvar007'
    # Existing startup helper is reused only after normalizing full engine/studio
    # protocol globals and external call identity. Runtime comparison supplies
    # additional evidence of this checked concrete engine registration sequence.
    shader_path=GAME/'bin/shaderapidx9.dll';guards[str(shader_path)]=sha(shader_path)
    shader,shader_evidence=verify_installed_ranges(shader_path,run/'shared-protocol-reference.local.txt',[
        ('whole existing studio registration protocol',0x100d6070,0x100d611c),('whole existing studio shutdown protocol',0x100d6120,0x100d6169)])
    mapping=[(0x1069414c,0x101908e4),(0x106a763c,0x1019fcf4),(0x106a7638,0x1019fcf0),(0x104123d8,0x1017b7f0),(0x106a7634,0x1019fcec),(0x10412450,0x1017b868),(0x106a7630,0x1019fce8)]
    shared_protocol=[]
    for ea,sa,size in [(0x1024e470,0x100d6070,172),(0x1024e520,0x100d6120,73)]:
        x=engine.b[engine.offset(ea):engine.offset(ea)+size];y=shader.b[shader.offset(sa):shader.offset(sa)+size];counts=[]
        for i,(eg,sg) in enumerate(mapping):
            old=struct.pack('<I',eg);other=struct.pack('<I',sg);assert x.count(old)==y.count(other);counts.append(x.count(old));token=struct.pack('<I',0xf1000000+i);x=x.replace(old,token);y=y.replace(other,token)
        assert x==y
        shared_protocol.append(dict(engine=hex(ea),studio=hex(sa),whole_bytes=size,normalized_global_counts=counts,identical_after_only_named_global_normalization=True))
    assert engine.word(0x104123d8)==0xffffffff
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    initial=fixture();want,frames=oracle(initial);names=[s['key'] for s in initial['roots'][0]['children']];data=string('installed.events')+string(initial['source'])+string(names[0])+string(names[1]);inp=run/'input.bin';inp.write_bytes(data);(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n');disk=run/'files';disk.mkdir();(disk/'installed.events').write_bytes(initial['source'].encode('ascii'));fixtureHash=sha(disk/'installed.events');assert fixtureHash==sha(GAME/'tf/resource/modevents.res')
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==sha(GAME/'bin'/n)
    p=subprocess.run(['cmd','/c',str(ROOT/'build_engine_console_event_services.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('engine_console_event_services_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in imp]==['kernel32.dll'],imp
        if arch=='x64':assert all(n.encode() not in b.lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest),str(disk)],cwd=run,capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(snapshots=17,passed=True);actual=dest.read_bytes();assert actual==want,('independent console/registry/membership lifetimes',arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),[initial]);obs=Path(str(dest)+'.observations');values=struct.unpack('<15I',obs.read_bytes());assert values[:9]==(1,2,2,2,1,1,4,4,2),values
                size,aligned,alignment,cap,read,phase=values[9:];assert size==read==len(initial['source'].encode()) and phase==7 and aligned in (0,1)
                if aligned:assert alignment and alignment&(alignment-1)==0
                assert cap==((size+2+alignment-1)&~(alignment-1) if aligned else size+2)
                row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(obs),observation_sha256=sha(obs))
            assert sha(disk/'installed.events')==fixtureHash;runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED GENUINE PUBLIC CONSOLE REGISTRATION COMPOSED WITH REAL EVENT FILE AND LISTENER LIFETIMES',source_sha256=frozen,guards=guards,verified_spans=evidence,provider_verified_spans=pevidence,shared_protocol_verified_spans=shader_evidence,shared_protocol_equivalence=shared_protocol,builds=builds,runs=runs,reference_provider_copies=copies,input=str(inp),input_sha256=sha(inp),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),fixture=str(disk/'installed.events'),fixture_sha256=fixtureHash,snapshots_per_run=17,descriptors=80,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
      'Normally loaded private provider actual Connect registers its own find command/module0. Actual engine app-system Init/Shutdown wrappers and full module registration/unregistration execute through real provider and genuine default access object;module1 allocated,real pending node flag/Init/access/provider methods executed,not fake success callbacks. Four registration observations yield1module/2node Init/2access/2provider calls;real split removal and bulk removal1each. Repeat Init/Shutdown do not repeat these effects.',
      'The106A7634 global is an access-object POINTER,not a boolean registration flag. Actual boolean is106A763C,module flags106A7638,handle104123D8. Pending constructor receipts proved zero access/unregistered state but their flag label was imprecise. No force flag writes or fake parent bypass. Full88byte objects,own unchanged default strings/self-parents,registered bits and exact common-node links are checked through public registration/removal/destruction.',
      'Seventeen independent snapshots cover module handle/access/pending/provider list and real case-insensitive base/variable/missing/command name lookups alongside installed80event definitions,actual real-file read,positive/duplicate/multi-event/multi-listener registration and removal,manager cleanup before console shutdown and string cleanup before CRT/providers. Complete native manager/descriptors/dictionary/filename arena/vector fields/capacity/tails/ownership,borrowed listener bytes/redzones/retired poison and read-only resource hash checked. Original provider find command checked36byte prefix stays unchanged;provider list returns to only find then real Disconnect unregisters own module.',
      'Whole final engine image allows only exact checked CRT/parser/quote/sentinels/manager/debug and genuine access-object selection. Engine/three provider code sections intact. Hardware observers resume real I/O and listener locks with4outer/4recursive/2removal entries;actual read bytes/size/alignment/capacity/handle close and buffer free verified. Parser history independently predicted. Provider filesystem/registry internal heaps are separate and are not claimed to have custom redzones/full allocator accounting.',
      'Complete engine172byte registration/73byte unregistration are identical to existing studio protocols after normalizing only seven named global addresses. Owned64 composes existing startup/shutdown protocol,event value owner,file/schema and listener components with a bounded typed common-node registry. Checked owned64 manager/console/payload/parent/listener/wrapper/storage addresses are above4GiB;physical guards cover event payload block/listeners/retained wrapper and vector allocations;standard containers/string/console nodes lack custom internal redzones and no original64binary ABI claim. Engine flags0,unique nonempty names,max split slots1,no queued setters;split/queue operations are trivial only in this checked domain. Aliases,duplicate console names,arbitrary commands/values/setters/callbacks/enabled logging,other module populations/IDs/concurrency/allocation failures,full connection interface table,event dispatch/full rules/world/editor startup remain incomplete. No original DLL/process dependency in owned runtime.',
      'All prior accepted sources unchanged;543editor dependencies unchanged,no editor rebuild/build-package change,original writes,SFM/GUI/control,dependencies installed or GitHub publication. Full application remains PARTIALLY VERIFIED.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
