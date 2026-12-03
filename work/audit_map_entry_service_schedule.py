"""Authenticate local map-prefix prerequisites and constructor-table ordering.

Static only. No DLL load, whole-map execution, or production changes.
"""
import json, sys, tempfile, hashlib
from pathlib import Path
from datetime import datetime, timezone
from audit_game_service_player_limits import ROOT, TEST, ENGINE, sha, import_at
from verify_sliding_door_spawn import verify_installed_ranges

PRIOR = TEST/'20261203-derived-normal-profiles1/verify-bh4mwftm/results.json'
PIN = '5fc604a7de21a603c0bdadab7c16a6fef7ed4e4fb8a139e3bc0ceb52a013b53a'
RANGES = [
 ('whole map entry',0x1011ee10,0x1011f771),
 ('first map caller window',0x1017f57d,0x1017f5b3),
 ('second map caller window',0x10180dcc,0x10180de2),
 ('whole server mode getter',0x1000bdc0,0x1000bdc7),
 ('whole derived server constructor',0x1011f930,0x1011fa03),
 ('whole server global initializer',0x1030b400,0x1030b416),
 ('whole fps_max initializer',0x10310ae0,0x10310b07),
 ('whole fps_max cleanup',0x10318a30,0x10318a3a),
 ('whole control reset',0x1024ee80,0x1024ee93),
 ('whole integer interface forwarding',0x10198a80,0x10198a8e),
 ('whole plugin loading service',0x10122fe0,0x10123111),
 ('startup constructor traversal window',0x102e4220,0x102e42b5),
 ('whole normal player limits',0x1011d500,0x1011d64e),
 ('whole module acquisition',0x101caca0,0x101caee2),
 ('whole module unload',0x101cb4a0,0x101cb4d5),
 ('whole whitelist helper',0x1011cf50,0x1011d1af),
 ('whole SourceTV initializer',0x1030b7c0,0x1030b7ef),
 ('whole deathmatch initializer',0x1030e290,0x1030e2ba),
]

def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve())
 directory.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN
 prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8351
 guard[str(PRIOR)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for r in prior['runs']:
  for key in ('report','reference','events','wire'):
   guard[r[key]]=r[key+'_sha256']
  for n in r['native_runs']:
   guard[n['path']]=n['sha256'];guard[n['events']]=n['events_sha256']
 for p,h in guard.items():assert sha(p)==h,p
 im,spans=verify_installed_ranges(ENGINE,run/'engine-ranges.local.txt',RANGES)
 ins={r['address']:r['instruction'] for s in spans for r in s['instructions']}
 checks={
  0x1011ee44:'push        10347BA8h',
  0x1011ee58:'mov         byte ptr [esi+00000268h],1',
  0x1011ee65:'call        10122FE0',
  0x1011ee6c:'mov         eax,dword ptr [edx+5Ch]',
  0x1011ee79:'mov         ecx,1066D690h',
  0x1011ee7e:'call        10198A80',
  0x1011ee85:'mov         ecx,1066D678h',
  0x1011ee8a:'call        1024EE80',
  0x1011ee92:'call        1011CF50',
  0x1000bdc0:'mov         al,byte ptr [ecx+00000128h]',
  0x10310af1:'mov         ecx,1066D678h',
  0x10310afb:'push        10318A30h',
  0x10318a35:'jmp         1024F880',
  0x1024ee80:'mov         eax,dword ptr [ecx+1Ch]',
  0x1024ee8c:'mov         eax,dword ptr [eax+20h]',
  0x102e426b:'mov         eax,1031A6C4h',
  0x102e4270:'mov         esi,1031BD78h',
  0x102e4282:'call        eax',
  0x102e4284:'add         edi,4',
  0x102e4289:'jb          102E427C',
 }
 for a,wanted in checks.items():assert ins[a]==wanted,(hex(a),ins.get(a),wanted)
 assert im.string(0x10347ba8)=='-NoLoadPluginsForClient'
 assert im.string(0x103618f8)=='fps_max' and im.string(0x103233e4)=='300'
 assert im.string(0x10361900)=='Frame rate limiter'
 assert im.word(0x10348664+0x5c)==0x1000bdc0
 assert im.word(0x103b6ed8+0xc)==0x1024ee30
 table=[(0x1031b188,0x1030b400,'server'),(0x1031b1d8,0x1030b7c0,'tv_enable'),
        (0x1031b588,0x1030e290,'deathmatch'),(0x1031b924,0x10310ae0,'fps_max')]
 for cell,target,_ in table:assert im.word(cell)==target
 assert im.word(0x1031a6c4)==0 and im.word(0x1031bd78)==0
 raw=im.b[im.offset(0x1031a6c4):im.offset(0x1031bd78)+4]
 table_path=run/'constructor-table.local.bin';table_path.write_bytes(raw)
 command_import=import_at(im,0x1031a4d0)
 assert command_import[0].lower()=='tier0.dll' and command_import[1]=='CommandLine'
 facts=[
  dict(status='PROVEN_STATIC',subject='map prefix',contract='Actual CommandLine FindParm virtual+28 checks -NoLoadPluginsForClient. When present and receiver+268 is false, it sets the flag then calls10122FE0 on global104025FC. Whole plugin service is authenticated; its owner and complete callback lifetimes remain UNVERIFIED.'),
  dict(status='PROVEN_STATIC',subject='server mode',contract='Derived vtable10348664+5C resolves1000BDC0 reading receiver byte128. The prefix selects fps_max integer30 when true, otherwise reset-to-parent-default. It does not derive this byte from gameinfo singleplayer_only.'),
  dict(status='PROVEN_STATIC',subject='fps_max',contract='Primary1066D678 is constructed by10310AE0 with flags0/default300 and cleanup10318A30. Interface address1066D690 equals primary+18. Reset1024EE80 reads parent+1C/default+20 and calls interface string setter. No new independent reference owner is implied.'),
  dict(status='PROVEN_STATIC',subject='constructor order',contract='On reaching authenticated forward traversal102E426B..102E4289, selected table slots execute server, tv_enable, deathmatch, fps_max in that order. This local image table proof does not establish full CRT bootstrap/module registration/exit ordering or execute omitted constructors.'),
  dict(status='OBSERVED_PRIOR',subject='normal limits',contract='Accepted profile0/1 reference observes real TF2 provider2/32/24 and normal callback/diagnostic effects. It admits late constructed controls after registration and cannot establish production initialization order.',evidence=str(PRIOR)),
  dict(status='PROVEN_STATIC',subject='game-client ownership',contract='Whole101CACA0 publishes borrowed ServerGameClients004 then003 fallback in1066CA8C. Whole101CB4A0 unloads module and clears aliases. Actual provider must outlive use; full provider callback startup/shutdown is UNVERIFIED.'),
  dict(status='PROVEN_STATIC',subject='whitelist guard',contract='Whole1011CF50 skips clients<=1 or pure0; no explicit tracking-state guard. The map prefix adds fps_max/plugin dependencies and does not establish compatible tracking/client/pure state.'),
  dict(status='UNVERIFIED',subject='global reachability',contract='Normal whole-map reachability under tracking-disabled startup plus clients>1/pure1 remains unresolved. This audit neither repairs nor disproves the earlier CRC null-source failure.'),
 ]
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_STATIC_MAP_PREFIX_AND_LOCAL_CONSTRUCTOR_ORDER',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,
  binary=str(ENGINE),binary_sha256=sha(ENGINE),ranges=spans,command_import=command_import,
  constructor_table=dict(start='0x1031a6c4',end_exclusive='0x1031bd78',private_evidence=str(table_path),sha256=sha(table_path),selected_entries=[dict(cell=hex(c),target=hex(t),name=n) for c,t,n in table]),
  contracts=facts,editor_dependencies_unchanged=543,builds=[],executables_run=[],editor_rebuilt=False,
  next_task='Establish genuine fps_max construction/registration/reset/retirement composition before admitting a map-prefix reference; retain plugin path and complete map as unverified until prerequisites are established.',
  limitations=['Static-only authentication; no DLL load, whole-map/runtime/editor test.','Local constructor table ordering is conditional on reaching its actual traversal. Complete startup/registration/shutdown scheduling is not claimed.','Separate disabled-tracking CRC failure remains unrepaired.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),guarded=len(guard),ranges=len(spans)),indent=2))

if __name__=='__main__':main(sys.argv[1])
