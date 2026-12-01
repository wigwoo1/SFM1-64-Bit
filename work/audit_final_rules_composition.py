"""Authenticate remaining final-factory integration requirements, read-only.

This static audit executes no original constructors and makes no runtime claim.
Private instruction text and evidence belong only under the dedicated D: root.
"""
import hashlib,json,re,struct,sys,tempfile
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PINS=(
 ('20261130-native-round-rules-owned/verify-arh4gwxm/results.json','b4a973c9e0477ded97a18993422b3833fbbe7d91939aadd2769211ee9793473c'),
 ('20261129-team-manager-defaults/verify-xu82g0i7/results.json','beb48e6d9b853f60fa7639e6e5f3f3d60240ad469036dd0882698e19bb7f9428'),
 ('20261129-server-control-crt/verify-k8jq67xm/results.json','c9c3c6cac4b865ae330b7c19fa1e29726dd762d242188956e73e693b808fe19f'),
 ('20261129-rules-lifetime/audit-meqwm8i5/results.json','3a9b75bfa7284112b6e2d901b0fba17553511dc56700c4954b4811c0555f49d2'))

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve())
 parent.mkdir(parents=True,exist_ok=True)
 run=Path(tempfile.mkdtemp(prefix='audit-',dir=parent));print(run,flush=True)
 guards={};receipts=[]
 for name,pin in PINS:
  p=TEST/name;assert sha(p)==pin,(str(p),sha(p),pin)
  j=json.loads(p.read_text());guards[str(p)]=pin
  # Missing prior artifacts must be reported as missing, never silently skipped.
  for key in ('guarded_inputs','guards'):
   for path,digest in j.get(key,{}).items():
    assert Path(path).is_file(),path
    assert sha(path)==digest,(path,digest,sha(path))
    guards[path]=digest
  for name,digest in j.get('source_sha256',{}).items():
   psource=ROOT/'work'/name;assert sha(psource)==digest,(str(psource),digest)
   guards[str(psource)]=digest
  receipts.append(dict(path=str(p),sha256=pin,status=j['status'],limits=j.get('limits',j.get('limitations',[]))))
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
 assert len(deps)==543
 for name,digest in deps.items():assert sha(ROOT/name)==digest;guards[str(ROOT/name)]=digest
 guards[str(Path(__file__).resolve())]=sha(__file__)
 server=GAME/'tf/bin/server.dll';guards[str(server)]=sha(server)
 spans=[('whole final factory',0x102ffe30,0x102ffe64),('whole final constructor',0x102ffb90,0x102ffdf5),
  ('whole final destructor',0x102ffa90,0x102ffb19),('whole deleting destructor',0x102ffe00,0x102ffe2b),
  ('whole team defaults load',0x1032c6e0,0x1032c74b),('whole manager tracking clear',0x1032c010,0x1032c060),
  ('turbo initializer',0x104216b0,0x104216da),('red initializer',0x1042bf30,0x1042bf55),('blue initializer',0x1042bf60,0x1042bf85),
  ('turbo cleanup',0x10435a00,0x10435a0a),('red cleanup',0x10439c20,0x10439c2a),('blue cleanup',0x10439c30,0x10439c3a),
  ('whole secondary integer setter thunk',0x10386700,0x1038670e),('whole default restore',0x10386730,0x10386743)]
 im,evidence=verify_installed_ranges(server,run/'final-rules.local.txt',spans)
 def transfer(at,target):
  o=im.offset(at);assert im.b[o] in (0xe8,0xe9)
  assert at+5+struct.unpack_from('<i',im.b,o+1)[0]==target,(hex(at),hex(target))
 edges=[(0x102ffe4e,0x10381530),(0x102ffe5d,0x102ffb90),(0x102ffba5,0x102465e0),
  (0x102ffc2d,0x1032bba0),(0x102ffc34,0x1032c6e0),(0x102ffc3b,0x102446c0),
  (0x102ffd1b,0x10381c20),(0x102ffd5c,0x10386700),(0x102ffd9b,0x10386730),(0x102ffda5,0x10386730),
  (0x102ffe06,0x102ffa90),(0x102ffaad,0x1032c010),(0x102ffb14,0x101508f0),
  (0x104216c9,0x103870c0),(0x1042bf44,0x10387050),(0x1042bf74,0x10387050)]
 for a,b in edges:transfer(a,b)
 assert im.word(0x102ffe3e)==im.word(0x102ffe45)==0x90c
 assert im.word(0x10506404+0x30)==0x102ffe00
 assert im.string(0x10506720)=='exec %s.cfg\n'
 controls=[]
 for obj,init,cleanup,nameptr,defaultptr,flags in (
  (0x10642220,0x104216b0,0x10435a00,0x104c8a18,0x1043f6b0,0x2000),
  (0x106ccfe8,0x1042bf30,0x10439c20,0x105067e0,0x105067fc,0x2010),
  (0x106cd040,0x1042bf60,0x10439c30,0x10506800,0x1050681c,0x2010)):
  controls.append(dict(object=hex(obj),initializer=hex(init),cleanup=hex(cleanup),name=im.string(nameptr),default=im.string(defaultptr),flags=hex(flags)))
 assert [c['name'] for c in controls]==['sv_turbophysics','mp_tournament_redteamname','mp_tournament_blueteamname']
 assert [c['default'] for c in controls]==['0','RED','BLU']
 assert im.word(0x104216c5)==0x10642220 and im.word(0x104216b6)==0x2000
 assert im.word(0x1042bf40)==0x106ccfe8 and im.word(0x1042bf31)==0x2010
 assert im.word(0x1042bf70)==0x106cd040 and im.word(0x1042bf61)==0x2010
 # The setter receives the embedded secondary interface at object+0x18.
 assert im.word(0x102ffd58)==0x10642220+0x18
 names=[im.string(a) for a in (0x104d7ee8,0x104d7f08,0x10460a00,0x104fe520,0x1046a7c8)]
 assert names==['teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score']
 assert all(sha(p)==h for p,h in guards.items())
 findings=[
  dict(topic='factory ownership',verified='Factory requests and zeroes 0x90C then tailcalls the final constructor; final vtable deleting slot calls final destructor and frees the owner when flag bit0 is set.',remaining='Whole final factory allocation/constructor/teardown has not executed in one reference process. The zero-fill call precedes the null branch; allocator-failure safety is not proven.'),
  dict(topic='team ownership',verified='Accepted team-defaults gate executes the exact default-load helper and clear. Clear retires only tracking storage; teams, entity records and scheduled timers remain alive.',remaining='Compose those real entities with final rules lifetime. Actual C++ team destructor and engine record retirement remain outside the accepted team gate.'),
  dict(topic='final side effects',verified='Final constructor invokes map-time helper a second time, clears inherited PREGAME deadline23C, subscribes five event names through owner+45C, queues exec <map>.cfg, sets sv_turbophysics to1 and restores both tournament team names.',remaining='Authenticate runtime controls and safe queue/file lifetime before whole final construction. Subscription flag alone does not prove positive memberships.'),
  dict(topic='destructor integration',verified='Final destructor clears team tracking, clears vectors5D0/570, removes listener if flag/service present, clears vector25C/voices, and tailcalls base101508F0 directly.',remaining='Do not blindly chain final and round C++ destructors: the original final path performs round-owned cleanup itself and does not call round deleting destructor10246950.'),
  dict(topic='control provenance',verified='10642238 is secondary interface of sv_turbophysics at10642220. Integer thunk loads parent from secondary+4 then dispatches vtable38. Default restore reads parent/default string and dispatches secondary string setter.',remaining='These three initialized controls and actual setter/revert cleanup must be exercised in the composed runtime; do not manufacture a parent pointer or replace methods with successful callbacks.')]
 result=dict(status='VERIFIED_STATIC_FINAL_RULES_REQUIREMENTS_RUNTIME_INCOMPLETE',receipts=receipts,guarded_inputs=guards,
  spans=evidence,transfers=[dict(at=hex(a),target=hex(b)) for a,b in edges],controls=controls,event_names=names,findings=findings,
  editor_dependencies_unchanged=543,editor_rebuilt=False,original_code_executed=False,builds_run=[],
  limitations=['Static body/table/string assertions and accepted evidence revalidation only; no new constructor runtime execution or native final owner claimed.','Full SFM workflow and editor integration remain incomplete.'])
 out=run/'results.json';out.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(receipt=str(out),sha256=sha(out),guarded_inputs=len(guards),spans=len(evidence),controls=controls),indent=2))

if __name__=='__main__':main(sys.argv[1])
