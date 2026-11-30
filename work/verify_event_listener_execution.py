"""Execute genuine listener add/remove with genuine schemas and debug parents."""
import argparse,copy,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_engine_keyvalues_buffer import cases as parser_cases,block,node,render,string,verify_states
from verify_event_schema_registration import wire,typed
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-listener-registration/verify-debug-orlfjk_i/results.json'
PIN='a1371316e948d17e53f314fe6fd0d2378ec4060626a8ca00234e2566982e99e5'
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
    for n in ('verify_event_listener_execution.py','probe_event_listener_execution.cpp','build_event_listener_execution.cmd'):visit(ROOT/n)
    return out

def fixtures():
    initial=next(v for v in parser_cases() if v['name']=='installed-modevents');names=[s['key'] for s in initial['roots'][0]['children']];assert len(names)>5
    actions=[]
    def add(listener,name,server=1,null=False):actions.append(dict(kind=1,listener=listener,server=server,nullName=int(null),text=name))
    def remove(listener):actions.append(dict(kind=2,listener=listener,server=0,nullName=0,text=''))
    actions.append(dict(kind=0,listener=0,server=0,nullName=0,text=''))
    add(1,names[0]);add(1,names[0].upper(),0);add(1,names[1],0);add(2,names[0],0);add(2,names[2],1)
    add(1,'owned_missing_event');add(1,'');add(1,'ignored',null=True);add(0,names[0]);remove(24);remove(0)
    for i in range(3,20):add(i,names[0],i%2)
    for i in range(1,20):add(i,names[3],(i+1)%2)
    remove(1);remove(10);remove(19);remove(10);add(10,names[1],1);add(1,names[0],0);add(19,names[3],0)
    reload=block('Reload',block(names[0],node('local','1',2,1),node('reliable','0',2,0),node('kept','string')))
    actions.append(dict(kind=3,listener=0,server=0,nullName=0,text=render(reload),roots=[reload]))
    add(1,names[0],1);remove(2);remove(3);remove(9);add(20,names[4],0);add(21,names[4],1)
    # Last reset intentionally leaves many active wrappers to exercise real reset
    # ownership,not just an already-empty destructor.
    actions.append(dict(kind=4,listener=0,server=0,nullName=0,text=''))
    loads=[initial,dict(name='reload-active',source=render(reload),roots=[reload],error=0)]
    return initial,actions,loads

class Slots:
    def __init__(self):self.data=[];self.count=0
    def append(self,value):
        if self.count==len(self.data):self.data.extend([0xffffffff]*(8 if not self.data else len(self.data)))
        self.data[self.count]=value;self.count+=1
    def remove(self,value):
        active=self.data[:self.count]
        if value not in active:return
        i=active.index(value)
        self.data[i:self.count-1]=self.data[i+1:self.count];self.count-=1
    def wire(self):return struct.pack('<II',len(self.data),self.count)+b''.join(struct.pack('<I',v) for v in self.data)

def oracle(initial,actions):
    descriptors=[];lookup={};members=[];global_slots=Slots();wrappers=[];active={};workers=removals=0
    labels=['local','string','float','long','short','byte','bool','uint64']
    # Installed declarations are authored strings,not runtime parser answers.
    for s in initial['roots'][0]['children']:
        key=s['key'];assert key.lower() not in lookup;lookup[key.lower()]=len(descriptors);fields=[];local=False;reliable=True
        for f in s['children']:
            assert f['kind']==1 and f['value'] in labels
            if f['key']=='local':local=False
            elif f['key']=='reliable':reliable=False
            else:fields.append(typed(f['key'],labels.index(f['value'])))
        descriptors.append(dict(name=key,local=local,reliable=reliable,fields=block('descriptor',*fields)));members.append(Slots())
    output=struct.pack('<I',len(actions));frames=[]
    for step,op in enumerate(actions):
        result=0;warnings=[];allocations=0
        if op['kind']==1:
            name=op['text'];index=lookup.get(name.lower())
            if op['nullName']:result=-1
            elif not name or index is None:result=-1;warnings=[name]
            else:
                workers+=1;listener=op['listener']
                if listener==0:result=-1
                else:
                    if listener not in active:
                        wrappers.append(dict(listener=listener,mode=0 if op['server'] else 1,alive=True));active[listener]=len(wrappers);allocations+=1+int(global_slots.count==len(global_slots.data));global_slots.append(len(wrappers))
                    wrapper=active[listener];slots=members[index]
                    if wrapper not in slots.data[:slots.count]:allocations+=int(slots.count==len(slots.data));slots.append(wrapper)
                    result=index
        elif op['kind']==2:
            removals+=1;listener=op['listener']
            if listener in active:
                wrapper=active.pop(listener)
                for slots in members:slots.remove(wrapper)
                global_slots.remove(wrapper);wrappers[wrapper-1]['alive']=False
        elif op['kind']==3:
            allocations=0xffffffff
            index=lookup[op['roots'][0]['children'][0]['key'].lower()]
            descriptors[index].update(local=True,reliable=False,fields=block('descriptor',typed('kept',1)))
        elif op['kind']==4:
            assert active
            for w in wrappers:w['alive']=False
            active.clear();global_slots=Slots();members=[];descriptors=[]
        data=struct.pack('<IIiII',step,op['kind'],result,allocations,len(warnings))+b''.join(string(w) for w in warnings)+global_slots.wire()+struct.pack('<I',len(descriptors))
        for d,slots in zip(descriptors,members):data+=string(d['name'])+struct.pack('<II',d['local'],d['reliable'])+wire(d['fields'])+slots.wire()
        data+=struct.pack('<I',len(wrappers))
        for w in wrappers:data+=struct.pack('<III',w['listener'],w['mode'],w['alive'])
        frames.append(dict(step=step,operation=op['kind'],result=result,wrappers=len(wrappers),live_wrappers=sum(v['alive'] for v in wrappers),global_capacity=len(global_slots.data),wrapper_vector_allocations=allocations))
        output+=data
    assert frames[1]['result']==0 and frames[2]['result']==0 and frames[-1]['live_wrappers']==0
    assert any(v['global_capacity']==32 for v in frames)
    return output,dict(operations=len(actions),wrappers=len(wrappers),worker_entries=workers,recursive_entries=workers,remove_entries=removals),frames

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:guards[r['output']]=r['sha256']
    guards[prior['expected']]=prior['expected_sha256']
    for n in ('tier0.dll','vstdlib.dll'):guards[str(GAME/'bin'/n)]=sha(GAME/'bin'/n)
    assert all(sha(p)==h for p,h in guards.items())
    im,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'reference.local.txt',[
        ('whole actual add-by-name',0x10174ed0,0x10174f8a),('whole actual worker',0x10174380,0x10174563),('whole actual remove',0x10173ee0,0x10174037),
        ('whole pointer vector growth',0x100f7330,0x100f73c0),('whole wrapper registry cleanup',0x10172ea0,0x10172f04),('whole manager reset',0x10175030,0x10175180),
        ('whole schema registration during active memberships',0x10175180,0x101753b8)])
    assert im.word(0x103555ac+12)==0x10174ed0 and im.word(0x103555ac+20)==0x10173ee0
    missing=im.string(0x103554e0);assert '%s' in missing
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    initial,actions,loads=fixtures();want,stats,frames=oracle(initial,actions);inp=run/'input.bin';data=string(initial['source'])+struct.pack('<I',len(actions))
    for op in actions:data+=struct.pack('<4I',op['kind'],op['listener'],op['server'],op['nullName'])+string(op['text'])
    inp.write_bytes(data);(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n')
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll'):
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==guards[str(GAME/'bin'/n)]
    p=subprocess.run(['cmd','/c',str(ROOT/'build_event_listener_execution.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('event_listener_execution_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;modules=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in modules]==['kernel32.dll'],modules
        if arch=='x64':assert b'tier0.dll' not in b.lower() and b'vstdlib.dll' not in b.lower()
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=modules)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(operations=stats['operations'],wrappers=stats['wrappers'],passed=True);actual=dest.read_bytes();assert actual==want,('independent memberships/wrappers/tails/raw results',arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),loads);obs=Path(str(dest)+'.observations');assert struct.unpack('<3I',obs.read_bytes())==(stats['worker_entries'],stats['recursive_entries'],stats['remove_entries']);row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(obs),observation_sha256=sha(obs))
            runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED GENUINE LISTENER REGISTRATION REMOVAL GROWTH AND RESET',source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,reference_provider_copies=copies,statistics=stats,initial_descriptors=len(initial['roots'][0]['children']),input=str(inp),input_sha256=sha(inp),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Genuine manager,real pending debug variables,CRT,symbols,quote conversion and raw installed-schema parsing precede actual virtual add-by-name/worker/removal. Actual pointer growth and wrapper/membership allocation,duplicates,stable-shift removal,re-add fresh identity,active schema reload and reset with live wrappers execute. Only explicit allocator/atexit/observing void diagnostics are supplied;no invented subscription successes or desired dictionary/membership insertion.',
        'Raw successful return is actual descriptor dictionary ID,including valid0;missing/empty/null-name or null listener returnsFFFFFFFF. Independently predicted complete logical schema/membership/wrapper history and all vector capacity slots including uninitialized/stale retired identities match across architectures/repeats. Existing first wrapper mode persists across later mixed server requests;duplicate pair creates no wrapper/vector allocation;per-operation retained allocator counts independently predicted. Entire borrowed listener object representations including vptr/padding remain byte-unchanged with physical guards and are not destroyed by removal.',
        'All168reference manager bytes,52descriptor fields/padding,original tree invariants/names/schema ownership,pointer-vector five-word controls/capacity/native4byte tails,full8byte wrappers,exclusive reachable allocations,redzones/retired poison and reset retained dictionary free-list checked. Typed64 composes existing schema policy and shared native-width growth;guarded manager/wrapper/vector addresses above4GiB. Its standard containers lack custom internal redzones;logical compatibility,not original64ABI.',
        'Hardware observers resume actual worker outer-depth1/inner-depth2 lock entries and remove unlocked entries;real OS identity/atomic fast path executes,unexpected contention fails. Actual constructed debug0 parents remain live through calls,not fake zero pointers. Full engine/provider executable bytes intact,whole final engine image permits only authenticated CRT/parser/quote/sentinel/checked manager and debug state. Parser token/context history independently predicted.',
        'No event dispatch/callback ABI invoked,enabled-debug logging,setters/full console registration,post-reset dictionary slot reuse,allocation failures/concurrency or whole public file loader/rules/world/editor startup. Manager changed flag starts1 from actual reset;no unobserved0->1 claim. The two debug controls are genuine pending/default0 domain. Both executables import KERNEL32 only;owned takes no original runtime paths/provider names.543editor dependencies unchanged,no editor rebuild/original writes,SFM/GUI/control or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
