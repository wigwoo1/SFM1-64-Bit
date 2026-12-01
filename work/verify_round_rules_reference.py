"""Whole original round constructor on explicitly supplied cleared storage.

Original files are read-only. All private outputs/copied providers go to D.
This is a reference gate, not an owned64 implementation or editor feature.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from verify_inherited_rules_owned import oracle as inherited_oracle,compare
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from audit_source_inline_numbering import DUMP
from pe_image import Image

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261130-round-state-table-strict/verify-5ej4ygal/results.json'
PIN='6db85c48f9316a9694892dd89f8c4cd5492d7cd607f34930004f0e1b372a67f6'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def extra_fields():
    data=bytearray(0x90c-36)
    def word(at,v):struct.pack_into('<I',data,at-36,v)
    for at in (0x238,0x244,0x248,0x250):word(at,0xffffffff)
    word(0x22c,1);word(0x23c,0x3dcccccd);word(0x304,1)
    for base in (0x274,0x3c4):
        for i in range(32):word(base+4*i,0xbf800000)
    for at in (0x318,0x450,0x454):word(at,0xbf800000)
    for at in (0x241,0x242,0x243,0x254):data[at-36]=1
    return bytes(data)

def oracle():
    old,labels=inherited_oracle();starts=[next(offset for offset,name in labels if name==f'phase{i}.phase') for i in range(4)]+[len(old)]
    output=bytearray();outlabels=[]
    for phase in range(4):
        delta=len(output)-starts[phase]
        outlabels.extend((offset+delta,name) for offset,name in labels if starts[phase]<=offset<starts[phase+1]);output.extend(old[starts[phase]:starts[phase+1]])
        if phase in (1,2):outlabels.append((len(output),f'phase{phase}.all_round_fields_and_supplied_padding'));output.extend(extra_fields())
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
    for name in ('middle_rules_crt_test_fixture.h','round_rules_reference_fixture.h','round_rules_snapshot_test_fixture.h','round_rules_tokenizer_observation_test_fixture.h','probe_round_rules_reference.cpp','build_round_rules_reference.cmd','verify_round_rules_reference.py'):capture(ROOT/'work'/name)
    assert all(sha(p)==h for p,h in guards.items())
    image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'middle-reference.local.txt',[
        ('whole final factory storage provenance',0x102ffe30,0x102ffe64),('whole round constructor',0x102465e0,0x102468c9),('whole round deleting destructor',0x10246950,0x10246992),('whole PREGAME entry',0x10240f50,0x10240f72),('whole event reset',0x102446c0,0x1024475f),('whole reset flags',0x102420b0,0x10242176),('state lookup',0x10245c20,0x1024615d),('debug control initializer',0x10423b70,0x10423b9a),('debug control cleanup',0x104368b0,0x104368ba),('restart control initializer',0x10423940,0x10423965),('restart control cleanup',0x10436820,0x1043682a),('whole middle constructor',0x1023de00,0x1023de54),
        ('whole team recount helper',0x1023d990,0x1023db18),('whole original strtok',0x103ec50e,0x103ec5cb),
        ('whole original strtok thread getter',0x103f71d4,0x103f71ee),('whole player lookup',0x10261520,0x1026155e),
        ('whole team-name lookup',0x1023d650,0x1023d69e),('whole bounded copy',0x10381bc0,0x10381be6),('whole CRT bounded copy',0x103f1da0,0x103f1ec4),
        ('whole shared deleting destructor',0x1023dec0,0x1023def7)])
    assert image.word(0x104da0bc+0x30)==0x1023dec0 and image.word(0x104da0bc+0x1bc)==0x1023d650
    assert image.string(0x104da0a4)==';' and image.string(0x104da348)=='Teamplay'
    assert struct.unpack_from('<Q',image.b,image.offset(0x104457f0))[0]==0x3fb999999999999a
    assert image.word(0x104db5d4+0x30)==0x10246950
    assert image.word(0x102ffe3e)==0x90c and image.word(0x102ffe45)==0x90c
    diagnostic=imported_service(Image(GAME/'bin/engine.dll'),0x1031a4d4)
    assert diagnostic==dict(module='tier0.dll',symbol='?DevMsg@@YAXPBDZZ',iat_va='0x1031a4d4')
    def transfer(at,target):
        offset=image.offset(at);assert image.b[offset] in (0xe8,0xe9);assert at+5+struct.unpack_from('<i',image.b,offset+1)[0]==target
    for at,target in [(0x1023df2d,0x1023de00),(0x1023de04,0x1017aab0),(0x1023de4a,0x1023d990),(0x1023d9d1,0x103ec50e),(0x1023da71,0x10261520)]:transfer(at,target)
    p=subprocess.run(['cmd','/c',str(ROOT/'work/build_round_rules_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
    (run/'build-console.txt').write_text(p.stdout+p.stderr);log=(run/'build.log').read_text();assert p.returncode==0,(p.returncode,p.stdout,p.stderr,log);assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
    exe=run/'round_rules_reference_x86.exe';verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout
    (run/'imports.local.txt').write_text(imports);dlls=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [d.lower() for d in dlls]==['kernel32.dll']
    providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
    mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
    for name,contents in {'cfg/skill1.cfg':b'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':b'owned_observe listen-config\n','scripts/voicecommands.txt':b'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}.items():
        path=mount/name;path.write_bytes(contents);guards[str(path)]=sha(path)
    golden=run/'round-extra.bin';golden.write_bytes(extra_fields());guards[str(golden)]=sha(golden);expected,labels=oracle();(run/'expected.bin').write_bytes(expected);(run/'wire-labels.json').write_text(json.dumps(labels,indent=2));runs=[]
    for repeat in range(2):
        output=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll'),str(output),str(golden)],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
        (run/f'run-{repeat}.stdout.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file',p.stdout;result=json.loads(lines[1]);assert result==dict(passed=True,supplied_owner_bytes=2316,voice_menus=1,voice_items=1,commands_dispatched=3,config_opens=2,recorder_calls=5,deferred_config_verified=True)
        compare(output,expected,labels);runs.append(dict(result=result,wire_sha256=sha(output)))
    assert all(sha(p)==h for p,h in guards.items())
    result=dict(status='PARTIALLY_VERIFIED_ORIGINAL_ROUND_CONSTRUCTOR_PROFILE',executable=str(exe),executable_sha256=sha(exe),warnings=0,direct_imports=dlls,diagnostic_import=diagnostic,spans=spans,runs=runs,wire_bytes=len(expected),expected_wire_sha256=sha(run/'expected.bin'),guarded_inputs=guards,editor_dependencies_unchanged=543,
        verified=['whole round constructor, genuine empty event service, original deleting destructor, accepted inherited config/voice/queue/CRT lifetime','resume-only original PREGAME entry/return with actual owner and rounded double0.1 deadline; original event-create arguments/NULL return; reset-flags entry/return','all supplied owner bytes36..2315 independently predicted; code/borrowed-clock/nested-memory guards and existing full inherited snapshots retained; no next constructor code executed'],
        limits=['reference-only; supplied cleared0x90c storage matches final factory size but final factory/CTF constructor is not executed','pre-start/null-edict/empty-team-list/mapempty/clockzero/default-control/empty-event-manager/inactive-recorder/authored-file profile only','native64 round layer, positive event-service composition and full application remain unverified'],editor_rebuilt=False)
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=sha(exe),wire_sha256=result['expected_wire_sha256']),indent=2))

if __name__=='__main__':main(Path(sys.argv[1]))
