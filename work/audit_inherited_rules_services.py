"""Complete caller/helper evidence; unresolved engine/file services stay unclaimed."""
import json,hashlib
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service

GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')

def audit(directory):
    server,ss=verify_installed_ranges(GAME/'tf/bin/server.dll',directory/'inherited-server.local.txt',[
        ('whole inherited constructor',0x1017aab0,0x1017abb9),
        ('whole skill config helper',0x10150790,0x1015087c),
        ('whole voice commands loader',0x1017a8a0,0x1017aaaf),
        ('whole skill getter',0x10150950,0x10150956),
        ('whole skill setter',0x10150960,0x1015099a),
        ('whole base skill change no-op',0x10325e30,0x10325e33),
        ('whole server config control initializer',0x1041cd60,0x1041cd82),
        ('whole listen config control initializer',0x1041cd90,0x1041cdb2),
        ('whole nextlevel control initializer',0x1041f060,0x1041f08a),
        ('server config control cleanup',0x10433cb0,0x10433cba),
        ('listen config control cleanup',0x10433cc0,0x10433cca),
        ('nextlevel control cleanup',0x104349c0,0x104349ca),
        ('whole secondary string-setter wrapper',0x103866d0,0x103866de),
        ('whole control reference validity test',0x10386790,0x1038679c)])
    engine,es=verify_installed_ranges(GAME/'bin/engine.dll',directory/'inherited-engine.local.txt',[
        ('actual engine interface registration',0x1030c010,0x1030c025),
        ('actual engine interface factory',0x1012a190,0x1012a196),
        ('whole engine dedicated-byte getter',0x1012b040,0x1012b046),
        ('whole server-command admission wrapper',0x1012a980,0x1012a9dd),
        ('whole server-command execution trampoline',0x101e5570,0x101e5575)])
    strings={hex(p):server.string(p) for p in (0x10496818,0x104967fc,0x104ab558,0x104ab53c,0x10466374,0x1045d990,0x104ab474,0x104ab45c,0x10449c38,0x104ab568,0x10494098,0x104940a8,0x104940b4,0x104940c4,0x104abac0)}
    assert strings['0x10496818']=='skill.cfg' and strings['0x104967fc']=='exec skill%d.cfg\n'
    assert strings['0x104ab558']=='VoiceCommands' and strings['0x104ab53c']=='scripts/voicecommands.txt'
    assert strings['0x10494098']=='servercfgfile' and strings['0x104940a8']=='server.cfg'
    assert strings['0x104940b4']=='lservercfgfile' and strings['0x104940c4']=='listenserver.cfg'
    assert strings['0x104abac0']=='nextlevel'
    for vt in (0x1049683c,0x104ab5cc):
        assert [server.word(vt+n) for n in (0xbc,0xc0,0xc4)]==[0x10150950,0x10325e30,0x10150960]
    assert engine.string(0x1034bb28)=='VEngineServer022' and engine.word(0x1030c011)==0x1034bb28 and engine.word(0x1030c016)==0x1012a190
    assert engine.word(0x1012a191)==0x10402a1c
    vt=engine.word(0x10402a1c)
    assert [engine.word(vt+n) for n in (8,0x94,0x98)]==[0x1012b040,0x1012a980,0x101e5570]
    imports=[imported_service(server,p) for p in (0x1043c234,0x1043c244)]
    assert [(i['module'],i['symbol']) for i in imports]==[('tier0.dll','Warning'),('tier0.dll','Msg')]
    controls=[]
    for primary,init,cleanup,name in [(0x106356a8,0x1041cd60,0x10433cb0,'servercfgfile'),(0x10635700,0x1041cd90,0x10433cc0,'lservercfgfile'),(0x1063aee0,0x1041f060,0x104349c0,'nextlevel')]:
        cells=[hex(p) for p in range(0x1043c2ac,0x1043f560,4) if server.word(p)==init]
        assert len(cells)==1
        controls.append(dict(primary=hex(primary),secondary=hex(primary+24),initializer=hex(init),cleanup=hex(cleanup),name=name,crt_table_cells=cells,runtime='UNVERIFIED for these specific controls'))
    calls={s['name']:[r for r in s['instructions'] if 'call ' in r['instruction'] or 'jmp ' in r['instruction']] for s in ss+es}
    result=dict(status='VERIFIED COMPLETE STATIC INHERITED-SERVICE INVENTORY; FULL CONSTRUCTOR RUNTIME UNVERIFIED',server_sha256=hashlib.sha256((GAME/'tf/bin/server.dll').read_bytes()).hexdigest(),engine_sha256=hashlib.sha256((GAME/'bin/engine.dll').read_bytes()).hexdigest(),server_spans=ss,engine_spans=es,strings=strings,imports=imports,controls=controls,call_inventory=calls,findings=[
        'Skill getter/setter virtuals BC/C4 and change callback C0 are identical in genuine base and next inherited tables. Setter clamps signed input1..3 and invokes actual no-op change callback only after a different effective value is stored. Skill global106383BC is independent of the object.',
        '10150790 does not merely queue a command: it formats exec skill%d.cfg, calls engine virtual94, then calls virtual98. Actual022 interface targets establish command admission1012A980 ->10144440 for valid terminators and execution101E5570 ->10144D50. Queue and execution bodies/preconditions remain UNVERIFIED; do not fake either success or execute against original config files.',
        '1017AAB0 uses genuine config controls106356A8/10635700 and secondary nextlevel1063AEF8=primary1063AEE0+18. The secondary string-setter wrapper tail-dispatches parent primary virtual30; no string setter or control initialization is claimed executed by this static inventory.',
        '1017A8A0 loads scripts/voicecommands.txt under GAME into VoiceCommands KeyValues and iterates concept/show_subtitle/distance_check_subtitle/activity fields, nested owned vectors and diagnostics. No positive file traversal, concept resolution, vector ownership or loader destruction is claimed executed yet.',
        'Full inherited constructor, ConVar runtime, engine command queue/execution, formatting and voice parser/vector composition remain prerequisites. Do not call a non-null base rules global proof of completed derived state.'])
    (directory/'inherited-service-inventory.local.json').write_text(json.dumps(result,indent=2)+'\n')
    return result
