"""Static listener service provenance and exact runtime preconditions."""
import argparse,json,re,struct,tempfile
from pathlib import Path
from audit_rules_lifetime import sha
from verify_entity_list_initialize import imported_service
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-system-growth/verify-u6epe0td/results.json'
PIN='fc915f0ccf27d539c2538fb0801b25196d9947fc5ec6c05d45f9758e15bafc93'
EVENT_NAMES=('teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score')
def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p)
        for n in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
            if (ROOT/(n+'.py')).is_file():visit(ROOT/(n+'.py'))
    visit(Path(__file__));return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for b in prior['runs']:guards[b['output']]=b['sha256']
    assert all(sha(p)==h for p,h in guards.items())
    game=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game');server=game/'tf/bin/server.dll';engine=game/'bin/engine.dll';resource=game/'tf/resource/modevents.res';guards[str(resource)]=sha(resource)
    im,se=verify_installed_ranges(server,run/'server-reference.local.txt',[
        ('listener interface acquisition callsite',0x10146fba,0x10146fd4),
        ('complete rules constructor',0x102ffb90,0x102ffdf5),('complete rules destructor',0x102ffa90,0x102ffb19),
        ('separate server manager singleton',0x1032bba0,0x1032bba6),
        ('separate server manager reset/load',0x1032c6e0,0x1032c74b),('separate server manager clear',0x1032c010,0x1032c054)])
    ei,ee=verify_installed_ranges(engine,run/'engine-reference.local.txt',[
        ('event interface registration',0x1030d4b0,0x1030d4c5),('event singleton factory',0x10172950,0x10172956),
        ('event singleton initializer',0x1030d430,0x1030d446),('complete event manager constructor',0x10175420,0x101754bf),
        ('complete event manager reset',0x10175030,0x10175180),('complete add-by-name',0x10174ed0,0x10174f8a),
        ('complete registration worker',0x10174380,0x10174563),('complete remove-listener',0x10173ee0,0x10174037)])
    assert im.string(0x10495bf0)==ei.string(0x10355690)=='GAMEEVENTSMANAGER002'
    assert ei.word(0x10172951)==0x106443c8 and ei.word(0x10175428)==0x103555ac
    methods={hex(i):hex(ei.word(0x103555ac+i)) for i in (4,8,12,20)}
    assert methods=={'0x4':'0x101754c0','0x8':'0x10175030','0xc':'0x10174ed0','0x14':'0x10173ee0'}
    names=[im.string(p) for p in (0x104d7ee8,0x104d7f08,0x10460a00,0x104fe520,0x1046a7c8)];assert names==list(EVENT_NAMES)
    definitions=resource.read_text(errors='strict');assert all(re.search(r'"'+re.escape(n)+r'"\s*\{',definitions) for n in names)
    imports=[imported_service(ei,a) for a in (0x1031a210,0x1031a4c0,0x1031a4e8)]
    assert imports[0]['symbol']=='GetCurrentThreadId' and imports[1]['module'].lower()=='tier0.dll' and imports[2]['symbol']=='g_pMemAlloc'
    try:ei.word(0x106443c8)
    except ValueError:pass
    else:raise AssertionError('singleton is expected to require runtime initialization')
    table=[
        dict(item='service identity/lifetime',verified='Server acquires GAMEEVENTSMANAGER002 and stores10635CD4. Engine registration1030D4B0 ->factory10172950 returns BSS106443C8. Registered initializer1030D430 calls10175420, which installs103555AC then initializes containers/reset10175030',remaining='No singleton constructor execution, imported mutex/allocator setup or normal startup order verified in this audit'),
        dict(item='rules subscriptions',verified='Subobject+45C, registration flag+464; five exact names found in read-only tf/resource/modevents.res. Each actual constructor call uses server-side=true; returned success is not checked before proceeding',remaining='Authored definitions are not proof engine loaded them. A set registration flag does not prove successful subscription; do not replace calls with true'),
        dict(item='registration',verified='Virtual0C=10174ED0 locks manager+9C, checks name, searches event-definition tree+78, warns on missing definition, otherwise calls10174380. Worker tracks listener wrapper registry+18/count24 and event-specific vector at descriptor+0C/count18; existing listener/event pair is checked',remaining='Definition loader/KeyValues/file ownership, dictionary, wrapper allocation/retirement, debug ConVar1064438C and full nested storage must be supported before real positive registration gate'),
        dict(item='removal',verified='Virtual14=10173EE0 locks, locates registered wrapper by caller listener pointer, scans event descriptor memberships and retires wrapper. Rules destructor requests removal only when its flag is set and service exists, then clears flag',remaining='Execute actual positive/multiple-event/duplicate/removal cases on genuinely initialized manager; failure, concurrency and callback dispatch not yet verified'),
        dict(item='threading/storage',verified='GetCurrentThreadId KERNEL32 import, tier0 CThreadFastMutex::Lock contention import, tier0 g_pMemAlloc data import authenticated. Constructor zeroes lock owner/depth; fast path uses real atomic instructions',remaining='Single-thread valid fast-path domain may use actual OS thread ID and retained allocator provider; contention must not be claimed implemented through no-op locks'),
        dict(item='separate server service',verified='1032BBA0 returns105EEC7C.1032C6E0 resets10664438..48 and iterates four default entries105EE648/658 via1032C230;1032C010 clears storage. This is distinct from engine event manager',remaining='Do not identify these functions as event add/remove or conflate lifecycle. Further team/global service semantics and construction/retirement still need their own evidence')]
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items())
    receipt=dict(status='VERIFIED STATIC LISTENER SERVICE PROVENANCE; RUNTIME REGISTRATION UNVERIFIED',source_sha256=frozen,guards=guards,server_verified_spans=se,engine_verified_spans=ee,imported_services=imports,event_names=names,event_definition_resource_sha256=sha(resource),dependencies=table,editor_dependencies_unchanged=543,editor_rebuilt=False,original_modules_executed=False,builds_run=[],limits=['Exact instructions/file-backed tables/authored resource checked. No event manager construction, definition loading, callback dispatch or positive registration executed.','Five event names exist in resource, but live event definition table, actual runtime startup and rules constructor completion remain unverified. No original file writes or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),guards=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
