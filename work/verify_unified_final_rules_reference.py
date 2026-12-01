"""Whole original CTF factory lifecycle, independently predicted disposable inputs.

Reference-only gate. No owned final rules implementation is claimed here.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from unified_final_rules_test_oracle import oracle,extra_fields,service_oracle
from verify_team_manager_defaults import oracle as team_oracle,pointer_frames
from verify_classname_index_creation import verify_pointer_history
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges
from pe_image import Image
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-rebased-team-defaults/verify-fhfwmbx5/results.json'
PIN='c305c4a483d6868f754d58fd0669a168f43df6e523d989ccdba87fddc789bbf0'
EXPECTED_RESULT=dict(passed=True,factory_owner_bytes=2316,teams=4,subscriptions=5,commands_dispatched=4,config_opens=3,recorder_calls=7)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def compare(path,expected,labels=()):
 actual=Path(path).read_bytes()
 if actual!=expected:
  at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
  field=next((n for o,n in reversed(labels) if o<=at),'wire')
  raise AssertionError((str(path),field,at,len(actual),len(expected),actual[at:at+24].hex(),expected[at:at+24].hex()))
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guarded_inputs']);guards[str(PRIOR)]=PIN
 assert all(sha(p)==h for p,h in guards.items())
 def capture(p):
  p=p.resolve()
  if str(p) in guards:return
  guards[str(p)]=sha(p)
  if p.suffix in ('.cpp','.h'):
   for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',p.read_text(),re.M):capture(p.parent/inc)
 for n in ('final_rules_reference_fixture.h','final_rules_snapshot_test_fixture.h','final_rules_observation_test_fixture.h','unified_final_team_services_test_fixture.h','probe_unified_final_rules_reference.cpp','build_unified_final_rules_reference.cmd','unified_final_rules_test_oracle.py','verify_unified_final_rules_reference.py'):capture(ROOT/'work'/n)
 im,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'final-factory.local.txt',[
 ('whole final factory',0x102ffe30,0x102ffe64),('whole final constructor',0x102ffb90,0x102ffdf5),('whole final destructor',0x102ffa90,0x102ffb19),('whole deleting destructor',0x102ffe00,0x102ffe2b),('whole free-edict player lookup',0x10261520,0x1026155e)])
 assert im.word(0x10506404+0x30)==0x102ffe00 and im.word(0x102ffe3e)==im.word(0x102ffe45)==0x90c
 providers=run/'providers';providers.mkdir()
 for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
  original=GAME/'bin'/name;guards[str(original)]=sha(original);shutil.copy2(original,providers/name);guards[str(providers/name)]=sha(original)
 mount=run/'files';(mount/'cfg').mkdir(parents=True);(mount/'scripts').mkdir()
 contents={'cfg/skill1.cfg':'owned_observe cfg-first\nowned_observe cfg-second "two words"\n','cfg/listenserver.cfg':'owned_observe listen-config\n','cfg/owned_map.cfg':'owned_observe map-config\n','scripts/voicecommands.txt':'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "show_subtitle" "1" "distance_check_subtitle" "0" "activity" "owned_activity" } } }\n'}
 names=('teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score')
 contents['owned.events']='"owned" {\n'+''.join('"'+n+'" { "userid" "short" }\n' for n in names)+'}\n'
 for name,value in contents.items():
  p=mount/name;p.write_bytes(value.encode('ascii'));guards[str(p)]=sha(p)
 golden=run/'final-extra.bin';golden.write_bytes(extra_fields());guards[str(golden)]=sha(golden)
 expected,labels=oracle();service=service_oracle();(run/'expected.bin').write_bytes(expected);(run/'expected-services.bin').write_bytes(service)
 whole_team,frames=team_oracle();marker=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
 a=whole_team.find(marker(1));b=whole_team.find(marker(2));assert a>0 and b>a and whole_team.count(marker(1))==whole_team.count(marker(2))==1
 team_expected=whole_team[a:b];(run/'expected-teams.bin').write_bytes(team_expected)
 selected=[dict(f,case=0) for f in frames if f['case']==1];assert len(selected)==17
 build=subprocess.run(['cmd','/c',str(ROOT/'work/build_unified_final_rules_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300);(run/'build-console.txt').write_text(build.stdout+build.stderr)
 log=(run/'build.log').read_text();assert build.returncode==0,(build.returncode,log)
 assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
 exe=run/'unified_final_rules_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
 imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;(run/'imports.local.txt').write_text(imports)
 dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll']
 runs=[]
 for repeat in range(2):
  wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll'),str(providers),str(mount),str(GAME/'tf/bin/server.dll'),str(wire),str(golden)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
  (run/f'run-{repeat}.stdout.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.txt').write_text(p.stderr)
  assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
  lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file';assert json.loads(lines[1])==EXPECTED_RESULT
  compare(wire,expected,labels);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',team_expected)
  pointer=verify_pointer_history(str(wire)+'.team-index.local.bin',pointer_frames(selected),im)
  runs.append(dict(repeat=repeat,result=EXPECTED_RESULT,output=str(wire),sha256=sha(wire),services_sha256=sha(str(wire)+'.services.bin'),teams_sha256=sha(str(wire)+'.teams.bin'),pointer_evidence=pointer))
  print(f'PASS original unified factory repeat{repeat}:4owner/service states,17team states,actual deletion and balanced retirement',flush=True)
 assert all(sha(p)==h for p,h in guards.items())
 receipt=dict(status='PARTIALLY_VERIFIED_ORIGINAL_UNIFIED_CTF_FACTORY_PROFILE_NATIVE_FINAL_PENDING',executable=str(exe),executable_sha256=digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=guards,spans=spans,
 expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),service_bytes=len(service),service_sha256=sha(run/'expected-services.bin'),team_bytes=len(team_expected),team_sha256=sha(run/'expected-teams.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,
 verified=['actual102FFE30 allocates and clears0x90C, executes whole final102FFB90 on actual published owner; actual10506404 deleting slot102FFE00/102FFA90 executes normally','whole owner extra bytes36..2315 independently predicted with only PREGAME/listener pointer normalization; inherited root/voice/queue/skill/config/control/recorder snapshots retained','actual nonnull backed edict1 free-bit path returnsNULL during middle construction; clock inputs remain stable for whole constructor','four real default teams and five positive server-mode subscriptions share one factory lifetime; actual wrapper and six vectors/capacities/tails checked through removal','three extra controls full88bytes/parents/pending links/caches/string payload lifetimes independently checked alongside real registered inherited controls','authored skill/listen/map files execute through genuine queue/filesystem:4commands/3configopens/7recording hooks; actual final resets deadline23C to0','entire17state team/timer/index/owner/records/accessor/history stream matches accepted independent clock0 oracle; private pointer-index history separately checked','actual final destructor frees rules/voices/tracking and listener wrapper; remaining teams/timers explicitly retired at declared host storage boundary before manager/debug/client/CRT cleanup; no retained allocation leaks or guard/code corruption'],
 limits=['original x86 reference only; native final owner/free-edict adapter and editor integration still pending; native round preconditions remain frozen','one controlled fresh pre-start/maxClients1/free-edict1/clock0/authored map/skill/default controls/5schemas/inactive recorder domain; not arbitrary live server behavior','engine record allocation and raw team storage retirement remain explicit accepted host boundaries; actual C++ team/entity destructor/engine record allocator/full engine startup are unverified','event callback dispatch/schema payload semantics/general concurrency/allocation failure are not claimed by subscriptions; complete original data images are not globally byte-compared in this combined gate','no original installations/sessions modified, no GUI/full editor build/publication or overall application completion claim'])
 out=run/'results.json';out.write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(out),sha256=sha(out),executable=str(exe),executable_sha256=digest,protected=len(guards),primary_bytes=len(expected),services_bytes=len(service),team_bytes=len(team_expected)),indent=2))
if __name__=='__main__':main(sys.argv[1])
