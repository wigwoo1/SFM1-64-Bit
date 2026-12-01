"""Whole original public rules-creation path with genuine table publication.

Original x86 evidence only. Native registry/table/public entry translation and
world replacement are deliberately not represented as implemented here.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from public_rules_creation_test_adaptation import fixture_source,probe_source,build_source
from verify_rules_string_table_reference import authenticate,oracle as table_oracle
from verify_unified_final_rules_reference import oracle,extra_fields,service_oracle,team_oracle,pointer_frames,verify_pointer_history,compare,EXPECTED_RESULT
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from verify_entity_list_initialize import imported_service
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-rules-string-table-accepted/verify-yhkud84o/results.json'
PIN='fff2430af085cd094a9c4642a3ba32590446d1bf6ab8afc9d7b847134ab29ce1'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def publication_oracle():
    # Reuse the separately authored table-owner field/padding oracle. This
    # never reads an original/native executable's output as expected data.
    table_owner=table_oracle()[0][16:80]
    assert len(table_owner)==64
    result=bytearray();labels=[]
    def text(value):return struct.pack('<I',len(value))+value
    for phase in range(5):
        labels.append((len(result),f'publication phase{phase} actual lifecycle/identity/header'))
        stopped=phase==4
        result+=struct.pack('<8I',phase,int(not stopped),int(phase in (1,2)),int(phase>0),2 if stopped else 1,0 if stopped else 1,0,2 if stopped else 1)
        if not stopped:
            labels.append((len(result),f'publication phase{phase} complete table owner'))
            result+=table_owner+text(b'GameRulesCreation')+struct.pack('<3I',int(phase>0),1,0)
            if phase:
                labels.append((len(result),f'publication phase{phase} key/query spelling/NUL'))
                result+=text(b'classname')+text(b'cTfGaMeRuLeS\0')
    assert len(result)==638
    return bytes(result),labels

def source_guards():
    assert sha(PRIOR)==PIN
    protected=dict(json.loads(PRIOR.read_text())['guarded_inputs']);protected[str(PRIOR)]=PIN
    for name,digest in protected.items():assert sha(name)==digest,name
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        source=path.read_text()
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',source,re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',source,re.M):
                p=path.parent/(module+'.py')
                if p.exists():visit(p)
    for name in ('public_rules_creation_reference_fixture.h','public_rules_table_runtime_test_fixture.h','public_rules_creation_test_adaptation.py','probe_public_rules_creation_reference.cpp','build_public_rules_creation_reference.cmd','verify_public_rules_creation_reference.py'):visit(ROOT/'work'/name)
    assert (ROOT/'work/public_rules_creation_reference_fixture.h').read_text()==fixture_source()
    assert (ROOT/'work/probe_public_rules_creation_reference.cpp').read_text()==probe_source()
    assert (ROOT/'work/build_public_rules_creation_reference.cmd').read_text()==build_source()
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest;protected[str(ROOT/path)]=digest
    return protected

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    protected=source_guards();evidence=authenticate(run)
    image,extra_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'public-caller-services.local.txt',[
        ('whole rules registry ASCII case-insensitive comparison',0x10381690,0x1038170e),
        ('whole called final factory',0x102ffe30,0x102ffe64),
        ('whole called final constructor',0x102ffb90,0x102ffdf5),
        ('whole final destructor',0x102ffa90,0x102ffb19),
        ('whole final deleting destructor',0x102ffe00,0x102ffe2b)])
    fatal=imported_service(image,0x1043c238);assert fatal==dict(module='tier0.dll',symbol='Error',iat_va='0x1043c238'),fatal
    inputs=run/'inputs';inputs.mkdir()
    for name,source in (('engine.dll',GAME/'bin/engine.dll'),('server.dll',GAME/'tf/bin/server.dll')):
        shutil.copyfile(source,inputs/name);assert sha(inputs/name)==sha(source);protected[str(inputs/name)]=sha(source)
    providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        source=GAME/'bin'/name;shutil.copyfile(source,providers/name);protected[str(source)]=sha(source);protected[str(providers/name)]=sha(source)
    mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
    contents={'cfg/skill1.cfg':'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':'owned_observe listen-config\n','cfg/owned_map.cfg':'owned_observe map-config\n','scripts/voicecommands.txt':'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}
    names=('teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score')
    contents['owned.events']='"owned" {\n'+''.join('"'+name+'" { "userid" "short" }\n' for name in names)+'}\n'
    for name,value in contents.items():
        p=mount/name;p.write_bytes(value.encode('ascii'));protected[str(p)]=sha(p)
    golden=run/'final-extra.bin';golden.write_bytes(extra_fields());protected[str(golden)]=sha(golden)
    expected,labels=oracle();service=service_oracle();publication,publication_labels=publication_oracle()
    (run/'expected.bin').write_bytes(expected);(run/'expected-services.bin').write_bytes(service);(run/'expected-publication.bin').write_bytes(publication)
    whole_team,frames=team_oracle();marker=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
    a=whole_team.find(marker(1));b=whole_team.find(marker(2));assert a>0 and b>a and whole_team.count(marker(1))==whole_team.count(marker(2))==1
    teams=whole_team[a:b];(run/'expected-teams.bin').write_bytes(teams)
    selected=[dict(frame,case=0) for frame in frames if frame['case']==1];assert len(selected)==17
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_public_rules_creation_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr)
    log=(run/'build.log').read_text() if (run/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log,build.stdout,build.stderr)
    assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'public_rules_creation_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
    (run/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    runs=[]
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin'
        p=subprocess.run([str(exe),str(inputs/'engine.dll'),str(providers),str(mount),str(inputs/'server.dll'),str(wire),str(golden)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file' and json.loads(lines[1])==EXPECTED_RESULT,p.stdout
        compare(wire,expected,labels);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',teams);compare(str(wire)+'.publication.bin',publication,publication_labels)
        pointers=verify_pointer_history(str(wire)+'.team-index.local.bin',pointer_frames(selected),image)
        runs.append(dict(repeat=repeat,result=EXPECTED_RESULT,primary_sha256=sha(wire),services_sha256=sha(str(wire)+'.services.bin'),teams_sha256=sha(str(wire)+'.teams.bin'),publication_sha256=sha(str(wire)+'.publication.bin'),pointer_evidence=pointers))
        print(f'PASS public creation repeat{repeat}: actual wrapper/factory/table/post-create,4primary/service,17team and5publication states',flush=True)
    changed=[path for path,digest in protected.items() if sha(path)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_PUBLIC_RULES_CREATION_NATIVE_PUBLIC_PATH_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),
        executable=str(exe),executable_sha256=digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,
        expected_primary_bytes=len(expected),expected_primary_sha256=sha(run/'expected.bin'),service_bytes=len(service),service_sha256=sha(run/'expected-services.bin'),team_bytes=len(teams),team_sha256=sha(run/'expected-teams.bin'),publication_bytes=len(publication),publication_sha256=sha(run/'expected-publication.bin'),
        static_evidence=evidence,additional_spans=extra_spans,authenticated_fatal_service=fatal,editor_dependencies_unchanged=543,editor_rebuilt=False,native64_public_path=False,
        verified=['entire actual public wrapper10151970 with mixed-case cTfGaMeRuLeS traverses genuine server rules registry and invokes registered actual final factory102FFE30',
          'mechanical new named fixture changes only the former direct factory entry; all accepted inherited/voice/team/event/control/config owner and cleanup checks retained verbatim',
          'actual constructor publication captured during PREGAME; full final owner identities and independent whole-owner logical wire match accepted final gate',
          'whole server table helper invokes actual engine create; public wrapper publishes classname and exact original query spelling plus NUL using genuine AddString; query mutation cannot affect copied payload',
          'resume-only hardware observation proves actual virtual204 tailcall receives real rules owner after genuine publication; complete original target1002AC90 RET resumes intact',
          'all4primary/service,17team and5publication states match separate expected streams twice; actual raw pointer-index histories independently checked',
          'actual final deletion and existing explicit remaining team/timer/index storage retirement followed by genuine registered table cleanup retire7additional table owners; full subsequent cleanup balances0 and guards/original executable pages intact'],
        limitations=['original x86 fresh-success reference only; independent native64 rules registry/string table/public entry and editor integration remain pending',
          'previous rules pointer null at public entry; real replacement/world teardown, unknown names/fatal paths and allocation failure not executed or claimed',
          'one-table capacity1,clock0,maxClients1,backed-free-edict1,pre-start systems,authored files/map,default controls,5schemas,inactive recording domain only',
          'existing engine-record allocation/raw team storage retirement remain declared host boundaries; actual team/entity C++ destructors/live players/callback payloads/concurrency/network serialization are unverified',
          'static lifetime roots and table pointer remain stale after retirement where actual code leaves them; never dereferenced; no arbitrary clearing claimed as engine teardown',
          'combined original data images not globally byte-compared; original executable integrity, explicit owners/inputs/guards and independent observation wires checked; no full SFM workflow claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,publication_sha256=result['publication_sha256'],protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
