"""Genuine exec callback, real isolated file read, synchronous nested dispatch."""
import hashlib,json,re,subprocess,sys,tempfile,shutil
from pathlib import Path
from audit_skill_config_command_pipeline import audit,GAME
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent.parent
PRIOR=Path('D:/SFM64-development-tests/20261130-native-skill-helper/verify-a7b3buxw/results.json')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 parent=Path(sys.argv[1]).resolve();assert parent.is_relative_to(Path('D:/SFM64-development-tests').resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)=='cb78f4bb23b5c0186910c3111f5aea43c85090406b0783ac74d757b7f67ef023'
 prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=sha(PRIOR)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 guards.update({str(ROOT/p):h for p,h in deps.items()})
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.h','.cpp'):
   for name in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/name)
 for name in ('probe_inherited_rules_construction.cpp','build_inherited_rules_construction.cmd','verify_inherited_rules_construction.py','inherited_rules_reference_fixture.h'):capture(ROOT/'work'/name)
 assert all(sha(p)==h for p,h in guards.items())
 audit(run/'static')
 engine,spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'executor-services.local.txt',[
 ('whole command constructor with arguments',0x1024e780,0x1024e819),('whole command invoke',0x1024e8c0,0x1024e8ff),('whole command base destructor',0x1024e8b0,0x1024e8b7),('whole command tokenizer init',0x1024f390,0x1024f3ca),('whole tokenizer',0x1024f6f0,0x1024f879),('whole dispatcher',0x10144a00,0x10144d4a),('whole engine registration',0x101ce440,0x101ce45b),('whole engine unregistration',0x101ce460,0x101ce46f),('whole manager init',0x100832e0,0x10083394),('whole manager shutdown',0x10083730,0x10083767),('whole derived client constructor',0x100929b0,0x10092c4d),('whole derived destructor',0x10092890,0x10092979),('whole base constructor',0x1005b780,0x1005b99f),('whole base destructor',0x1005b680,0x1005b6d9),('whole nested pool constructor',0x10256290,0x10256303),('whole pool growth',0x102561b0,0x10256239),('whole timestamp initializer',0x101b1b50,0x101b1b60),('whole address type setter',0x1025c920,0x1025c92c),('whole address value setter',0x1025ca50,0x1025ca5f),('whole address port setter',0x1025ca80,0x1025ca91),('whole embedded buffer constructor',0x10143970,0x1014398e),('whole split getter',0x10083550,0x100835a7),('whole split setter',0x100835b0,0x10083663),('whole flag setter',0x10083670,0x100836dd),('whole TLS init',0x10307560,0x1030757e),('whole TLS cleanup',0x10314d90,0x10314d9b),('whole begin processing',0x1025ffe0,0x10260011),('whole dequeue',0x10260950,0x102609c1),('whole finish processing',0x102609d0,0x10260aae),('whole tokenizer reset',0x1024e630,0x1024e63b)])
 queued_receipt=Path('D:/SFM64-development-tests/20261130-ordinary-queued-final/verify-1mzoq_q7/results.json')
 assert sha(queued_receipt)=='f399a5df868bfcf5bb90896cac6c7361a376bb6773d664d949c37a63cb3d31e3'
 queued=json.loads(queued_receipt.read_text());guards.update(queued['guarded_inputs']);guards[str(queued_receipt)]=sha(queued_receipt)
 _,recorder_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'recorder.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in queued['recorder_spans']])
 _,reader_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'reader.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in json.loads(Path('D:/SFM64-development-tests/20261130-exec-command-composition/verify-wp8x0mg1/results.json').read_text())['reader_spans']])
 _,extra_spans=verify_installed_ranges(GAME/'bin/engine.dll',run/'extra.local.txt',[('whole exec cleanup',0x10316fd0,0x10316fda),('whole format helper',0x10250800,0x1025082c)])
 from verify_entity_list_initialize import imported_service
 assert imported_service(engine,0x1031a484)['symbol']=='?ConMsg@@YAXPBDZZ' and imported_service(engine,0x1031a690)['symbol']=='ConDMsg'
 assert engine.string(0x10350510)=='{%s}cfg/%s' and engine.string(0x10334964)=='*'
 _,server_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'server.local.txt',[(r['name'],int(r['start'],16),int(r['end_exclusive'],16)) for r in prior['server_spans']])
 _,skill_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'skill.local.txt',[('whole base constructor',0x10150b60,0x10150b9e),('whole per-frame system constructor',0x101639f0,0x10163a31),('whole skill control initializer',0x1041d5d0,0x1041d5f5),('whole skill cleanup',0x10433fc0,0x10433fca),('whole skill reference validity',0x10386790,0x1038679c)])
 from audit_server_voice_files import audit_voice
 voice_spans,voice_inventory=audit_voice(run)
 from audit_inherited_rules_services import audit as audit_inherited
 inherited_inventory=audit_inherited(run)
 _,factory_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'factory.local.txt',[
 ('whole actual inherited factory',0x1017abf0,0x1017ac1e),('whole scalar deleting destructor',0x1023dec0,0x1023def7),('whole nested storage retirement',0x1019d7e0,0x1019d83f)])
 from pe_image import Image
 provider=Image(GAME/'bin/vstdlib.dll');assert provider.word(0x10023754+15*4)==0x10001cd0
 _,lookup_spans=verify_installed_ranges(GAME/'bin/vstdlib.dll',run/'lookup.local.txt',[('whole mutable FindVar filter',0x10001cd0,0x10001d03)])
 assert engine.word(0x103ffa9c)==0x103ffaa0 and engine.word(0x103ffaa0)==0x1033389c
 assert [engine.word(0x1033389c+o) for o in (0x14,0x18,0x3c)]==[0x10083550,0x100835b0,0x10083670]
 p=subprocess.run(['cmd','/c',str(ROOT/'work/build_inherited_rules_construction.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert p.returncode==0,(p.stdout,p.stderr)
 log=(run/'build.log').read_text();assert not re.search(r'\b(?:warning|error) [A-Z]+\d+',log,re.I)
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  source=GAME/'bin'/name;guards[str(source)]=sha(source);shutil.copy2(source,providers/name);guards[str(providers/name)]=sha(source)
 mount=run/'files';(mount/'cfg').mkdir(parents=True);cfg=mount/'cfg/skill1.cfg'
 cfg.write_bytes(b'owned_observe cfg-first\nowned_observe cfg-second "two words"\n');guards[str(cfg)]=sha(cfg)
 listen=mount/'cfg/listenserver.cfg';listen.write_bytes(b'owned_observe listen-config\n');guards[str(listen)]=sha(listen)
 (mount/'scripts').mkdir();voice=mount/'scripts/voicecommands.txt';voice.write_bytes(b'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n');guards[str(voice)]=sha(voice)
 exe=run/'inherited_rules_construction_x86.exe';runs=[]
 for i in range(2):
  p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll')],cwd=run,capture_output=True,text=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
  (run/f'run-{i}.stdout.txt').write_text(p.stdout);(run/f'run-{i}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file',p.stdout
  result=json.loads(lines[1]);assert result==dict(passed=True,factory_owner_bytes=36,voice_menus=1,voice_items=1,commands_dispatched=3,config_opens=2,recorder_calls=5,deferred_config_verified=True);runs.append(result)
 assert all(sha(p)==h for p,h in guards.items())
 result=dict(status='PARTIALLY_VERIFIED_REAL_INHERITED_RULES_CONSTRUCTION',executable=str(exe),executable_sha256=sha(exe),warnings=0,runs=runs,
  guarded_inputs=guards,spans=spans,recorder_spans=recorder_spans,reader_spans=reader_spans,server_spans=server_spans,skill_spans=skill_spans,voice_spans=voice_spans,inherited_inventory=inherited_inventory,factory_spans=factory_spans,extra_spans=extra_spans,lookup_spans=lookup_spans,
  verified=['whole original36byte factory/constructor with real base/global/registered controls/skill executor and real parsed authored voice data; actual scalar deleting destructor frees nested voice then base and owner',
 'genuine nondedicated state selects defaultlistenserver.cfg and leaves one pending command after synchronous skill1.cfg; next executor pass drains the authored deferred config',
 'all36owner bytes stable after construction, exact outer/inner voice controls/content/unused capacity, nextlevel cleared, exact callbacks/recording text and client/command/TLS/recorder state; cleanup balances all guarded allocations',
 'private isolated filesystem root and unchanged authored files; all543editor dependencies unchanged'],
  unverified=['native64 whole inherited construction','started-system/world/editor integration, alternate dedicated/config branches','full independent combined state/image oracle, general voice/config failures'],
  boundary='atexit registration captured exactly as accepted lifecycle fixture; actual captured cleanup executes')
 (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),executable=str(exe),executable_sha256=sha(exe)),indent=2))
if __name__=='__main__':main()
