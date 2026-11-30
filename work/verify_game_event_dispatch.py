"""Genuine event create/set/deliver/free after real registered event-file loading."""
import argparse,hashlib,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from verify_engine_console_event_services import fixture,Slots,wire,typed,block,string,verify_states
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIORS=[(TEST/'20261129-team-manager-defaults/verify-xu82g0i7/results.json','beb48e6d9b853f60fa7639e6e5f3f3d60240ad469036dd0882698e19bb7f9428'),(TEST/'20261129-engine-console-registration/verify-2i8cd0o4/results.json','b76ff2a3a768eb89477e47a1a678e759f6dc0b0adc54a3a43470ee7a0974c89c')]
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
 for n in ('verify_game_event_dispatch.py','probe_game_event_dispatch.cpp','build_game_event_dispatch.cmd'):visit(ROOT/n)
 return out

def oracle(initial):
    firstIndex=[x['key'] for x in initial['roots'][0]['children']].index('teamplay_map_time_remaining')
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
        result=1 if step in (3,4) else 80 if step==5 else 1 if step==8 else firstIndex if step in (6,7,9) else 0
        data+=struct.pack('<Ii',step,result)
        if step==6:wrappers.append([1,0,True]);globalSlots.append(1);members[firstIndex].append(1)
        if step==8:members[1].append(1)
        if step==9:wrappers.append([2,1,True]);globalSlots.append(2);members[firstIndex].append(2)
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

def event_oracle():
 name='teamplay_map_time_remaining';out=struct.pack('<7I',16,0,0,0,0,0,1)+wire(block('intro_finish',typed('splitscreenplayer',0)));frames=[]
 for i in range(16):
  split=(-1,0,1,32767)[i//4];value=(0,-1,-2147483648,2147483647)[i%4];listener=1 if i%2==0 else 2
  payload=block(name,typed('splitscreenplayer',split&0xffffffff),typed('seconds',value&0xffffffff))
  out+=struct.pack('<I',i)+wire(payload)+struct.pack('<3I',1,1,listener)+string(name)+struct.pack('<ii',value,split)
  frames.append(dict(operation=i,split=split,seconds=value,listener=listener,client_only=bool(i%2),dont_broadcast=i%4==2))
 return out,frames

def capture_prior(guards,p,pin):
 assert sha(p)==pin;v=json.loads(p.read_text());guards.update(v['guards']);guards[str(p)]=pin
 for n,h in v['source_sha256'].items():guards[str(ROOT/n)]=h
 for b in v.get('builds',{}).values():guards[b['executable']]=b['sha256']
 for row in v.get('runs',[]):
  for k,h in [('output','sha256'),('log','log_sha256'),('state_output','state_sha256'),('observation_output','observation_sha256')]:
   if k in row:guards[row[k]]=row[h]
  if 'pointer_output' in row:guards[row['pointer_output']]=row['pointer_evidence']['sha256']
 for k in ('input','expected','frames','fixture'):
  if k in v:guards[v[k]]=v[k+'_sha256']
 guards.update(v.get('reference_provider_copies',{}))

def main(directory):
 assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
 frozen=closure();guards={}
 for p,pin in PRIORS:capture_prior(guards,p,pin)
 assert all(sha(p)==h for p,h in guards.items())
 im,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'event-reference.local.txt',[
 ('whole create-event',0x10174cc0,0x10174daa),('whole descriptor lookup',0x10174620,0x101746d2),('whole event constructor',0x10172b50,0x10172ba4),('whole event deleting destructor',0x10172bb0,0x10172be0),
 ('whole event integer setter',0x10172a00,0x10172a0c),('whole event integer getter',0x10172980,0x1017298c),('whole event bool getter distinguished',0x10172960,0x1017297e),('whole event name getter',0x10172a70,0x10172a78),
 ('whole server FireEvent',0x10174310,0x10174351),('whole client FireEvent',0x10174360,0x10174374),('whole dispatcher',0x101731c0,0x10173415),('whole free-event',0x10172d90,0x10172df9),
 ('whole real split-screen TLS initializer',0x10307560,0x1030757e),('whole real split-screen getter',0x10083550,0x100835a7),('whole real TLS cleanup',0x10314d90,0x10314d9b),
 ('whole initialized disabled sink',0x1030d560,0x1030d59a),('whole sink enabled check',0x1025ca20,0x1025ca4d),('whole sink event processing',0x10175970,0x10175a75),('whole sink cleanup',0x103175c0,0x103175c1),
 ('whole actual game-directory lookup',0x10152110,0x101521d0),('whole display control initializer',0x1030d4d0,0x1030d4f5),('whole three-argument control constructor',0x1024fc70,0x1024fcd7),('whole display control cleanup',0x10317520,0x1031752a),('whole actual control destructor',0x1024f880,0x1024f8b7)])
 tier,te=verify_installed_ranges(GAME/'bin/tier0.dll',run/'tls-provider-reference.local.txt',[
 ('whole actual TLS constructor',0x10010340,0x10010361),('whole actual TLS destructor',0x10010370,0x10010389),('whole actual TLS get',0x10010390,0x100103a2),('whole actual TLS set',0x100103b0,0x100103c9)])
 provider,ve=verify_installed_ranges(GAME/'bin/vstdlib.dll',run/'control-provider-reference.local.txt',[('whole actual single control removal',0x100060e0,0x100061ef)])
 assert provider.word(0x10023754+40)==0x100060e0
 assert im.word(0x103555ac+0x18)==0x10174cc0 and im.word(0x103555ac+0x1c)==0x10174310 and im.word(0x103555ac+0x20)==0x10174360 and im.word(0x103555ac+0x28)==0x10172d90
 assert im.word(0x1035505c+0x18)==0x10172960 and im.word(0x1035505c+0x1c)==0x10172980 and im.word(0x1035505c+0x30)==0x10172a00
 assert im.string(0x103550c4)=='splitscreenplayer' and im.string(0x103556a8)=='display_game_events' and im.string(0x10330444)=='hl2'
 imports=[imported_service(im,a) for a in (0x1031a670,0x1031a674,0x1031a678,0x1031a67c,0x1031a4d0)]
 assert all(x['module'].lower()=='tier0.dll' for x in imports) and imports[-1]['symbol']=='CommandLine'
 assert [imported_service(tier,a)['symbol'] for a in (0x1002f13c,0x1002f140,0x1002f144,0x1002f148)]==['TlsAlloc','TlsFree','TlsGetValue','TlsSetValue']
 deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
 initial=fixture();want,frames=oracle(initial);events,ef=event_oracle();inp=run/'input.bin';inp.write_bytes(string('installed.events')+string(initial['source'])+string('teamplay_map_time_remaining')+string('intro_nextcamera'))
 (run/'expected.bin').write_bytes(want);(run/'expected-events.bin').write_bytes(events);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n');(run/'event-frames.local.json').write_text(json.dumps(ef,indent=2)+'\n')
 disk=run/'files';disk.mkdir();(disk/'installed.events').write_bytes(initial['source'].encode('ascii'));assert sha(disk/'installed.events')==sha(GAME/'tf/resource/modevents.res')
 libs=run/'providers';libs.mkdir();copies={}
 for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  p=libs/n;shutil.copyfile(GAME/'bin'/n,p);copies[str(p)]=sha(p);guards[str(GAME/'bin'/n)]=sha(p)
 p=subprocess.run(['cmd','/c',str(ROOT/'build_game_event_dispatch.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,('build',str(run))
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  assert not re.search(r'\bwarning\b|\berror\b',(run/(arch+'-build.log')).read_text(),re.I)
  exe=run/('game_event_dispatch_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
  assert struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic and b'asInvoker' in raw and struct.unpack_from('<I' if arch=='x86' else '<Q',raw,pe+96)[0]==8388608
  s=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',s,re.M|re.I);assert [n.lower() for n in imp]==['kernel32.dll']
  if arch=='x64':assert all(n.encode() not in raw.lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','engine.dll'))
  builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
  for repeat in (1,2):
   dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest),str(disk)],cwd=run,capture_output=True,text=True,timeout=120);log=run/f'{arch}-{repeat}.local.log';log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
   assert json.loads(p.stdout)==dict(snapshots=17,passed=True)
   for path,expected in [(dest,want),(Path(str(dest)+'.events'),events)]:
    actual=path.read_bytes();assert actual==expected,('independent mismatch',str(path),len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
   row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest),event_output=str(dest)+'.events',event_sha256=sha(str(dest)+'.events'),log=str(log),log_sha256=sha(log))
   if arch=='x86':
    states=Path(str(dest)+'.states');verify_states(states.read_bytes(),[initial]);obs=Path(str(dest)+'.observations');values=struct.unpack('<15I',obs.read_bytes());assert values[:9]==(1,2,2,2,1,1,4,4,2)
    assert values[9]==values[13]==len(initial['source'].encode()) and values[14]==7
    evobs=Path(str(dest)+'.event-observations');assert struct.unpack('<4I',evobs.read_bytes())==(18,18,18,18)
    row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(obs),observation_sha256=sha(obs),event_observation_output=str(evobs),event_observation_sha256=sha(evobs))
   runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
 assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
 result=dict(status='VERIFIED EVENT CREATION INTEGER PAYLOAD CALLBACK DELIVERY AND CONSUMING RETIREMENT; FULL RULES INCOMPLETE',source_sha256=frozen,guards=guards,verified_spans=evidence,tls_provider_verified_spans=te,console_provider_verified_spans=ve,authenticated_imports=imports,builds=builds,runs=runs,reference_provider_copies=copies,
 input=str(inp),input_sha256=sha(inp),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),expected_events=str(run/'expected-events.bin'),expected_events_sha256=sha(run/'expected-events.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),event_frames=str(run/'event-frames.local.json'),event_frames_sha256=sha(run/'event-frames.local.json'),fixture=str(disk/'installed.events'),fixture_sha256=sha(disk/'installed.events'),editor_dependencies_unchanged=543,editor_rebuilt=False,
 limits=[
 'Whole real create,lookup,constructor,set/get integer,server/client fire,dispatch,free and deleting destructor execute with real registered console/file/parser/schema/listener services. Correct actual IGameEventListener2 test ABI (deleting destructor,callback,debug ID42),not frozen identity-only one-slot fixture.16real consumed events/callbacks with4signed16split contexts x4signed32values;server and client routes alternate,dont-broadcast flag varies. Null/empty/unlistened creation refuses;force creates unlistened event;explicit free/null free/null fire exercised.18actual ctor/dtor/split getter and18dispatcher entries observed without skipping bodies.',
 'Actual split-screen (NOT clock/tick) getter10083550 uses real normally loaded tier0 CThreadLocalBase/TlsAlloc/Get/Set/Free. Actual registered initializer and destructor execute;retained4byte lazy per-thread payload storage is explicitly unbound/freed before real TLS index retirement. Selected signed16context values are explicit fixture inputs,not world startup. Original event payload gains splitscreenplayer from actual getter,not injected constructor answer.',
 'Actual FireEvent wrapper additionally needs display_game_events control. Real three-argument static initializer and normally registered provider register it;real provider single-node removal happens BEFORE actual destructor. Destructor alone does not unregister. Pending engine constructor head retains retired auxiliary control;explicit full-image check preserves it. ONLY private common console comparison wire omits this separately checked auxiliary node from pending-head field;owned production does not fake a corresponding additional console control. Actual logger initializer selects disabled sink;whole sink method executes disabled path. Actual provider command-line default resolves hl2;network/legacy listeners,enabled debug/logger/replay and broadcasting are NOT covered.',
 'Full event/root/child allocations and guards accounted;entire normalized payload captured before delivery,actual name/int getter callback results checked,all consumed event/payload allocations retired after callbacks. Complete retained schema/manager/listener/console state checked across17snapshots,parser history independently predicted. Whole final engine image and engine/3provider executable sections unchanged outside independently specified CRT/parser/console/TLS/game-directory state. OS TLS index opaque normalized only by retirement -1;provider internal heaps lack custom redzones. Owned native-width logical unique event ownership uses existing schema/listener/KeyValues typed components;standard strings/vectors/event allocations lack custom redzones.',
 'No cached-eventID API,unknown-event diagnostic test,callback mutation/reentrancy/concurrency/non42listener IDs/network2/legacy3/4/full game-event ABI/other field types/serialization/replication/general ICvar/tier startup/server post-default102446C0/full rules/world/editor startup claim. Original server remains read-only;actual server helper event arithmetic andcross-module caller composition remain next.543editor dependencies unchanged,no full editor rebuild,SFM launch/GUI/control,original writes,major dependency install or upload. Full goal active/incomplete.'])
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),sources=len(frozen),protected=len(guards))))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
