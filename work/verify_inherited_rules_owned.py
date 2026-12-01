"""Four whole inherited-factory lifecycle observations vs independent native64 and oracle.

No original GUI, config or session writes. Private input copies/output stay on D.
This verifies only the accepted nondedicated pre-system-start fixture.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261130-inherited-rules-accepted/verify-h2uqxp1w/results.json'
PIN='0f391d1b8ee1686578a05f7396e8677c698053a0828a842316a7728e3aec0aca'

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def oracle():
    # Authored independent profile, not parsed from reference/native output.
    wire=bytearray();labels=[]
    def word(name,value):labels.append((len(wire),name));wire.extend(struct.pack('<I',value))
    def text(name,value):b=value.encode('ascii');word(name+'.length',len(b));labels.append((len(wire),name));wire.extend(b)
    callbacks=[['owned_observe','cfg-first'],['owned_observe','cfg-second','two words'],['owned_observe','listen-config']]
    hooks=['owned_observe cfg-first','owned_observe cfg-second "two words"','owned_observe cfg-second "two words"','owned_observe listen-config','owned_observe listen-config']
    defaults=[('skill','1',0x1000080),('servercfgfile','server.cfg',0),('lservercfgfile','listenserver.cfg',0),('nextlevel','',0x104)]
    bounds=[0]*21
    for i in (9,10,11,18,20):bounds[i]=0xffffffff
    bounds[14]=0x7f7fffff
    for phase in range(4):
        live=phase in (1,2);constructed=phase>0;controls_live=phase<3;tick=(0,1,2,2)[phase];pending=int(phase==1)
        prefix=f'phase{phase}.'
        w=lambda n,v:word(prefix+n,v)
        t=lambda n,v:text(prefix+n,v)
        w('phase',phase);w('owner.live',int(live))
        if live:w('owner.class',1);w('owner.next',0);t('owner.name','CGameRules');w('owner.reserved',0)
        w('current_rules',int(live));w('service.header',1);w('service.reserved',0);w('service.buffer',int(constructed));w('service.limit',int(constructed))
        for i,v in enumerate(bounds):w(f'bounds[{i}]',v)
        for name,v in [('systems.started',0),('systems.other_pending',1),('systems.per_frame_pending',int(constructed)),('systems.count',0),('systems.per_frame_count',0)]:w(name,v)
        w('global_system.stage',2 if phase==3 else 1);w('global_system.next',0);t('global_system.name','CGlobalState')
        for slot in range(5):w(f'queue[{slot}].tick',tick);w(f'queue[{slot}].pending',pending if slot==4 else 0);w(f'queue[{slot}].processing',0)
        w('pending.count',pending)
        if pending:w('pending.due',1);t('pending.text','exec listenserver.cfg')
        w('effective_skill',int(constructed));w('entries.count',int(live))
        if live:t('entry.name','skill.cfg');t('entry.map','');w('entry.state',1)
        for index,(name,value,flags) in enumerate(defaults):
            key=f'control[{index}].';t(key+'name',name);w(key+'registered',int(controls_live));w(key+'flags',flags);w(key+'string_live',int(controls_live));w(key+'capacity',len(value)+1);w(key+'float_bits',0x3f800000 if index==0 else 0);w(key+'integer',int(index==0))
            if controls_live:t(key+'text',value)
        w('voice.capacity',2 if live else 0);w('voice.grow',0);w('voice.count',int(live))
        if live:
            w('menu.capacity',1);w('menu.grow',0);w('menu.count',1);w('item.concept',0);w('item.show_subtitle',1);w('item.distance',0);labels.append((len(wire),prefix+'item.activity64'));wire.extend(b'owned_activity'+bytes(50))
        count=(0,2,3,3)[phase];observations=(0,3,5,5)[phase];w('callbacks.count',count)
        for i,row in enumerate(callbacks[:count]):w(f'callback[{i}].argc',len(row));[t(f'callback[{i}].arg[{j}]',arg) for j,arg in enumerate(row)]
        w('hooks.count',observations)
        for i,value in enumerate(hooks[:observations]):t(f'hook[{i}]',value)
        w('config_reads',(0,1,2,2)[phase])
    return bytes(wire),labels

def compare(path,expected,labels):
    actual=path.read_bytes()
    if actual!=expected:
        at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
        label=next((name for offset,name in reversed(labels) if offset<=at),'header')
        raise AssertionError(dict(file=str(path),first_difference=at,field=label,actual_size=len(actual),expected_size=len(expected),actual_hex=actual[max(0,at-8):at+24].hex(),expected_hex=expected[max(0,at-8):at+24].hex()))

def main(parent):
    parent=parent.resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
    assert sha(PRIOR)==PIN
    prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    guards.update({str(ROOT/p):h for p,h in deps.items()})
    def capture(p):
        p=p.resolve()
        if str(p) in guards:return
        guards[str(p)]=sha(p)
        if p.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
    for name in ('source_inherited_rules_candidate.h','inherited_rules_snapshot_test_fixture.h','probe_inherited_rules_reference.cpp','probe_inherited_rules_owned.cpp','build_inherited_rules_reference.cmd','build_inherited_rules_owned.cmd','verify_inherited_rules_owned.py'):capture(ROOT/'work'/name)
    assert all(sha(p)==h for p,h in guards.items())
    builds={};executables={}
    for name,arch in [('reference','x86'),('owned','x64')]:
        dest=run/name;dest.mkdir();p=subprocess.run(['cmd','/c',str(ROOT/f'work/build_inherited_rules_{name}.cmd'),str(dest)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
        (dest/'build-console.txt').write_text(p.stdout+p.stderr);log=(dest/'build.log').read_text();assert p.returncode==0,(p.returncode,p.stdout,p.stderr,log)
        assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I),log
        exe=dest/f'inherited_rules_{name}_{arch}.exe';verify_pe(exe,0x14c if arch=='x86' else 0x8664,0x10b if arch=='x86' else 0x20b)
        imports=subprocess.run([str(DUMP),'/imports',str(exe)],capture_output=True,text=True,check=True,creationflags=subprocess.CREATE_NO_WINDOW).stdout;(dest/'imports.txt').write_text(imports)
        dlls=sorted(set(re.findall(r'^\s+(\S+\.dll)\s*$',imports,re.M|re.I)));assert [d.lower() for d in dlls]==['kernel32.dll'],dlls
        builds[name]=dict(executable=str(exe),sha256=sha(exe),warnings=0,direct_imports=dlls);executables[name]=exe
    providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
    mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
    for name,contents in {'cfg/skill1.cfg':b'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':b'owned_observe listen-config\n','scripts/voicecommands.txt':b'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}.items():
        path=mount/name;path.write_bytes(contents);guards[str(path)]=sha(path)
    expected,labels=oracle();(run/'expected.bin').write_bytes(expected);(run/'wire-labels.json').write_text(json.dumps(labels,indent=2));runs=[]
    for repeat in range(2):
        for name in ('reference','owned'):
            output=run/name/f'states-{repeat}.bin'
            args=[str(executables[name]),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll'),str(output)] if name=='reference' else [str(executables[name]),'-','-',str(mount),str(output)]
            p=subprocess.run(args,cwd=run/name,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
            (run/name/f'run-{repeat}.stdout.txt').write_text(p.stdout);(run/name/f'run-{repeat}.stderr.txt').write_text(p.stderr)
            assert p.returncode==0,(name,p.returncode,p.stdout,p.stderr)
            lines=p.stdout.splitlines()
            if name=='reference':
                assert len(lines)==2 and lines[0]=='Executing listen server config file',p.stdout
                result=json.loads(lines[1]);assert result==dict(passed=True,factory_owner_bytes=36,voice_menus=1,voice_items=1,commands_dispatched=3,config_opens=2,recorder_calls=5,deferred_config_verified=True)
            else:
                assert len(lines)==1,p.stdout;result=json.loads(lines[0]);assert result==dict(passed=True,snapshots=4,commands_dispatched=3,recorder_calls=5,config_opens=2,native_voice_allocations_retired=2)
            compare(output,expected,labels);runs.append(dict(target=name,repeat=repeat,result=result,wire_sha256=sha(output)))
    assert all(sha(p)==h for p,h in guards.items())
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_INHERITED_RULES_LIFECYCLE',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,expected_wire_sha256=sha(run/'expected.bin'),wire_bytes=len(expected),snapshots_per_run=4,guarded_inputs=guards,prior_receipt=str(PRIOR),prior_sha256=PIN,
        verified=['actual whole x86 factory and deleting destructor; retained original service, exact36byte owner, nested voice, queue, client, console, parser, recorder and cleanup checks',
            'independent native64 factory/lifetime reuses frozen typed skill/config/voice/base root components; fullwidth owners and file I/O; no original runtime inputs',
            'four independently predicted observations compare actual root/publication/buffer/bounds/system heads, all5queue tick/pending states, pending text, processed skill entry, controls, meaningful voice fields, callback/hook history, read count and retirement',
            'guarded native voice allocations, retired poison, unused outer slot, separate module/control cleanup, original/preexisting source/543editor dependency hashes unchanged'],
        unverified=['started-system and full world/editor integration','alternate dedicated state, nondefault controls/map/skill, config/voice failure behavior and active recording','full original object/image/collection representation in the independent native model; physical native layout intentionally differs','complete SFM functionality and interactive/visual parity'],editor_rebuilt=False,editor_dependencies_unchanged=543)
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,expected_wire_sha256=result['expected_wire_sha256']),indent=2))

if __name__=='__main__':main(Path(sys.argv[1]))
