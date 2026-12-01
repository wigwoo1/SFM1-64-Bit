"""Whole original middle/teamplay factory, real strtok and retirement gate.

Original files are read-only. All private outputs/copied providers go to D.
This is a reference gate, not an owned64 implementation or editor feature.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from verify_inherited_rules_owned import oracle as inherited_oracle,compare
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261130-native-inherited-accepted/verify-cx65k3ho/results.json'
PIN='50dab77e14b9fea4a61538db79cfbc0b566652d058889031c8ec7638a82d7b50'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    old,labels=inherited_oracle();starts=[next(offset for offset,name in labels if name==f'phase{i}.phase') for i in range(4)]+[len(old)]
    output=bytearray();outlabels=[]
    for phase in range(4):
        delta=len(output)-starts[phase]
        outlabels.extend((offset+delta,name) for offset,name in labels if starts[phase]<=offset<starts[phase+1]);output.extend(old[starts[phase]:starts[phase+1]])
        if phase in (1,2):outlabels.append((len(output),f'phase{phase}.middle_fields_and_factory_padding520'));output.extend(bytes(520))
        outlabels.append((len(output),f'phase{phase}.team_scores128'));output.extend(bytes(128));outlabels.append((len(output),f'phase{phase}.team_names512'));output.extend(bytes(512))
        outlabels.append((len(output),f'phase{phase}.team_count'));output.extend(struct.pack('<I',0));outlabels.append((len(output),f'phase{phase}.tokenizer_observed'));output.extend(struct.pack('<I',int(phase>0)))
    return bytes(output),outlabels

def main(parent):
    parent=parent.resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True);assert sha(PRIOR)==PIN
    prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543;guards.update({str(ROOT/p):h for p,h in deps.items()})
    def capture(p):
        p=p.resolve()
        if str(p) in guards:return
        guards[str(p)]=sha(p)
        if p.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
    for name in ('middle_rules_crt_test_fixture.h','middle_rules_reference_fixture.h','middle_rules_snapshot_test_fixture.h','middle_rules_tokenizer_observation_test_fixture.h','probe_middle_rules_reference.cpp','build_middle_rules_reference.cmd','verify_middle_rules_reference.py'):capture(ROOT/'work'/name)
    assert all(sha(p)==h for p,h in guards.items())
    image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'middle-reference.local.txt',[
        ('whole middle factory556',0x1023df00,0x1023df34),('whole middle constructor',0x1023de00,0x1023de54),
        ('whole team recount helper',0x1023d990,0x1023db18),('whole original strtok',0x103ec50e,0x103ec5cb),
        ('whole original strtok thread getter',0x103f71d4,0x103f71ee),('whole player lookup',0x10261520,0x1026155e),
        ('whole team-name lookup',0x1023d650,0x1023d69e),('whole bounded copy',0x10381bc0,0x10381be6),('whole CRT bounded copy',0x103f1da0,0x103f1ec4),
        ('whole shared deleting destructor',0x1023dec0,0x1023def7)])
    assert image.word(0x104da0bc+0x30)==0x1023dec0 and image.word(0x104da0bc+0x1bc)==0x1023d650
    assert image.string(0x104da0a4)==';' and image.string(0x104da348)=='Teamplay'
    def transfer(at,target):
        offset=image.offset(at);assert image.b[offset] in (0xe8,0xe9);assert at+5+struct.unpack_from('<i',image.b,offset+1)[0]==target
    for at,target in [(0x1023df2d,0x1023de00),(0x1023de04,0x1017aab0),(0x1023de4a,0x1023d990),(0x1023d9d1,0x103ec50e),(0x1023da71,0x10261520)]:transfer(at,target)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_middle_rules_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
    (run/'build-console.txt').write_text(p.stdout+p.stderr);log=(run/'build.log').read_text();assert p.returncode==0,(p.returncode,p.stdout,p.stderr,log);assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
    exe=run/'middle_rules_reference_x86.exe';verify_pe(exe,0x14c,0x10b)
    providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
    mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
    for name,contents in {'cfg/skill1.cfg':b'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':b'owned_observe listen-config\n','scripts/voicecommands.txt':b'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}.items():
        path=mount/name;path.write_bytes(contents);guards[str(path)]=sha(path)
    expected,labels=oracle();(run/'expected.bin').write_bytes(expected);(run/'wire-labels.json').write_text(json.dumps(labels,indent=2));runs=[]
    for repeat in range(2):
        output=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll'),str(output)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
        (run/f'run-{repeat}.stdout.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file',p.stdout;result=json.loads(lines[1]);assert result==dict(passed=True,factory_owner_bytes=556,voice_menus=1,voice_items=1,commands_dispatched=3,config_opens=2,recorder_calls=5,deferred_config_verified=True)
        compare(output,expected,labels);runs.append(dict(result=result,wire_sha256=sha(output)))
    assert all(sha(p)==h for p,h in guards.items())
    result=dict(status='PARTIALLY_VERIFIED_ORIGINAL_MIDDLE_RULES_LIFECYCLE',executable=str(exe),executable_sha256=sha(exe),warnings=0,spans=spans,runs=runs,wire_bytes=len(expected),expected_wire_sha256=sha(run/'expected.bin'),guarded_inputs=guards,
        verified=['whole actual556byte factory, constructor and intact team recount, inherited services, actual nested voice/base/owner deletion and control/global/serverCRT/engine retirement',
            'real strtok entry/input/return, whole512byte empty local copy, exact original thread continuation identity, all other532thread bytes preserved, actual lookup1 entry/return matches supplied null-edict clock input; no parser/player success replacement',
            'independent four-state prediction includes prior inherited state, all520extra owner bytes, all640global score/name bytes and count, tokenizer observation history; two repeats; all543editor dependencies unchanged'],
        limits=['default pre-start/maxClients1/null-edicts/empty team-list/mapempty/skill1/inactive-recorder/authored-file profile only','native64 middle layer and full derived rules/world/editor integration not implemented',
            'recording/file hardware slots0..2 remain active; slot3 observes tokenizer and player-lookup entry/return, then restores demo-writer observation; no active recording route is exercised',
            'original borrowed tokenizer continuation is historical stack identity after helper returns and is not dereferenced; general nonempty token/team/player behavior unverified'],editor_rebuilt=False)
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),wire_sha256=result['expected_wire_sha256']),indent=2))

if __name__=='__main__':main(Path(sys.argv[1]))
