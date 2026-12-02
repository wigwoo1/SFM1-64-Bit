"""Read-only standard entity/factory/Spawn/retirement dependency authentication.

No original module is loaded or executed. Static closure is not a working world
or entity lifetime. Private disassembly and receipts are written only on D:.
"""
import hashlib,json,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import pointer_refs,transfer

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261202-level-map3/verify-z8p8illx/results.json'
PIN='1504b23adfa329141aa61c99bcf80484d0b14770483c2539a92674f984bae6fe'

SERVER_SPANS=[
 ('complete standard entities outer',0x102ff9e0,0x102ffa89),
 ('complete create with position angles owner and Spawn',0x100cac80,0x100cace8),
 ('complete CreateEntityByName',0x1016fe60,0x1016feda),
 ('complete classname group insertion',0x101113a0,0x1011147c),
 ('complete position setter',0x100c3040,0x100c31a4),
 ('complete angle setter',0x100c31b0,0x100c32ac),
 ('complete owner setter',0x100c1090,0x100c10e3),
 ('complete DispatchSpawn',0x10262430,0x102625c0),
 ('complete pre-Spawn virtual314 script path',0x100c3a80,0x100c3da9),
 ('complete pre-Spawn helper',0x100b7270,0x100b72dc),
 ('complete post-Spawn helper',0x100b72e0,0x100b73db),
 ('complete null parent capability',0x10140140,0x10140143),
 ('complete handle address capability',0x1002af00,0x1002af07),
 ('complete known shared RET',0x1002ac90,0x1002ac91),
 ('complete player-resource factory initializer',0x1042d640,0x1042d658),
 ('complete objective-resource factory initializer',0x1042ce90,0x1042cea8),
 ('complete rules-proxy factory initializer',0x1042c150,0x1042c168),
 ('complete player-resource factory',0x103238f0,0x1032392f),
 ('complete objective-resource factory',0x10314730,0x1031476d),
 ('complete rules-proxy factory',0x102fbdf0,0x102fbe2d),
 ('complete player-resource size',0x10323780,0x10323786),
 ('complete objective-resource size',0x10314670,0x10314676),
 ('complete rules-proxy size',0x101e7c60,0x101e7c66),
 ('complete fresh-zero allocation',0x100b4670,0x100b4683),
 ('complete base entity construction',0x100c4660,0x100c4cef),
 ('complete objective-resource base construction',0x1023ab70,0x1023ac32),
 ('complete rules-proxy base construction',0x101503b0,0x101503dc),
 ('complete shared post-constructor',0x100b7ed0,0x100b7fc6),
 ('complete player-resource Spawn',0x10323c60,0x10323d27),
 ('complete player-resource base Spawn',0x101d6350,0x101d64d9),
 ('complete objective-resource Spawn thunk',0x10314660,0x10314665),
 ('complete objective-resource base Spawn',0x1023ac40,0x1023b0d7),
 ('complete default think callback installation',0x100cec60,0x100cecfc),
 ('complete next think scheduling',0x100ced00,0x100cedd3),
 ('complete common factory destroy',0x10126930,0x10126945),
 ('complete network Release',0x10218810,0x10218820),
 ('complete player-resource deleting destructor',0x10107a90,0x10107ab1),
 ('complete objective-resource deleting destructor',0x10314680,0x103146a1),
 ('complete rules-proxy deleting destructor',0x102f8840,0x102f8861),
 ('complete objective-resource base destructor',0x10239dd0,0x10239de5),
 ('complete rules-proxy base destructor',0x101503e0,0x101503fd),
 ('complete base entity destructor',0x100c4cf0,0x100c4e1b),
 ('complete network property destructor',0x10218b80,0x10218be0),
 ('complete entity operator delete',0x100b4690,0x100b4699),
 ('complete proxy name interning wrapper',0x10155830,0x10155869),
 ('complete ServerGameEnts interface registration',0x1041d370,0x1041d385),
 ('complete ServerGameEnts interface getter',0x101429f0,0x101429f6),
 ('complete FreeContainingEntity interface bridge',0x10142a00,0x10142a13),
 ('complete containing entity release policy',0x10170210,0x10170256),
]

FACTORIES=[
 dict(name='tf_player_manager',name_va=0x10504e34,initializer=0x1042d640,initializer_factory_push=0x1042d650,
      object=0x105ee084,table=0x1050fdc8,create=0x103238f0,size_getter=0x10323780,size=0x900,
      vtable=0x1050faa4,rtti='.?AVCTFPlayerResource@@',constructor=0x100c4660,constructor_call=0x1032390b,
      spawn=0x10323c60,base_spawn=0x101d6350,delete=0x10107a90,base_destructor=0x100c4cf0,delete_call=0x10107a96),
 dict(name='tf_objective_resource',name_va=0x10504e14,initializer=0x1042ce90,initializer_factory_push=0x1042cea0,
      object=0x105ed7fc,table=0x1050cd1c,create=0x10314730,size_getter=0x10314670,size=0xeb0,
      vtable=0x1050cd2c,rtti='.?AVCTFObjectiveResource@@',constructor=0x1023ab70,constructor_call=0x10314749,
      spawn=0x10314660,base_spawn=0x1023ac40,delete=0x10314680,base_destructor=0x10239dd0,delete_call=0x10314686),
 dict(name='tf_gamerules',name_va=0x10504e58,initializer=0x1042c150,initializer_factory_push=0x1042c160,
      object=0x105ec7ac,table=0x105052bc,create=0x102fbdf0,size_getter=0x101e7c60,size=0x3ac,
      vtable=0x105052ec,rtti='.?AVCTFGameRulesProxy@@',constructor=0x101503b0,constructor_call=0x102fbe09,
      spawn=0x1002ac90,base_spawn=0x1002ac90,delete=0x102f8840,base_destructor=0x101503e0,delete_call=0x102f8846),
]

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def immediate(image,address,opcode,wanted):
    p=image.offset(address);assert image.b[p]==opcode and image.word(address+1)==wanted,(hex(address),hex(wanted))

def initial_image_word(image,address):
    """Distinguish raw file words from authenticated PE virtual zero fill."""
    pe=image.u32(60);optional=pe+24;sections=optional+image.u16(pe+20)
    for i in range(image.u16(pe+6)):
        at=sections+40*i;virtual=image.u32(at+8);rva=image.u32(at+12);raw_size=image.u32(at+16)
        offset=address-image.base-rva
        if 0<=offset and offset+4<=raw_size:return dict(value=hex(image.word(address)),origin='raw PE file data, not initialized runtime state')
        if raw_size<=offset and offset+4<=virtual:return dict(value='0x0',origin='PE virtual zero fill, not initialized runtime state')
    raise ValueError('word not entirely in raw or virtual section: '+hex(address))

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    for entry in (prior['native'],prior['reference']):
        assert sha(entry['executable'])==entry['executable_sha256'];protected[entry['executable']]=entry['executable_sha256']
    for path in [Path(__file__),ROOT/'work/audit_world_precache_dependencies.py',ROOT/'work/verify_sliding_door_spawn.py',ROOT/'work/verify_entity_list_initialize.py',GAME/'tf/bin/server.dll',GAME/'bin/engine.dll',GAME/'bin/datacache.dll']:
        protected[str(path.resolve())]=sha(path)
    s,server_evidence=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'standard-entities-server.local.txt',SERVER_SPANS)
    e,engine_evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'standard-entities-engine.local.txt',[
      ('complete actual edict allocation bridge',0x1012a7e0,0x1012a80b),
      ('complete actual edict retirement bridge',0x1012a810,0x1012a837),
      ('complete network cluster-list cleanup bridge',0x1012a300,0x1012a32e),
      ('complete actual edict retirement',0x101b16c0,0x101b1732),
      ('actual ServerGameEnts acquisition sequence',0x101cad58,0x101cad6d)])
    d,cache_evidence=verify_installed_ranges(GAME/'bin/datacache.dll',run/'standard-entities-cache.local.txt',[
      ('complete async selector including all switch arms',0x10006730,0x100067b5)])
    assert s.word(0x10506404+0x1ec)==0x102ff9e0
    assert [s.string(p) for p in (0x10504e34,0x10504e14,0x10504e58)]==[row['name'] for row in FACTORIES]
    for at,target in [(0x102ff9f7,0x100cac80),(0x102ffa12,0x100cac80),(0x102ffa2d,0x100cac80),
      (0x102ffa3d,0x10155830),(0x100cac8c,0x1016fe60),(0x100cacb0,0x100c3040),(0x100cacbb,0x100c31b0),
      (0x100cacd3,0x101113a0),(0x100cacdb,0x10262430),(0x10323d22,0x101d6350),(0x10314660,0x1023ac40)]:
        transfer(s,at,target)
    # Full initialized factory registrations are required later; static table
    # bindings and CRT references do not mean those initializers executed.
    factories=[]
    for row in FACTORIES:
        assert s.string(row['name_va'])==row['name'];assert s.word(row['object'])==row['table']
        assert [s.word(row['table']+off) for off in (0,4,8)]==[row['create'],0x10126930,row['size_getter']]
        immediate(s,row['size_getter'],0xb8,row['size']);immediate(s,row['create']+4,0x68,row['size'])
        transfer(s,row['create']+9,0x100b4670);transfer(s,row['constructor_call'],row['constructor']);transfer(s,row['delete_call'],row['base_destructor'])
        immediate(s,row['initializer_factory_push'],0x68,row['object'])
        assert s.string(s.word(s.word(row['vtable']-4)+12)+8)==row['rtti']
        slots={off:s.word(row['vtable']+off) for off in (0,8,0x48,0x60,0x64,0x70,0xdc,0x314)}
        assert slots=={0:row['delete'],8:0x1002af00,0x48:0x100c1090,0x60:row['spawn'],0x64:0x1002ac90,0x70:0x100b7ed0,0xdc:0x10140140,0x314:0x100c3a80}
        refs=pointer_refs(s,row['initializer']);assert any(0x1043c2ac<=at<0x1043f560 for at in refs)
        factories.append(dict(**{k:(hex(v) if isinstance(v,int) else v) for k,v in row.items()},slots={hex(k):hex(v) for k,v in slots.items()},crt_pointer_candidates=[hex(p) for p in refs]))
    assert s.word(0x104cff8c+0x10)==0x10218810
    transfer(s,0x10239de0,0x100c4cf0);transfer(s,0x101503f8,0x100c4cf0);transfer(s,0x100c4e0c,0x10218b80)
    transfer(s,0x100b4694,0x10173400);transfer(e,0x1012a82a,0x101b16c0)
    engine_table=e.word(0x10402a1c);assert engine_table==0x1034afbc
    engine_slots={off:e.word(engine_table+off) for off in (0x58,0x5c,0x18c)}
    assert engine_slots=={0x58:0x1012a7e0,0x5c:0x1012a810,0x18c:0x1012a300}
    assert e.string(0x103607e0)==s.string(0x10496128)=='ServerGameEnts001'
    assert s.word(0x101429f1)==0x105b1c9c and s.word(0x105b1c9c)==0x10495564 and s.word(0x10495564+8)==0x10142a00
    assert s.string(s.word(s.word(0x10495564-4)+12)+8)=='.?AVCServerGameEnts@@'
    transfer(s,0x10142a07,0x10170210)
    assert d.word(0x1002acbc+0x90)==0x10006730
    # The selector decrements input, then indexes its actual five-entry table.
    arms=[d.word(0x100067b8+4*i) for i in range(5)];assert arms==[0x10006793,0x10006746,0x10006769,0x1000678c,0x10006793]
    transfer(d,0x10006780,0x10019330);assert d.word(0x10006779)==0x1003ebd0
    # Actual initial file values are observations, never values forced into an
    # executable fixture to bypass missing original constructor/service state.
    initial_globals={hex(p):initial_image_word(s,p) for p in (0x1063fa50,0x1066454c,0x10636660,0x10671168)}
    allocator=imported_service(s,0x1043c254);assert allocator['module']=='tier0.dll' and 'g_pMemAlloc' in allocator['symbol']
    findings=[
      dict(boundary='first player resource factory',established='actual registered factory requests900zeroed bytes; whole base100C4660 then derived vtable1050FAA4 and actual common virtual70 post-constructor; returns owner+C network interface',missing='no accepted full CTFPlayerResource owner/factory/retirement profile; current composed fixture allocates only4CTFTeam objects through an explicitly supplied record boundary; never extend quotas or raw-retire a new resource and call it genuine lifecycle'),
      dict(boundary='second objective resource factory',established='EB0zeroed bytes;1023AB70 base constructor publishes1066454C before outer publication; actual Spawn thunk enters1023AC40 and base destructor clears1066454C',missing='objective arrays/notifications/think ownership and full base destruction not composed; publication is not only an outer assignment'),
      dict(boundary='rules network proxy is separate from rules owner',established='3ACzeroed entity;101503B0 publishes10636660 and may remove a prior proxy; deleting destructor reaches101503E0 with conditional global clear then100C4CF0',missing='current full rules constructor explicitly requires preStartNetworkProxyBound=false/null proxy; actual proxy lifecycle/replacement and post-construction sharing with rules are not implemented by the rules-owner gate'),
      dict(boundary='shared Create wrapper',established='1016FE60 CreateEntityByName then100C3040 position,100C31B0 angles,virtual48 owner,101113A0 classname-group/listener insertion,10262430 DispatchSpawn; null-create still enters null-safe DispatchSpawn',missing='transform setters/full notifications and real Spawn/retirement not established by older observed transform callbacks; origin/angle setters are not assumed merely from familiar names'),
      dict(boundary='shared Spawn control and callbacks',established='actual cache74begin;virtual8 handle;virtual314 script path and100B7270;cache90selector(type3,false) saves old state;virtualDC parent;virtual60 real Spawn;restores cache selector;validates actual slot/serial/flags and may invoke global-state helpers/creation listeners;cache78end',missing='native cache frame scopes alone do not implement selector90; selected arm uses actual pending/registered ConVar1003EBD0->10019330, not a generic boolean; script,notification,think and failed-Spawn branches remain unclosed'),
      dict(boundary='first resource Spawn',established='10323C60 resets34entry arrays then tailcalls101D6350; base resets more34entry arrays, installs callback10239E30 through100CEC60, schedules current clock using100CED00, clears+764',missing='actual think callback installation and scheduled membership/update10110D80 plus collision virtualD4 are distinct from previously verified network timed-event queue; no default-success scheduler or inert callback allowed'),
      dict(boundary='genuine consuming destruction prerequisite',established='factory destroy10126930->network virtual10 Release10218810->actual entity deleting destructor->base100C4CF0->network10218B80; network destructor calls real engine18C cleanup and5C edict retirement then deferred binding cleanup10249820',missing='accepted team tests explicitly raw-retire backing/slots and do NOT execute complete entity destructors; before adding first standard resource close full entity cleanup or its first exact missing service; original server destructor has real animation/physics/script/list/network callees even when fields are initially zero'),
      dict(boundary='exact engine-owned record retirement service',established='engine18C=1012A300 conditionally frees cluster storage when signed16 count>4;engine5C=1012A810 optionally calls plugin48 then whole101B16C0;that checks pool1060D704, reserved client range via1012DBE0, consumes1066CA88 virtual8,sets free bit2,stores time via1012D870 to10665A28[index],increments serial. Global1066CA88 is acquired as ServerGameEnts001;actual server getter101429F0 returns singleton105B1C9C/vtable10495564;virtual8 is10142A00->whole10170210 FreeContainingEntity,not a generic notification listener. The network destructor clears edict+0C before calling engine5C;real FreeContainingEntity tests that field',missing='first ownership service for next gate: genuine initialized engine record/cluster pools and actual cross-module ServerGameEnts lifetime; supplied record addresses and direct sourceEntityListRemove do not prove this. Do not bind FreeContainingEntity to a success stub,force already-free flags,force count<=4 or clear live allocations to bypass the path'),
    ]
    dependencies=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(dependencies)==543
    for path,digest in dependencies.items():assert sha(ROOT/path)==digest,path
    for path,digest in protected.items():assert sha(path)==digest,path
    result=dict(status='VERIFIED_STATIC_STANDARD_ENTITY_DEPENDENCY_AUDIT_RUNTIME_UNVERIFIED',verified_utc=datetime.now(timezone.utc).isoformat(),
      prior_map_receipt=str(PRIOR),prior_map_sha256=PIN,guarded_inputs=protected,server_spans=server_evidence,engine_spans=engine_evidence,cache_spans=cache_evidence,
      factories=factories,engine_interface_slots={hex(k):hex(v) for k,v in engine_slots.items()},server_game_ents=dict(interface='ServerGameEnts001',engine_binding='0x1066ca88',getter='0x101429f0',object='0x105b1c9c',vtable='0x10495564',free_containing_entity='0x10142a00',release_policy='0x10170210'),cache_async_selector=dict(method='0x10006730',type3_arm=hex(arms[2]),control='0x1003ebd0',setter='0x10019330'),
      initial_file_globals=initial_globals,allocator=allocator,findings=findings,original_modules_executed=False,new_native_runtime=False,builds_run=[],editor_rebuilt=False,editor_dependencies_unchanged=543,
      next_priority='Close genuine base/network entity retirement and engine record/cluster cleanup service before first CTFPlayerResource owner; keep standard outer/Spawn/world unexecuted until dependencies close.',
      limits=['Static whole-body/rtti/table/import/direct-call/CRT-pointer evidence only; no factory registration,allocation,Spawn,destruction or world startup executed by this audit.',
        'No complete original source port/ABI/model-client/renderer/editor integration or full workflow compatibility claim. Prior passing map/rules gates retain their stated bounded domains.',
        'Old generic callbacks,observed/skipped transform helpers and raw team cleanup are not promoted to actual shared Spawn/full destruction evidence. Remaining partial construction rollback and failed Spawn semantics are unverified.'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),guarded=len(protected),whole_server_methods=len(server_evidence),engine_ranges=len(engine_evidence),whole_cache_methods=len(cache_evidence),original_modules_executed=False,editor_rebuilt=False),indent=2))

if __name__=='__main__':main(sys.argv[1])
