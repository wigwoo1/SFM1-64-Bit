"""Read-only world-startup dependency and MDLCache boundary authentication.

Static evidence only: no original modules loaded or functions executed. This
does not turn the accepted pre-start public-rules profile into world startup.
"""
import hashlib,json,re,struct,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-native-public-rules-accepted/verify-1e4dr9v8/results.json'
PIN='d6811c2cd0a81fd9330cb742a3790b2761f581daff5f1f0e018ba13990e8d18a'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def transfer(image,at,target):
    offset=image.offset(at);assert image.b[offset] in (0xe8,0xe9)
    assert at+5+struct.unpack_from('<i',image.b,offset+1)[0]==target,(hex(at),hex(target))

def pointer_refs(image,value):
    at=0;out=[]
    while True:
        at=image.b.find(struct.pack('<I',value),at)
        if at<0:return out
        for rva,size,raw in image.sections:
            if raw<=at<raw+size:out.append(image.base+rva+at-raw)
        at+=1

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;protected=dict(json.loads(PRIOR.read_text())['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    protected[str(Path(__file__).resolve())]=sha(__file__)
    server=GAME/'tf/bin/server.dll';cache=GAME/'bin/datacache.dll'
    protected[str(server)]=sha(server);protected[str(cache)]=sha(cache)
    s,server_spans=verify_installed_ranges(server,run/'world-server-ranges.local.txt',[
        ('complete registered world factory initializer',0x10425af0,0x10425b08),
        ('complete world factory create',0x1027ea30,0x1027ea67),
        ('complete world entity size getter',0x10107920,0x10107926),
        ('complete world constructor',0x1027ded0,0x1027dfb3),
        ('complete world destructor',0x1027cf50,0x1027cfcb),
        ('complete world deleting destructor',0x1027d190,0x1027d1b1),
        ('complete CWorld Precache',0x1027e720,0x1027ea2d),
        ('complete canonical rules installer',0x102f19d0,0x102f19dc),
        ('complete rules boolean initializer',0x101505e0,0x101505ef),
        ('complete forced-skill virtual adapter',0x10179040,0x10179049),
        ('complete actual skill helper',0x10150790,0x1015087c),
        ('complete actual rules Precache override',0x1023d550,0x1023d57f),
        ('complete standard entities creation',0x102ff9e0,0x102ffa89),
        ('complete common entity creation wrapper',0x100cac80,0x100cace8),
        ('complete level pre-entity entry',0x101634a0,0x101634e7),
        ('complete level pre-entity virtual callback adapter',0x1039f6c0,0x1039f6c5),
        ('complete ordinary system callback dispatcher',0x10163360,0x101633d4),
        ('complete real startup calling context',0x10146d30,0x10146e2c),
        ('complete system startup drain',0x101637d0,0x10163927),
        ('complete per-frame root construction',0x101639f0,0x10163a31)])
    d,cache_spans=verify_installed_ranges(cache,run/'model-cache-ranges.local.txt',[
        ('complete MDLCache registration initializer',0x10028d20,0x10028d35),
        ('complete MDLCache singleton getter',0x10005960,0x10005966),
        ('complete MDLCache global initializer',0x10028d00,0x10028d16),
        ('complete MDLCache constructor',0x1000cdf0,0x1000cea1),
        ('complete MDLCache Connect',0x1000f5e0,0x1000f689),
        ('complete MDLCache Init',0x100083a0,0x10008498),
        ('complete MDLCache Shutdown',0x1000db00,0x1000dbde),
        ('complete MDLCache slot74',0x10005b00,0x10005b22),
        ('complete MDLCache slot78',0x10005b30,0x10005b52),
        ('complete MDLCache slotsC4/C8 actual RET',0x1001b530,0x1001b531)])
    assert s.word(0x104ec2d4+0x64)==0x1027e720
    assert s.string(s.word(s.word(0x104ec2d4-4)+12)+8)=='.?AVCWorld@@'
    assert s.word(0x105e63d4)==0x104ec64c and s.word(0x104ec64c)==0x1027ea30
    assert s.word(0x104ec64c+8)==0x10107920 and s.word(0x10107921)==0x3ec
    assert s.string(0x1047d378)=='worldspawn'
    world_crt=pointer_refs(s,0x10425af0);assert any(0x1043c2ac<=at<0x1043f560 for at in world_crt)
    direct=[(0x1027ea47,0x1027ded0),(0x1027e79f,0x102f19d0),(0x102f19d5,0x10151970),
            (0x10179044,0x10150790),(0x1027e7f4,0x101634a0),(0x101634db,0x10163360),(0x10146dc0,0x101637d0)]
    for at,target in direct:transfer(s,at,target)
    assert s.word(0x10506404+4)==0x101505e0 and s.word(0x10506404+0xa8)==0x10179040
    assert s.word(0x10506404+0xa4)==0x1023d550 and s.word(0x10506404+0x1ec)==0x102ff9e0
    assert s.string(0x104ed25c)=='g_pGameRules->Precache' and s.string(0x104ed3c0)=='CWorld::Precache - Start'
    assert s.string(0x10525d0c)==d.string(0x1002a880)=='MDLCache004'
    assert s.word(0x105f1e38)==0x10525d0c and s.word(0x105f1e3c)==0x106de26c
    assert d.word(0x10005961)==0x1003ec68 and d.word(0x1000ce03)==0x1002acbc
    assert d.string(d.word(d.word(0x1002acbc-4)+12)+8)=='.?AVCMDLCache@@'
    cache_targets={offset:d.word(0x1002acbc+offset) for offset in (0x74,0x78,0xc4,0xc8)}
    assert cache_targets=={0x74:0x10005b00,0x78:0x10005b30,0xc4:0x1001b530,0xc8:0x1001b530}
    assert d.b[d.offset(0x1001b530)]==0xc3
    # Check all three real sub-owner loads and calls, not merely method names.
    for at,expected in ((0x10005b03,b'\x8b\x4e\x0c'),(0x10005b0d,b'\x8b\x4e\x10'),(0x10005b17,b'\x8b\x4e\x14'),
                        (0x10005b33,b'\x8b\x4e\x0c'),(0x10005b3d,b'\x8b\x4e\x10'),(0x10005b47,b'\x8b\x4e\x14')):
        at=d.offset(at);assert d.b[at:at+len(expected)]==expected
    # The real startup routine itself sets the flag; no authored true flag is
    # admissible as evidence for complete startup or real callback execution.
    at=s.offset(0x10163890);assert s.b[at:at+7]==b'\xc6\x05\x34\x8a\x63\x10\x01'
    imports=[imported_service(s,at) for at in (0x1043c1f8,0x1043c220)]
    assert [entry['symbol'] for entry in imports]==['COM_TimestampedLog','DevMsg']
    markers={hex(at):s.string(at) for at in (0x104ed3c0,0x104ed388,0x104ed360,0x104ed350,0x104ed33c,0x104ed318,0x104ed308,0x104ed2f4,0x104ed2e0,0x104ed2d4,0x104ed2bc,0x104ed2a8,0x104ed28c,0x104ed274,0x104ed25c,0x104ed22c)}
    table=[
      dict(dependency='world owner and teardown',verified='Registered worldspawn factory105E63D4/vtable104EC64C/create1027EA30 requests3EC bytes, whole1027DED0 constructor; CWorld104EC2D4 virtual64=1027E720; actual1027CF50/1027D190 teardown authenticated',remaining='Not executed or natively composed; constructor requires real edict0/base services and mutates global subsystem state. Destructor may call rules virtualA0 and deleting30. No fabricated world owner.'),
      dict(dependency='rules creation',verified='Canonical102F19D0 calls verified whole public10151970, actual typed/native equivalent accepted for fresh pre-start profile',remaining='Normal live startup order and started-system rules construction/lifetime not covered by accepted public gate. Native final currently refuses started systems; must not weaken that guard.'),
      dict(dependency='first rules callback +4',verified='Whole101505E0 calls actual virtualA8(force=true), returnsAL1; A8->10179040->10150790 skill/config helper, already available real queue/files/control services',remaining='Earlier handoff called +4 rules Precache; that label was incorrect. Its real behavior is a boolean forced-skill initializer. No new callback execution claimed here; compose after started lifetime/context is justified.'),
      dict(dependency='actual later rules Precache +A4',verified='CWorld marker g_pGameRules->Precache104ED25C precedes virtualA4 at1027E905; installed target1023D550 whole body authenticated',remaining='Distinct from +4; transitive base precache/weapon-system services and their data/retirement unverified in this audit.'),
      dict(dependency='game system startup and pre-entity dispatch',verified='Real10146D30 calls startup101637D0; whole startup stores10638A34=1. Level-pre-entity101634A0 owns copied map string10638A38 and invokes10163360 using callback1039F6C0 ->root virtual10',remaining='Current full native rules profile uses false startup state and retained pending identities. Need actual started registration/retirement for ordinary config root plus per-frame rules root, and real model-cache service. Exact live original SFM call order/runtime state is UNVERIFIED.'),
      dict(dependency='model cache service, not timing/profiling',verified='Server connection table105F1E38/3C declares MDLCache004 at106DE26C. datacache.dll registered getter10005960 returns CMDLCache1003EC68, vtable1002ACBC. Slots74/78 call three real section owners at+C/+10/+14 virtual38/44; slotsC4/C8 are actual RET',remaining='Prior collection probes supplied controlled void timing callbacks, not actual model cache. Their collection results remain bounded storage evidence. Need genuine Connect/Init/three-section ownership/lock-release/Shutdown or exact supported adapter, no arbitrary successful cache callbacks.'),
      dict(dependency='standard entities +1EC',verified='Whole102FF9E0 creates tf_player_manager,tf_objective_resource,tf_gamerules via100CAC80 using shared origin/angle globals; publishes1063FA50/1066454C and updates rules-proxy name/index through10155830',remaining='Actual three registered factory/constructor/Spawn/notification/ownership/retirement paths not composed. Cannot replace with empty placeholders or assume creation success.'),
      dict(dependency='remaining world asset and map services',verified='Complete outer CWorld Precache includes console stepsize/room_type, map/init callbacks, sentences/particles/weapons/client/temp-entities/lightstyles/AI services, chapter-title optional entity and func_brush symbol resolution',remaining='Marker names and outer calls only; complete transitive bodies/filesystem/model/material/sound/AI ownership and real runtime map/player data not verified. Whole world Precache must not be run with successful stubs.'),
      dict(dependency='derived team spawn',verified='Previous actual factory/keyvalues/ChangeTeam/accessor and measured geometry gates, rules public construction and static bounds target now available',remaining='Actual derived Spawn still needs genuine correct-lifetime rules/world, origin setup/debug control and EngineTraceServer004 mask0201400B/group8 services; no selected endpoint/empty trace/live player assumptions')]
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest
    changed=[path for path,digest in protected.items() if sha(path)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_STATIC_WORLD_STARTUP_DEPENDENCY_AUDIT_RUNTIME_INTEGRATION_UNVERIFIED',verified_utc=datetime.now(timezone.utc).isoformat(),
        server_spans=server_spans,cache_spans=cache_spans,server_sha256=sha(server),datacache_sha256=sha(cache),guarded_inputs=protected,
        world_factory_crt_pointer_candidates=[hex(at) for at in world_crt],direct_transfers=[dict(at=hex(a),target=hex(b)) for a,b in direct],model_cache_slots={hex(k):hex(v) for k,v in cache_targets.items()},imports=imports,world_markers=markers,dependencies=table,
        editor_dependencies_unchanged=543,editor_rebuilt=False,builds_run=[],original_modules_executed=False,
        next_priority='Authenticate genuine model-cache service/section ownership, then compose actual started-system registration and full final rules lifetime without forced flags; do not expand the old pre-start profile and call it normal world startup.',
        limits=['Static selected complete method bodies and raw byte/data/import/relative-call assertions only; no new C++ runtime, owned native feature, live-world startup or full SFM compatibility claim.',
          'Real cache acquisition/connection and original live SFM startup order are UNVERIFIED; connection-table provenance plus actual vtable methods are not a measurement of a connected live receiver.',
          'Prior tests and source remain frozen; corrected semantic labels do not convert controlled cache/timing callbacks into genuine cache ownership or invalidate their declared collection-only comparisons.'])
    out=run/'results.json';out.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(out),sha256=sha(out),protected=len(protected),server_spans=len(server_spans),cache_spans=len(cache_spans),dependencies=len(table),original_modules_executed=False),indent=2))

if __name__=='__main__':main(sys.argv[1])
