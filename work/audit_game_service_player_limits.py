"""Static proof of installed game-client binding and constant player limits.

No DLL loads, code execution or production changes. Private evidence on D only.
"""
import json,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_map_entry_caller_invariants import ROOT,TEST,sha
from verify_sliding_door_spawn import verify_installed_ranges
PRIOR=TEST/'20261203-map-entry-tracking-admission2/audit-m0eoccau/results.json'
PIN='833a559d88aa9182c1e36a3195698301501939b2feae5a981647a197f9d7472d'
ENGINE=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers/engine.dll'
SERVER=TEST/'20261201-public-rules-creation-accepted/verify-kjixosgy/inputs/server.dll'
def import_at(im,slot):
 pe=im.u32(60);opt=pe+24;desc=im.offset(im.base+im.u32(opt+104));found=[]
 while im.u32(desc+12):
  name=im.string(im.base+im.u32(desc+12));ilt=im.u32(desc) or im.u32(desc+16);iat=im.u32(desc+16);i=0
  while (hint:=im.word(im.base+ilt+i*4)):
   if im.base+iat+i*4==slot:
    assert not hint&0x80000000;found.append((name,im.string(im.base+hint+2)))
   i+=1
  desc+=20
 assert len(found)==1;return found[0]
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8250
 guard[str(PRIOR)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 for p,h in guard.items():assert sha(p)==h,p
 assert str(ENGINE) in guard and str(SERVER).replace('/','\\') in guard or str(SERVER) in guard
 im,er=verify_installed_ranges(ENGINE,run/'engine-binding.local.txt',[
  ('whole game module acquisition and interface publication',0x101caca0,0x101caee2),
  ('whole normal game module unload and borrowed alias clearing',0x101cb4a0,0x101cb4d5),
  ('whole unload trampoline',0x101705c0,0x101705c9),
  ('whole unload OS wrapper',0x10252180,0x10252193),
  ('whole factory export lookup',0x102521a0,0x102521ba),
  ('whole normal player limit initializer',0x1011d500,0x1011d64e)])
 si,sr=verify_installed_ranges(SERVER,run/'server-player-limits.local.txt',[
  ('whole client interface registration',0x1041d390,0x1041d3a5),
  ('whole client singleton factory',0x10142a20,0x10142a26),
  ('whole installed player limit method',0x102f4320,0x102f4342)])
 ins={row['address']:row['instruction'] for span in er for row in span['instructions']}
 for va,text in [(0x101cada2,'mov         dword ptr ds:[1066CA8Ch],eax'),
  (0x101cadd2,'mov         dword ptr ds:[1066CA8Ch],eax'),
  (0x101cadb0,'mov         dword ptr ds:[1066CA90h],4'),
  (0x101cade0,'mov         dword ptr ds:[1066CA90h],3'),
  (0x101cb4c7,'mov         dword ptr ds:[1066CA8Ch],esi')]:assert ins[va]==text
 assert im.string(0x10360790)=='ServerGameClients004' and im.string(0x10360778)=='ServerGameClients003'
 assert im.string(0x10325f14)=='GAMEBIN' and im.string(0x103b71a8)=='CreateInterface'
 imports={hex(slot):import_at(im,slot) for slot in (0x1031a228,0x1031a22c)}
 assert imports['0x1031a228'][1]=='GetProcAddress' and imports['0x1031a22c'][1]=='FreeLibrary'
 assert si.string(0x1049613c)=='ServerGameClients004' and si.word(0x105b1ca0)==0x10495584
 assert si.word(0x10495584)==0x102f4320
 locator=si.word(0x10495584-4);assert si.word(locator+4)==0 and si.string(si.word(locator+12)+8)=='.?AVCServerGameClients@@'
 server_ins={row['address']:row['instruction'] for span in sr for row in span['instructions']}
 assert server_ins[0x10142a20]=='mov         eax,105B1CA0h'
 assert server_ins[0x1041d390]=='push        1049613Ch'
 # Authenticate all instructions, including absence of service/object reads or
 # calls, rather than infer the leaf contract from its name or three constants.
 leaf=sr[-1]['instructions'];expected=[
  'push        ebp','mov         ebp,esp','mov         eax,dword ptr [ebp+8]',
  'mov         ecx,dword ptr [ebp+0Ch]','mov         edx,dword ptr [ebp+10h]',
  'mov         dword ptr [eax],2','mov         dword ptr [ecx],20h',
  'mov         dword ptr [edx],18h','pop         ebp','ret         0Ch']
 assert [row['instruction'] for row in leaf]==expected
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_STATIC_INSTALLED_GAME_CLIENT_LIMIT_CONTRACT',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,engine_ranges=er,server_ranges=sr,imports=imports,
  interface=dict(primary='ServerGameClients004',fallback='ServerGameClients003',borrowed_engine_alias='0x1066ca8c',version_cell='0x1066ca90',provider=str(SERVER),provider_sha256=sha(SERVER),object='0x105b1ca0',vtable='0x10495584',slot=0,method='0x102f4320'),
  player_limits=dict(minimum=2,maximum=32,default=24,output_order=['minimum','maximum','default'],preconditions='Valid writable output pointers; for independent outputs use nonoverlapping int32 storage.',method_reads_this=False,method_calls_services=False,method_allocates=False),
  ownership=['Engine module acquisition asks filesystem virtual70 for GAMEBIN module, resolves CreateInterface with GetProcAddress, requests004 then003 fallback, publishes borrowed result/version. Whole successful/failure routine authenticated,not run.',
   'Actual004 factory returns static singleton with authenticated RTTI/vtable/slot0. No per-query object allocation or ownership transfer. Keep module alive for any vtable/method use.',
   'Acquisition failure with module handle calls filesystem virtual74 and clears client alias; normal unload calls101705C0->FreeLibrary wrapper then clears module and borrowed aliases. This is local code ordering,not proof of complete provider initialization/shutdown callbacks.'],
  implication='TF2 provider minimum2/maximum32/default24 does not exclude the previously forced clients2 state. It does not prove that normal SFM reaches disabled tracking plus clients2/pure1; configuration/type predicates and complete normal initialization remain unverified.',
  editor_dependencies_unchanged=543,builds=[],executables_run=[],limitations=['Static-only: no original DLL loaded/executed,no editor or C++ build/test,no runtime startup/map execution.','003 fallback dispatch is authenticated but its actual provider contract is not tested. Other game providers can differ.','Previous disabled-tracking failure unrepaired; no production workaround or repeated-tracking admission. All old accepted/failing checkpoints preserved.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(guard),limits=result['player_limits']),indent=2))
if __name__=='__main__':main(sys.argv[1])
