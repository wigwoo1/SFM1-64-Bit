"""Separate real started-public profile. No native integration claim."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from started_public_rules_test_adaptation import fixture_source,snapshot_source,probe_source,build_source
from verify_public_rules_creation_reference import source_guards,authenticate,publication_oracle
from verify_unified_final_rules_reference import oracle,extra_fields,service_oracle,team_oracle,pointer_frames,verify_pointer_history,compare,EXPECTED_RESULT
from verify_game_system_cache_dispatch_reference import authenticate as dispatch_authenticate
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PINS={
 TEST/'20261201-native-mixed-cache-dispatch1/verify-ukfi2vj3/results.json':'31295bfb949182e5f90930f9497ffb0533745d59f5151852f47a458385c05999',
 TEST/'20261201-native-public-rules-accepted/verify-1e4dr9v8/results.json':'d6811c2cd0a81fd9330cb742a3790b2761f581daff5f1f0e018ba13990e8d18a'}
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
        for _ in range(3):put(0,((7 if phase else 6)<<16)|6)
        put(len(trace))
        for row in trace:put(*row)
    return bytes(out)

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
    for name in ('started_public_rules_reference_fixture.h','started_public_rules_reference_cache_fixture.h','started_public_rules_snapshot_test_fixture.h','started_public_rules_test_adaptation.py','probe_started_public_rules_reference.cpp','build_started_public_rules_reference.cmd','verify_started_public_rules_reference.py'):visit(ROOT/'work'/name)
    for name,body in [('started_public_rules_reference_fixture.h',fixture_source()),('started_public_rules_snapshot_test_fixture.h',snapshot_source()),('probe_started_public_rules_reference.cpp',probe_source()),('build_started_public_rules_reference.cmd',build_source())]:assert (ROOT/'work'/name).read_text()==body,name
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
    streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started}
    for name,value in streams.items():(run/f'expected-{name}.bin').write_bytes(value)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_started_public_rules_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text() if (run/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'started_public_rules_reference_x86.exe';executable_digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    runs=[]
    from pe_image import Image
    image=Image(GAME/'tf/bin/server.dll')
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(inputs/'engine.dll'),str(providers),str(mount),str(inputs/'server.dll'),str(wire),str(golden)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file' and json.loads(lines[1])==EXPECTED_RESULT,p.stdout
        compare(wire,primary,labels);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',teams);compare(str(wire)+'.publication.bin',publication,publication_labels);compare(str(wire)+'.started.bin',started)
        pointers=verify_pointer_history(str(wire)+'.team-index.local.bin',pointer_frames(selected),image)
        runs.append(dict(repeat=repeat,result=EXPECTED_RESULT,wire_sha256={name:sha(wire if name=='primary' else str(wire)+'.'+name+'.bin') for name in streams},pointer_evidence=pointers));print(f'PASS genuine started public rules repeat{repeat}: full owner/service/team/publication plus7started states',flush=True)
    for path,wanted in protected.items():assert sha(path)==wanted,path
    assert sha(exe)==executable_digest
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_STARTED_PUBLIC_RULES_NATIVE_STARTED_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,static_evidence=evidence,dispatch_evidence=dispatch_evidence,expected={name:dict(bytes=len(value),sha256=hashlib.sha256(value).hexdigest()) for name,value in streams.items()},editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['genuine nonempty config startup before actual registered public final factory with real cache/3original model-owned empty sections','actual startup leaf executes with3frames held;7resume-only entry events,independent seven-state membership/cache oracle','actual late rules constructor immediately registers in primary and per-frame vectors without pending insertion;actual deletion removes rules while config remains active,then actual config cleanup removes config before separately captured collection destructors','full frozen owner/config/voice/event/team/publication checks preserved except explicit independently specified started membership fields;fresh strict build and two full runs'],
      limitations=['original x86 reference only;native full final/public profile still pre-start-only;no native started adapter/editor integration claim','specific fresh clock0/maxClients1/free-edict1/authored files/default controls/5schema/inactive recording domain;no arbitrary live SFM workflow','declared guarded allocation/captured cleanup/engine record/raw team retirement host boundaries remain;cache module normally initialized,code intact','no full world precache/standard entities,model records/material/physics providers,derived team Spawn,concurrency/failure paths or final Init virtual4 call after creation'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
