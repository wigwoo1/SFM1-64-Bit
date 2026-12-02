# New combined config/final pre-entity composition; all prior checks retained.
# New explicit forced-final-Init profile; setup/guards retained.
"""Separate real started-public profile. No native integration claim."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from started_public_rules_test_adaptation import fixture_source,snapshot_source
from final_rules_init_test_adaptation import oracle_source
from level_map_test_adaptation import reference_source as probe_source,build_reference_source as build_source,dispatch_oracle,map_oracle,authenticate_map
from verify_public_rules_creation_reference import source_guards,authenticate,publication_oracle
from final_rules_init_test_oracle import oracle
from verify_unified_final_rules_reference import extra_fields,service_oracle,team_oracle,pointer_frames,verify_pointer_history,compare,EXPECTED_RESULT
from verify_game_system_cache_dispatch_reference import authenticate as dispatch_authenticate
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PINS={
 TEST/'20261201-native-mixed-cache-dispatch1/verify-ukfi2vj3/results.json':'31295bfb949182e5f90930f9497ffb0533745d59f5151852f47a458385c05999',
 TEST/'20261201-native-public-rules-accepted/verify-1e4dr9v8/results.json':'d6811c2cd0a81fd9330cb742a3790b2761f581daff5f1f0e018ba13990e8d18a',
 TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json':'454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a',
 TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json':'ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7',
 TEST/'20261201-combined-preentity1/verify-uzpa5725/results.json':'89c85ba7f684c6b7770c66aea7adf76b9f6e2a7f7ac3fcefe1727ab7477e95ac'}
EXPECTED_RESULT=dict(EXPECTED_RESULT,commands_dispatched=6,config_opens=4,recorder_calls=10)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def primary_oracle():
    # Alter named fields in an independently authored pre-start specification;
    # every other field/padding/queue/owner/team byte remains exactly checked.
    old,labels=oracle();wire=bytearray(old);positions={name:offset for offset,name in labels}
    for phase in range(4):
        values={'systems.started':1,'systems.other_pending':0,'systems.per_frame_pending':0,
                'systems.count':(1,2,2,0)[phase],'systems.per_frame_count':int(phase in (1,2))}
        for field,value in values.items():struct.pack_into('<I',wire,positions[f'phase{phase}.{field}'],value)
    return bytes(wire),labels

def started_oracle():
    out=bytearray();trace=[]
    def put(*v):out.extend(struct.pack('<'+'I'*len(v),*v))
    for phase in range(7):
        if phase==1:
            depths=[0]*3
            for i in range(3):trace.append([0,i+1,*depths]);depths[i]+=1
            trace.append([2,1,*depths])
            for i in range(3):trace.append([1,i+1,*depths]);depths[i]-=1
        put(phase,int(phase>0),int(phase==0),0)
        if phase in (0,1):
            # Both authentic collection initializers allocate16bytes immediately,
            # even before the first append (whole1041DC50/80, not lazy storage).
            put(4,int(phase==1),1 if phase else 0xa5a5a5a5,*([0xa5a5a5a5]*3),4,0,*([0xa5a5a5a5]*4))
        elif phase in (2,3,4,5):
            put(4,2 if phase<4 else 1 if phase==4 else 0,1,2,0xa5a5a5a5,0xa5a5a5a5,4,1 if phase<4 else 0,2,0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5)
        else:put(0,0,0,0)
        for _ in range(3):put(0,((15 if phase>=3 else 7 if phase else 6)<<16)|6)
        put(len(trace))
        for row in trace:put(*row)
    return bytes(out)

def init_state_oracle(primary,labels):
    starts=[next(offset for offset,name in labels if name==f'phase{i}.phase') for i in range(4)]+[len(primary)]
    first=primary[starts[1]:starts[2]];second=bytearray(primary[starts[2]:starts[3]])
    # After Init one forced execution finished (tick2). The subsequent empty
    # explicit execution advances tick3 in the main lifecycle stream.
    positions={name:offset for offset,name in labels}
    for i in range(5):struct.pack_into('<I',second,positions[f'phase2.queue[{i}].tick']-starts[2],2)
    return first+bytes(second)

def init_call_oracle():
    return b''.join(struct.pack('<7I',phase,int(phase<3),int(phase in (1,2)),int(phase==3),0,0,0) for phase in range(4))

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    protected=source_guards()
    for path,wanted in PINS.items():
        assert sha(path)==wanted,str(path);protected[str(path)]=wanted
        for name,digest in json.loads(path.read_text())['guarded_inputs'].items():
            assert sha(name)==digest,name;assert name not in protected or protected[name]==digest,name;protected[name]=digest
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.cpp','.h'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                dependency=path.parent/(module+'.py')
                if dependency.exists():visit(dependency)
    for name in ('started_public_rules_reference_fixture.h','started_public_rules_reference_cache_fixture.h','started_public_rules_snapshot_test_fixture.h','started_public_rules_test_adaptation.py','probe_level_map_reference.cpp','build_level_map_reference.cmd','verify_level_map_reference.py','final_rules_init_reference_observation_fixture.h','final_rules_init_test_adaptation.py','final_rules_init_test_oracle.py','combined_preentity_reference_observation_fixture.h','combined_preentity_test_adaptation.py','level_map_test_adaptation.py','level_map_observation_test_fixture.h','level_map_reference_observation_fixture.h'):visit(ROOT/'work'/name)
    for name,body in [('started_public_rules_reference_fixture.h',fixture_source()),('started_public_rules_snapshot_test_fixture.h',snapshot_source()),('probe_level_map_reference.cpp',probe_source()),('build_level_map_reference.cmd',build_source())]:assert (ROOT/'work'/name).read_text()==body,name
    assert (ROOT/'work/final_rules_init_test_oracle.py').read_text()==oracle_source()
    from verify_sliding_door_spawn import verify_installed_ranges
    im,init_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'final-init-services.local.txt',[
      ('whole actual Init',0x101505e0,0x101505ef),('whole A8 forwarding thunk',0x10179040,0x10179049),
      ('whole forced skill/config helper',0x10150790,0x1015087c),('whole processed-entry insertion',0x1015c950,0x1015c9f1),
      ('whole processed-entry wrapper',0x1015ca00,0x1015ca1b),('whole skill getter',0x10150950,0x10150956),('whole skill setter',0x10150960,0x1015099a)])
    assert [im.word(0x10506404+o) for o in (4,0xa8,0xbc,0xc4)]==[0x101505e0,0x10179040,0x10150950,0x10150960]
    assert im.word(0x1049c31c+0x10)==im.word(0x10506404+0x10)==0x1002ac90
    map_evidence=authenticate_map(run)
    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)
    inputs=run/'inputs';inputs.mkdir();providers=run/'providers';providers.mkdir()
    for name,source in [('engine.dll',GAME/'bin/engine.dll'),('server.dll',GAME/'tf/bin/server.dll')]:
        shutil.copyfile(source,inputs/name);protected[str(source)]=sha(source);protected[str(inputs/name)]=sha(source)
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','datacache.dll'):
        source=GAME/'bin'/name;shutil.copyfile(source,providers/name);protected[str(source)]=sha(source);protected[str(providers/name)]=sha(source)
    mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
    contents={'cfg/skill1.cfg':'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':'owned_observe listen-config\n','cfg/owned_map.cfg':'owned_observe map-config\n','scripts/voicecommands.txt':'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}
    names=('teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score')
    contents['owned.events']='"owned" {\n'+''.join('"'+name+'" { "userid" "short" }\n' for name in names)+'}\n'
    for name,value in contents.items():p=mount/name;p.write_bytes(value.encode('ascii'));protected[str(p)]=sha(p)
    golden=run/'final-extra.bin';golden.write_bytes(extra_fields());protected[str(golden)]=sha(golden)
    primary,labels=primary_oracle();publication,publication_labels=publication_oracle();service=service_oracle();started=started_oracle()
    whole_team,frames=team_oracle();marker=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
    a=whole_team.find(marker(1));b=whole_team.find(marker(2));assert 0<a<b;teams=whole_team[a:b]
    selected=[dict(frame,case=0) for frame in frames if frame['case']==1];assert len(selected)==17
    init_states=init_state_oracle(primary,labels);init_calls=init_call_oracle()
    streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started,'init-states':init_states,'init-calls':init_calls,'preentity':dispatch_oracle(),'map-states':map_oracle()}
    for name,value in streams.items():(run/f'expected-{name}.bin').write_bytes(value)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_level_map_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text() if (run/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'level_map_reference_x86.exe';executable_digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    runs=[]
    from pe_image import Image
    image=Image(GAME/'tf/bin/server.dll')
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(inputs/'engine.dll'),str(providers),str(mount),str(inputs/'server.dll'),str(wire),str(golden)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file' and json.loads(lines[1])==EXPECTED_RESULT,p.stdout
        compare(wire,primary,labels);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',teams);compare(str(wire)+'.publication.bin',publication,publication_labels);compare(str(wire)+'.started.bin',started);compare(str(wire)+'.init-states.bin',init_states);compare(str(wire)+'.init-calls.bin',init_calls);compare(str(wire)+'.preentity.bin',streams['preentity']);compare(str(wire)+'.map-states.bin',streams['map-states'])
        pointers=verify_pointer_history(str(wire)+'.team-index.local.bin',pointer_frames(selected),image)
        runs.append(dict(repeat=repeat,result=EXPECTED_RESULT,wire_sha256={name:sha(wire if name=='primary' else str(wire)+'.'+name+'.bin') for name in streams},pointer_evidence=pointers));print(f'PASS genuine started public rules repeat{repeat}: full lifecycle/Init plus both real pre-entity callbacks,9independent streams',flush=True)
    for path,wanted in protected.items():assert sha(path)==wanted,path
    assert sha(exe)==executable_digest
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_LEVEL_MAP_OWNERSHIP_NATIVE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,map_evidence=map_evidence,static_evidence=evidence,dispatch_evidence=dispatch_evidence,init_spans=init_spans,expected={name:dict(bytes=len(value),sha256=hashlib.sha256(value).hexdigest()) for name,value in streams.items()},editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole map-copy wrapper twice,actual free-before-allocate,independent copied bytes/NUL/exact10and13byte owners and caller mutations;actual reverse pre/post shutdown with config flag1then0 and mapNULL;56callback/cache events plus7map states','whole map wrapper reaches cached-count forward dispatcher twice;actual reverse cleanup reaches config+44set/clear and final RETs;56entry1120byte trace plus independent owned-map states checked','actual full final virtual4 Init/A8/force-true skill helper and actual boolean return execute intact;four resumed entry observations;two additional full owner/queue states and independent Init call wire checked','forced second skill execution drains pending listen/map before second skill file;6ordinary callbacks/4file opens/10recording hooks and final3ticks independently checked','genuine nonempty config startup before actual registered public final factory with real cache/3original model-owned empty sections','actual startup leaf executes with3frames held;7resume-only entry events,independent seven-state membership/cache oracle','actual late rules constructor immediately registers in primary and per-frame vectors without pending insertion;actual deletion removes rules while config remains active,then actual config cleanup removes config before separately captured collection destructors','full frozen owner/config/voice/event/team/publication checks preserved except explicit independently specified started membership fields;fresh strict build and two full runs'],
      limitations=['successful distinct nonempty caller-owned map bytes only;original allocation failure/alias/embedded-NUL/restart/mutation/concurrency behavior unverified;native rejects unsupported inputs and is not a transactional replacement contract','original x86 combined dispatcher reference;independent native composition and editor integration not claimed by this receipt','specific fresh clock0/maxClients1/free-edict1/authored files/default controls/5schema/inactive recording domain;no arbitrary live SFM workflow','declared guarded allocation/captured cleanup/engine record/raw team retirement host boundaries remain;cache module normally initialized,code intact','no full world precache/standard entities,model records/material/physics providers,derived team Spawn,concurrency/failure paths or full world initialization beyond selected actual final Init call'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
