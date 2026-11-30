"""Complete server plain-file KeyValues path; full voice conversion still separate."""
import argparse,hashlib,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from verify_engine_console_event_services import fixture,Slots,wire,typed,block,string,verify_states
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
from verify_entity_list_initialize import imported_service
from audit_config_string_controls import audit_config as audit_controls
from config_string_control_oracle import config_oracle
from audit_server_voice_files import audit_voice
from audit_voice_commands import audit_commands,catalog,SDK,PINS
from voice_command_oracle import cases as command_cases,expected as command_expected,verify_scratch,verify_history as verify_command_history,lifetime
from server_voice_file_oracle import cases as voice_cases,expected as voice_expected,verify_history
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests');GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIORS=[(TEST/'20261129-voice-loader/verify-j4xext_9/results.json','e8c67ae10c580fa33186f9da7164e1c4696c662297f6466a8d534d45e2ea6c4c'),(TEST/'20261129-config-string-controls/verify-hoozp32k/results.json','46ca552912224c8c31e89d5b0764677d8a8781d5fa7b6d2eb94f19640b34166b'),(TEST/'20261129-inherited-rules/verify-ccwcz3d4/results.json','8dfc3c0e43f39106e10ccddf1b56034418018d793e2087d83fe93cb50d32ca42'),(TEST/'20261129-server-control-crt/verify-k8jq67xm/results.json','c9c3c6cac4b865ae330b7c19fa1e29726dd762d242188956e73e693b808fe19f')]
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
 for n in ('verify_voice_commands.py','probe_voice_commands.cpp','build_voice_commands.cmd'):visit(ROOT/n)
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
  for k,h in [('output','sha256'),('log','log_sha256'),('state_output','state_sha256'),('observation_output','observation_sha256'),('event_output','event_sha256'),('event_observation_output','event_observation_sha256'),('cross_output','cross_sha256'),('skill_output','skill_sha256'),('config_output','config_sha256'),('voice_output','voice_sha256'),('voice_state_output','voice_state_sha256'),('voice_observation_output','voice_observation_sha256'),('time_output','time_sha256'),('thread_output','thread_sha256')]:
   if k in row:guards[row[k]]=row[h]
  if 'pointer_output' in row:guards[row['pointer_output']]=row['pointer_evidence']['sha256']
  if 'mapping_output' in row:guards[row['mapping_output']]=row['mapping_evidence']['sha256'];guards[row['mapping_metadata']]=row['mapping_evidence']['metadata_sha256']
 for k in ('input','expected','expected_events','expected_time','time_frames','expected_cross','cross_frames','frames','event_frames','fixture','config_expected','config_frames','voice_expected'):
  if k in v:guards[v[k]]=v[k+'_sha256']
 guards.update(v.get('reference_provider_copies',{}));guards.update(v.get('voice_inputs',{}))

def cross_oracle():
 out=struct.pack('<I',72);frames=[];case=0
 for index in (0,1024,2048):
  for mode in range(6):
   for seed in range(4):
    proxy=bytearray(b'\xe7'*192);proxy[:32]=proxy[-32:]=b'\xd1'*32
    records=bytearray(b'\xd3'*(2050*16+64));accessors=bytearray(b'\xd7'*(2050*4+64))
    has_record=mode>=3;scheduled=1 if mode in (2,3) else 2 if mode==5 else 0
    flags=(0,1,0x80,0xe6)[seed];record_flags=(0,4,0x100,0x80000000)[seed];word2=(0,65535,0xa5a5,0x8000)[seed]
    if mode and scheduled:flags|=1
    if mode==4:record_flags|=0x101;word2=0
    struct.pack_into('<I',proxy,32+0x18,0xe401 if has_record else 0);proxy[32+0x54]=scheduled;proxy[32+0x58]=flags
    struct.pack_into('<4I',records,32+index*16,record_flags,0xaabbccdd,0x12345678,0x11223344)
    struct.pack_into('<HH',accessors,32+index*4,0x1234+seed,word2)
    out+=struct.pack('<I',case)+proxy+records+accessors;frames.append(dict(case=case,index=index,mode=mode,seed=seed,dirty=flags,record_flags=record_flags,accessor_word2=word2));case+=1
 return out+struct.pack('<4I',72,12,12,12),frames

def verify_mapping(path,metadata,server):
 from pe_image import Image
 im=Image(server);pe=im.u32(60);opt=pe+24;base,size,count=struct.unpack('<3I',Path(metadata).read_bytes())
 assert base!=im.base and size==im.u32(opt+56)
 expected=bytearray(size);headers=im.u32(opt+60);expected[:headers]=im.b[:headers]
 for rva,n,raw in im.sections:expected[rva:rva+n]=im.b[raw:raw+n]
 start,n=struct.unpack_from('<II',im.b,opt+96+5*8);at=start;targets=[]
 while at<start+n:
  assert start+n-at>=8;page,length=struct.unpack_from('<II',expected,at);assert length>=8 and length%2==0 and length<=start+n-at
  for offset in range(at+8,at+length,2):
   entry=struct.unpack_from('<H',expected,offset)[0];kind=entry>>12
   if not kind:continue
   assert kind==3;target=page+(entry&4095);assert target<=size-4;targets.append(target)
  at+=length
 assert at==start+n and len(set(targets))==len(targets)==count==320408
 delta=(base-im.base)&0xffffffff
 for target in targets:struct.pack_into('<I',expected,target,(struct.unpack_from('<I',expected,target)[0]+delta)&0xffffffff)
 struct.pack_into('<I',expected,opt+28,base)
 actual=Path(path).read_bytes();assert actual==expected
 return dict(base=hex(base),delta=hex(delta),bytes=size,highlow_relocations=count,sha256=sha(path),metadata_sha256=sha(metadata),whole_image_matches_independent_relocation=True)

def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
def time_oracle():
 value=0;number=0.;capacity=2;storage=bytearray(b'0\0');callbacks=0;notifications=1;frames=[]
 def set_value(requested):
  nonlocal value,number,capacity,storage,callbacks
  if value==requested:return
  value=requested;number=f32(requested);text=str(requested).encode()+b'\0'
  if len(text)>capacity:capacity=len(text);storage=bytearray(b'\xa5'*capacity)
  storage[:len(text)]=text;callbacks+=1
  if value<0:set_value(0)
 def control(retired=False):
  wire=bytearray(88)
  for offset,n in {0:2 if retired else 1,12:0xe101,16:0xe102,20:0x2100,24:0xe201,28:0xe301,32:0xe401,36:0 if retired else 0xe501,40:capacity,68:0 if retired else 0xe601,72:0 if retired else 8,80:0 if retired else 1,84:0 if retired else 0xe601}.items():struct.pack_into('<I',wire,offset,n)
  struct.pack_into('<f',wire,44,number);struct.pack_into('<i',wire,48,value)
  return wire+(b'' if retired else storage)
 out=control()+struct.pack('<4I',1,0x42f08000,0,32);i=0
 for requested in (0,1,30,-1,2147483647,-2147483648,35791395,16777217):
  for now in (-0.0,120.25,16777216.,2147483648.):
   set_value(requested)
   if i%2==0:notifications+=1
   wrapped=(value*60)&0xffffffff;scaled=wrapped if wrapped<0x80000000 else wrapped-0x100000000
   remaining=f32(f32(f32(scaled)+now)-now);seconds=int(remaining) if -2147483648<=remaining<2147483648 else -2147483648;seconds=max(0,seconds)
   out+=control()+struct.pack('<5I',i,callbacks,notifications,1,1)+string('teamplay_map_time_remaining')+struct.pack('<ii',seconds,32767)
   frames.append(dict(row=i,requested=requested,minutes=value,clock=now,number=number,capacity=capacity,callbacks=callbacks,notifications=notifications,seconds=seconds));i+=1
 return out+control(True),frames

def verify_thread(path,mapping):
 b=Path(path).read_bytes();assert len(b)==532;tid=struct.unpack_from('<I',b)[0];assert tid>0;base=int(mapping['base'],16);expected=bytearray(532)
 for off,value in {0:tid,4:0xffffffff,8:0,0x14:1,0x5c:base+0x54cf10,0x68:base+0x5f98e8,0x6c:base+0x5f9f78,0x70:1}.items():struct.pack_into('<I',expected,off,value)
 expected[0xc8]=expected[0x14b]=0x43;assert b==expected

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
 si,se=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'server-notification-reference.local.txt',[('whole actual getter',0x1032bba0,0x1032bba6),('whole notification',0x10150b30,0x10150b5d),('whole server accessor bridge',0x10141ff0,0x10142002)])
 ci,ce=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'server-crt-control-reference.local.txt',[
 ('whole CRT pointer identity',0x10001000,0x10001007),('whole server CRT thread initializer',0x103f738b,0x103f7506),('whole thread lookup',0x103f715b,0x103f71d4),('whole thread record init and handlers',0x103f70a7,0x103f715b),('whole record retirement and handlers',0x103f71ee,0x103f731d),('whole server CRT shutdown',0x103f706a,0x103f70a7),('whole locks init',0x103fe91c,0x103fe966),('whole locks retirement',0x103fe966,0x103fe9bd),('whole callback init',0x103f4b72,0x103f4ba5),('whole default-hook setter',0x103f9b37,0x103f9b48),
 ('whole mp_timelimit initializer',0x1041ef00,0x1041ef2f),('whole constructor overload',0x103871b0,0x1038721d),('whole control constructor worker',0x10386d70,0x10386ee4),('whole integer setter',0x103865a0,0x1038668a),('whole string update/callbacks',0x103869c0,0x10386a8e),('whole negative reset callback',0x101793e0,0x1017940c),('whole nested integer wrapper',0x10386700,0x1038670e),('whole registered cleanup',0x10434950,0x1043495a),('whole control destructor',0x10386cc0,0x10386cf7),('whole remaining-time event helper',0x102446c0,0x1024475f)])
 api={0x1043c0c8:'GetLastError',0x1043c084:'SetLastError',0x1043c088:'TlsFree',0x1043c08c:'TlsSetValue',0x1043c090:'TlsGetValue',0x1043c094:'TlsAlloc',0x1043c0a8:'GetModuleHandleW',0x1043c114:'GetProcAddress',0x1043c120:'GetCurrentThreadId',0x1043c068:'InitializeCriticalSectionAndSpinCount',0x1043c05c:'DeleteCriticalSection',0x1043c09c:'LeaveCriticalSection',0x1043c0a0:'EnterCriticalSection',0x1043c0bc:'InterlockedIncrement',0x1043c0c0:'InterlockedDecrement'}
 crt_imports=[imported_service(ci,a) for a in api];assert all(row['module'].lower()=='kernel32.dll' and row['symbol']==api[int(row['iat_va'],16)] for row in crt_imports)
 assert ci.string(0x104ab870)=='mp_timelimit' and ci.string(0x1043f6b0)=='0' and ci.string(0x104ab880)=='game time per map in minutes'
 assert ci.word(0x10529024+0x38)==0x103865a0 and ci.word(0x10529024+0x44)==0x103869c0
 assert ci.word(0x105fa050)==0x105f9f78 and ci.word(0x1057c000)==ci.word(0x1057c004)==0x10001000
 assert [i for i in range(36) if ci.word(0x105fa0e4+8*i)==1]==[0,1,3,4,6,7,8,10,12,13,14,16,17,18]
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
 config_image,config_spans,config_inventory=audit_controls(run)
 voice_spans,voice_inventory=audit_voice(run)
 command_spans,warning_spans,command_inventory=audit_commands(run)
 deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
 config,config_frames=config_oracle();(run/'expected-config-controls.bin').write_bytes(config);(run/'config-frames.local.json').write_text(json.dumps(config_frames,indent=2)+'\n')
 initial=fixture();want,frames=oracle(initial);events,ef=event_oracle();cross,cf=cross_oracle();time,tf=time_oracle();(run/'expected-time-events.bin').write_bytes(time);(run/'time-frames.local.json').write_text(json.dumps(tf,indent=2)+'\n');(run/'expected-cross-module.bin').write_bytes(cross);(run/'cross-frames.local.json').write_text(json.dumps(cf,indent=2)+'\n');inp=run/'input.bin';inp.write_bytes(string('installed.events')+string(initial['source'])+string('teamplay_map_time_remaining')+string('intro_nextcamera'))
 (run/'expected.bin').write_bytes(want);(run/'expected-events.bin').write_bytes(events);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n');(run/'event-frames.local.json').write_text(json.dumps(ef,indent=2)+'\n')
 disk=run/'files';disk.mkdir();(disk/'installed.events').write_bytes(initial['source'].encode('ascii'));assert sha(disk/'installed.events')==sha(GAME/'tf/resource/modevents.res')
 voice_rows=voice_cases();voice_want=voice_expected(voice_rows);voice_disk=disk/'voice-fixtures';voice_disk.mkdir();voice_inputs={}
 for row in voice_rows:
  target=disk/row['path']
  if row['bytes'] is None:assert not target.exists()
  else:target.write_bytes(row['bytes']);voice_inputs[str(target)]=sha(target)
 (run/'expected-voice-files.bin').write_bytes(voice_want)
 command_rows=command_cases(catalog());command_want,command_frames=command_expected(command_rows);command_lifetime=lifetime(command_rows)
 for i,row in enumerate(command_rows):
  target=disk/'voice-cases'/str(i)/'scripts/voicecommands.txt';target.parent.mkdir(parents=True)
  if row['source'] is not None:target.write_bytes(row['source']);voice_inputs[str(target)]=sha(target)
 (run/'expected-voice-commands.bin').write_bytes(command_want);(run/'command-frames.local.json').write_text(json.dumps(command_frames,indent=2)+'\n')
 command_stdout=''
 for row in command_rows:
  for _ in range(row['loads']):
   for kind,value in row['diags']:command_stdout+=command_inventory['warnings']['unknown']%value if kind==0 else command_inventory['warnings']['excess']
 for suffix,pin in PINS.items():
  public=SDK/('public-sdk-'+suffix+'.txt');assert sha(public)==pin;guards[str(public)]=pin
 libs=run/'providers';libs.mkdir();copies={}
 for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  p=libs/n;shutil.copyfile(GAME/'bin'/n,p);copies[str(p)]=sha(p);guards[str(GAME/'bin'/n)]=sha(p)
 p=subprocess.run(['cmd','/c',str(ROOT/'build_voice_commands.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,('build',str(run))
 builds={};runs=[]
 for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
  assert not re.search(r'\bwarning\b|\berror\b',(run/(arch+'-build.log')).read_text(),re.I)
  exe=run/('voice_commands_'+arch+'.exe');raw=exe.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
  assert struct.unpack_from('<H',raw,pe+4)[0]==machine and struct.unpack_from('<H',raw,pe+24)[0]==magic and b'asInvoker' in raw and struct.unpack_from('<I' if arch=='x86' else '<Q',raw,pe+96)[0]==8388608
  s=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',s,re.M|re.I);assert [n.lower() for n in imp]==['kernel32.dll']
  if arch=='x64':assert all(n.encode() not in raw.lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','engine.dll'))
  builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
  for repeat in (1,2):
   dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest),str(disk),str(GAME/'tf/bin/server.dll') if arch=='x86' else '-'],cwd=run,capture_output=True,text=True,timeout=120);log=run/f'{arch}-{repeat}.local.log';log.write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
   assert p.stdout==(command_stdout if arch=='x86' else '')+'{\"snapshots\":17,\"passed\":true}\n' and p.stderr==''
   for path,expected in [(dest,want),(Path(str(dest)+'.events'),events),(Path(str(dest)+'.cross-module'),cross),(Path(str(dest)+'.time-events'),time),(Path(str(dest)+'.config-controls'),config),(Path(str(dest)+'.voice-files'),voice_want),(Path(str(dest)+'.voice-commands'),command_want),(Path(str(dest)+'.voice-lifetime'),command_lifetime),(Path(str(dest)+'.voice-catalog'),struct.pack('<130i',*(i for i in range(63) for _ in range(2)),*([-1]*4)))]:
    actual=path.read_bytes();assert actual==expected,('independent mismatch',str(path),len(actual),len(expected),next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None))
   row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest),event_output=str(dest)+'.events',event_sha256=sha(str(dest)+'.events'),log=str(log),log_sha256=sha(log),cross_output=str(dest)+'.cross-module',cross_sha256=sha(str(dest)+'.cross-module'),time_output=str(dest)+'.time-events',time_sha256=sha(str(dest)+'.time-events'))
   if arch=='x86':
    command_states=Path(str(dest)+'.voice-command-states');verify_command_history(Path(str(dest)+'.voice-states').read_bytes(),command_states.read_bytes(),command_rows);command_scratch=Path(str(dest)+'.voice-scratch');command_raw=Path(str(dest)+'.voice-storage');scratch_evidence=verify_scratch(command_scratch.read_bytes(),command_raw.read_bytes(),command_rows)
    row.update(command_state_output=str(command_states),command_state_sha256=sha(command_states),command_scratch_output=str(command_scratch),command_scratch_sha256=sha(command_scratch),command_raw_output=str(command_raw),command_raw_sha256=sha(command_raw),scratch_evidence=scratch_evidence)
    voice_states=Path(str(dest)+'.voice-states');verify_history(voice_states.read_bytes(),voice_rows);voice_obs=Path(str(dest)+'.voice-observations');assert struct.unpack('<4I',voice_obs.read_bytes())==(8,6,14,8)
    row.update(voice_state_output=str(voice_states),voice_state_sha256=sha(voice_states),voice_observation_output=str(voice_obs),voice_observation_sha256=sha(voice_obs))
    states=Path(str(dest)+'.states');verify_states(states.read_bytes(),[initial]);obs=Path(str(dest)+'.observations');values=struct.unpack('<15I',obs.read_bytes());assert values[:9]==(1,2,2,2,1,1,4,4,2)
    assert values[9]==values[13]==len(initial['source'].encode()) and values[14]==7
    mapping=Path(str(dest)+'.server-map.local.bin');meta=Path(str(dest)+'.server-map-metadata.local.bin');row.update(mapping_output=str(mapping),mapping_metadata=str(meta),mapping_evidence=verify_mapping(mapping,meta,GAME/'tf/bin/server.dll'));time_map=Path(str(dest)+'.time-server-map.local.bin');time_meta=Path(str(dest)+'.time-server-metadata.local.bin');thread=Path(str(dest)+'.server-crt-thread.local.bin');time_mapping=verify_mapping(time_map,time_meta,GAME/'tf/bin/server.dll');verify_thread(thread,time_mapping);row.update(time_mapping_output=str(time_map),time_mapping_metadata=str(time_meta),time_mapping_evidence=time_mapping,thread_output=str(thread),thread_sha256=sha(thread));evobs=Path(str(dest)+'.event-observations');assert struct.unpack('<4I',evobs.read_bytes())==(18,18,18,18)
    row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(obs),observation_sha256=sha(obs),event_observation_output=str(evobs),event_observation_sha256=sha(evobs))
   row.update(command_output=str(dest)+'.voice-commands',command_sha256=sha(str(dest)+'.voice-commands'),catalog_output=str(dest)+'.voice-catalog',catalog_sha256=sha(str(dest)+'.voice-catalog'),lifetime_output=str(dest)+'.voice-lifetime',lifetime_sha256=sha(str(dest)+'.voice-lifetime'));row.update(voice_output=str(dest)+'.voice-files',voice_sha256=sha(str(dest)+'.voice-files'));row.update(config_output=str(dest)+'.config-controls',config_sha256=sha(str(dest)+'.config-controls'));runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
 assert all(sha(p)==h for p,h in voice_inputs.items())
 assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
 result=dict(status='VERIFIED WHOLE VOICE LOADER, CONCEPTS AND NESTED STORAGE LIFETIME; INHERITED RULES INCOMPLETE',source_sha256=frozen,guards=guards,command_verified_spans=command_spans,warning_verified_spans=warning_spans,command_inventory=command_inventory,command_expected=str(run/'expected-voice-commands.bin'),command_expected_sha256=sha(run/'expected-voice-commands.bin'),command_frames=str(run/'command-frames.local.json'),command_frames_sha256=sha(run/'command-frames.local.json'),voice_verified_spans=voice_spans,voice_inventory=voice_inventory,voice_inputs=voice_inputs,voice_expected=str(run/'expected-voice-files.bin'),voice_expected_sha256=sha(run/'expected-voice-files.bin'),config_verified_spans=config_spans,config_inventory=config_inventory,config_expected=str(run/'expected-config-controls.bin'),config_expected_sha256=sha(run/'expected-config-controls.bin'),config_frames=str(run/'config-frames.local.json'),config_frames_sha256=sha(run/'config-frames.local.json'),config_snapshots_per_run=72,config_settings_per_run=66,config_controls_per_run=3,verified_spans=evidence,server_verified_spans=se,server_crt_control_verified_spans=ce,server_crt_imports=crt_imports,tls_provider_verified_spans=te,console_provider_verified_spans=ve,authenticated_imports=imports,builds=builds,runs=runs,reference_provider_copies=copies,
 expected_time=str(run/'expected-time-events.bin'),expected_time_sha256=sha(run/'expected-time-events.bin'),time_frames=str(run/'time-frames.local.json'),time_frames_sha256=sha(run/'time-frames.local.json'),expected_cross=str(run/'expected-cross-module.bin'),expected_cross_sha256=sha(run/'expected-cross-module.bin'),cross_frames=str(run/'cross-frames.local.json'),cross_frames_sha256=sha(run/'cross-frames.local.json'),input=str(inp),input_sha256=sha(inp),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),expected_events=str(run/'expected-events.bin'),expected_events_sha256=sha(run/'expected-events.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),event_frames=str(run/'event-frames.local.json'),event_frames_sha256=sha(run/'event-frames.local.json'),fixture=str(disk/'installed.events'),fixture_sha256=sha(disk/'installed.events'),editor_dependencies_unchanged=543,editor_rebuilt=False,
 limits=[
 'Actual whole1017A8A0 loader executes13times over12authored file fixtures per run;all63concepts and lower-case names plus4misses separately checked,130lookups per target. Public official SDK prefix of63names authenticated exactly against installed catalog;owned identifier data comes from public source,not original binary table. Cases include empty/scalar menus,all63names,activity0/1/63/64/80bounds,missingfields,case-insensitive keys,string-prefix/float flags,unknown concepts,excess items,multiple roots and repeated append. Real tier0 Warning executes with exact captured argument requests AND complete actual stdout verified. Unknown IDs stay-1;>9items skipped without concept lookup. All meaningful70row bytes,full controls/capacities/unused tails and all72original stored row bytes checked;only2opaque compiler padding bytes take observed unmodified entry-stack values in independent reference oracle. Actual stack is observed,never seeded/rewritten. Native compiler padding is not equated to reference ABI. Actual parsed tree freed before output;only reachable nested owners remain. Full1019D7E0/1019D510 retirement frees inners in reverse then outer,exact allocator release order checked. Whole guarded90Cinput outside vector unchanged then allzero after retirement. This is explicit zero outer-vector input,NOT actual inherited/base construction. Normal successful allocations only,no external vector/growflags/overflow/concurrency claim.',
 'Whole original server103854F0 file loader and103857F0 parser/10384EC0 block reader execute on genuine VFileSystem017+4;8authored D:cases cover missing,zero-byte,emptyroot,baretokens,comments,quoted strings,duplicate keys,no-escape backslashes,4096byte text,multiple roots and leadingNUL. File/parser/block/delete counts8/6/14/8 observed while resuming original bodies. Real103831D0allocation/103831F0constructor/103842C0deleteThis and recursive destruction release every reachable retained node/string;guards and retired poison checked. Existing packed-symbol/node inspector uses accepted engine name getter plus real vstdlib names;this is an acknowledged common node ABI inspector,not a server implementation replacement. Actual532byte server CRT thread unchanged after each case. Full final server image permits only exact singleton,imports,filesystem input,filename and independently checked parser buffer/context changes. Whole32768tokenbytes/64symbolslots predicted independently after each file,including stale history. Private providers have no custom heap redzones.',
 'Owned plain-file wrapper reuses existing native64 parser;no original runtime inputs. Missing/empty fail and retain constructed VoiceCommands root. Nonempty leadingNUL returns true with unchanged root. Scope excludes malformed recovery,Unicode,BOM,directives/includes/conditions,escape mode,sticky numeric overflow,general filesystem shortread/failure,concurrency or allocator failure. Complete1017A8A0 and nested vector retirement now execute separately below;10150790command execution and inherited construction remain unverified. Editor dependencies unchanged,editor not rebuilt.',
 'Three genuine registered initializers construct servercfgfile,lservercfgfile,nextlevel with actual default/flags/help/caches/parent/pending links and no callbacks. Complete primary10386310 and secondary103866D0 string setters execute 66requests per run,including 33secondary wrappers,66color scanners,51numeric conversions. Actual original CRT color parsing handles decimal/hex/octal triple/quad and defaultalpha255;invalid components fall back to numeric prefix. Both copied input mutation and string grow/no-shrink/tails checked. All88bytes/all retained live string capacities checked for all3controls across72states;registered cleanup retires each actual string. Whole final server image admits only three exact retired control records and pendinghead retained at nextlevel. Original thread remains532bytes unchanged after each step. Owned pending/no-queue/no-callback bounded implementation uses native Windows CRT scanning,not original32bit runtime. Unicode/NaN/nonfinite/scanf integer overflow/aliased parents/general cvar registration/queue/callback controls/allocator failure remain outside domain.',
 'Real lower-level rebased103F738Bserver CRT init/532byte thread/103F706Ashutdown execute alongside genuine engine CRT with distinct records/FLS/TLSkeys.15authenticated real OS imports and retained allocator bound only in non-executable data,code unchanged. Whole thread checked after construction/each setter/helper;every other allocation owner preserved on CRT retirement. Complete final server image permits only explicitly specified real CRT callbacks/14OSlock records/control/global inputs. No DLL entry/CRT_INIT/full globals startup.',
 'Actual1041EF00mp_timelimit default constructor,real parent/caches/copied string/callback vector/pending list,real103865A0integer setter/103869C0string update/101793E0negative clamp callback and registered10434950destruction execute. Complete88bytes and full live string capacity/tails/8callback cells checked each step.32requested value/clock cases include negative resets,INT32limits/wrapping60xproduct/float rounding at2^24and2^31. One complete102446C0no-subscriber refusal before actual membership then32positive full helper calls with real engine create/set/fire/callback. Exact17notification entries and callback history independently predicted;guarded rules clock input is NOT a constructed rules entity,proxy remains genuinely NULL for this helper test. Other proxy branches separately72case-proven.',
 'Owned native-width bounded time-limit/control semantics and remaining-time helper compose prior event/schema/listener code. Finite clocks only/default rounding,pending server control/no cvar service or rules callback target. Not general ConVar registration/aliases/queued setters/clamps/float-string setters/current-rules callback execution or whole rules construction. Original seconds schema short is not prematurely narrowed:payloadint32. Original resources/installation unchanged;no editor dependencies changed.',
 'New private server is normally Windows-rebased with DONT_RESOLVE_DLL_REFERENCES: no DllMain/import resolution/code patches. Every mapped image byte independently predicted from raw PE plus320408 HIGHLOW relocations and loader ImageBase header update,all code ranges RX/intact. Two per-process map histories independently checked,not required byte-identical across ASLR bases. Original server remains untouched;private raw map evidence is excluded from publication.',
 'With real registered engine event/file/console services still alive,same process executes actual rebased server getter and complete rules notification10150B30 ->rebased10141FF0 ->real original engine object+180 ->1012ADA0 ->101B17C0.72cases/3record indices/6null,deferred,no-record,direct modes/4flag seeds.12true accessor calls,full guarded proxy/2050records/2050accessor entries independently predicted;whole rebased server equals initial relocated image plus only two explicitly bound globals after every call. No fake getter/index/accessor returns. Proxy is acknowledged input storage,not a genuinely constructed rules entity;record storage explicit;engine records bindings restored after test. Owned comparison reuses frozen team-network notification/accessor components with native-width state/bindings,not a new completed rules constructor.',
 'Whole real create,lookup,constructor,set/get integer,server/client fire,dispatch,free and deleting destructor execute with real registered console/file/parser/schema/listener services. Correct actual IGameEventListener2 test ABI (deleting destructor,callback,debug ID42),not frozen identity-only one-slot fixture.16real consumed events/callbacks with4signed16split contexts x4signed32values;server and client routes alternate,dont-broadcast flag varies. Null/empty/unlistened creation refuses;force creates unlistened event;explicit free/null free/null fire exercised.18actual ctor/dtor/split getter and18dispatcher entries observed without skipping bodies.',
 'Actual split-screen (NOT clock/tick) getter10083550 uses real normally loaded tier0 CThreadLocalBase/TlsAlloc/Get/Set/Free. Actual registered initializer and destructor execute;retained4byte lazy per-thread payload storage is explicitly unbound/freed before real TLS index retirement. Selected signed16context values are explicit fixture inputs,not world startup. Original event payload gains splitscreenplayer from actual getter,not injected constructor answer.',
 'Actual FireEvent wrapper additionally needs display_game_events control. Real three-argument static initializer and normally registered provider register it;real provider single-node removal happens BEFORE actual destructor. Destructor alone does not unregister. Pending engine constructor head retains retired auxiliary control;explicit full-image check preserves it. ONLY private common console comparison wire omits this separately checked auxiliary node from pending-head field;owned production does not fake a corresponding additional console control. Actual logger initializer selects disabled sink;whole sink method executes disabled path. Actual provider command-line default resolves hl2;network/legacy listeners,enabled debug/logger/replay and broadcasting are NOT covered.',
 'Full event/root/child allocations and guards accounted;entire normalized payload captured before delivery,actual name/int getter callback results checked,all consumed event/payload allocations retired after callbacks. Complete retained schema/manager/listener/console state checked across17snapshots,parser history independently predicted. Whole final engine image and engine/3provider executable sections unchanged outside independently specified CRT/parser/console/TLS/game-directory state. OS TLS index opaque normalized only by retirement -1;provider internal heaps lack custom redzones. Owned native-width logical unique event ownership uses existing schema/listener/KeyValues typed components;standard strings/vectors/event allocations lack custom redzones.',
 'No cached-eventID API,unknown-event diagnostic test,callback mutation/reentrancy/concurrency/non42listener IDs/network2/legacy3/4/full game-event ABI/other field types/serialization/replication/general ICvar/tier startup/full rules/world/editor startup claim. Original server remains read-only;whole rules/base/entity lifetime beyond this helper remains incomplete.543editor dependencies unchanged,no full editor rebuild,SFM launch/GUI/control,original writes,major dependency install or upload. Full goal active/incomplete.'])
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),sources=len(frozen),protected=len(guards))))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
