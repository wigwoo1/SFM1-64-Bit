"""Read-only static dependency audit. Does not execute original modules."""
import argparse,hashlib,json,struct,tempfile,re
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-constructed-keyvalues/verify-1gtlugrc/results.json'
PRIOR_SHA='df231e86b716a722c3beaf239990e9d805230b1fd92de5102ce6423a29ab7b4b'
def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p)
        for m in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
            if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    visit(Path(__file__));return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PRIOR_SHA
    for p,h in prior['source_sha256'].items():guards[str(ROOT/p)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for b in prior['runs']:guards[b['output']]=b['sha256']
    assert all(sha(p)==h for p,h in guards.items())
    game=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game');server=game/'tf/bin/server.dll';engine=game/'bin/engine.dll'
    image,spans=verify_installed_ranges(server,run/'server-reference.local.txt',[
        ('complete derived Spawn',0x102e9dd0,0x102e9fa2),
        ('bounds getter',0x102f6b50,0x102f6b56),
        ('simple filter constructor',0x10267770,0x10267791),
        ('simple filter full predicate',0x102677a0,0x10267852),
        ('standard filter rules',0x102676b0,0x1026776d),
        ('filter trace type',0x10140140,0x10140143),
        ('trace acquisition callsite only',0x10146f69,0x10146f83),
        ('base rules construction',0x10150b60,0x10150b9e),
        ('base rules destructor body',0x101508f0,0x10150905),
        ('derived rules constructor prefix only',0x102ffb90,0x102ffbcc)])
    ei,espans=verify_installed_ranges(engine,run/'engine-reference.local.txt',[
        ('server trace registration',0x1030d2d0,0x1030d2e5),
        ('server trace singleton factory',0x1016d410,0x1016d416)])
    assert image.word(0x10500354+0x90)==0x102e9dd0
    locator=image.word(0x10506404-4);assert image.string(image.word(locator+12)+8)=='.?AVCTFGameRules@@'
    assert image.word(0x10506404+0x78)==0x102f6b50 and image.word(0x10506404+0x70)==0x102f8500
    assert image.string(0x10495c30)==ei.string(0x10354640)=='EngineTraceServer004'
    assert ei.word(0x1016d411)==0x10407eac and ei.word(0x10407eac)==0x1035456c and ei.word(0x1035456c+0x14)==0x1016ece0
    assert image.word(0x104e7390)==0x102677a0 and image.word(0x104e7394)==0x10140140
    bounds=struct.unpack_from('<9f',image.b,image.offset(0x105ec6b8));assert bounds==(0,0,72,-24,-24,0,24,24,82)
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    table=[
        dict(dependency='full entity factory/keyvalues and ChangeTeam',verified='Prior constructed entities/parser and real engine accessor gates',remaining='Compose with full derived Spawn; keep all original lifetimes and guards'),
        dict(dependency='game-rules hull bounds',verified='CTFGameRules table10506404 slot78 ->102F6B50 -> static105EC6B8; min(-24,-24,0),max(24,24,82); first vector is(0,0,72)',remaining='Static table/getter identity does not establish live rules object. Factory/allocation/complete constructor chain and retirement not verified'),
        dict(dependency='rules object lifetime',verified='Base constructor10150B60 stores this at10636664; destructor101508F0 clears it. Derived constructor prefix102FFB90 calls102465E0 and writes actual derived vtable',remaining='Intermediate base constructors, allocation, globals/services, full derived initialization and shutdown must be traced; no live execution claimed'),
        dict(dependency='trace interface',verified='Server acquisition callsite10146F69 requests EngineTraceServer004, stores10635CCC, checks null; engine registration1030D2D0/factory1016D410 returns10407EAC with virtual14=1016ECE0',remaining='Interface registration/startup and retained world/model/prop storage not composed with derived Spawn'),
        dict(dependency='stationary ray and filter',verified='Derived Spawn passes same entity origin280 twice, mask0201400B, filter(null ignored entity,group8,null extra callback), type0',remaining='Existing placement fixtures use mask0200400B and group0; authenticate reuse of geometry/filters for this distinct request. Authored origin key/transform setup is not covered by the two-key adapter'),
        dict(dependency='filter services',verified='102677A0 calls genuine standard rules102676B0, static manager10635CB8 virtual0C, candidate entity methods, rules virtual70; standard rules reads model service10635CC8',remaining='Reuse source_server_composed_trace_filter_candidate.h and source_server_standard_trace_rules_candidate.h where contracts match. Earlier controlled service tests do not prove dynamic entity/model/rules startup or ownership'),
        dict(dependency='origin/debug/warning paths',verified='Derived Spawn can recompute dirty cached origin through100BC510, reads debug parent1066F8BC+30, checks trace fraction/allsolid/startsolid and may issue warning',remaining='Authenticate clean/dirty origin setup, debug ConVar registration/value/lifetime, diagnostics boundaries. Never assume debug0 is live state or supply a desired empty trace')]
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    receipt=dict(status='VERIFIED STATIC DERIVED-SPAWN DEPENDENCIES; EXECUTION INTEGRATION UNVERIFIED',server_sha256=sha(server),engine_sha256=sha(engine),source_sha256=frozen,guards=guards,server_verified_spans=spans,engine_verified_spans=espans,dependencies=table,editor_dependencies_unchanged=543,editor_rebuilt=False,builds_run=[],original_modules_executed=False,limits=['Static disassembly bytes and file-backed tables verified; no module/process startup or original function execution performed. Constructor prefix is explicitly partial.','Earlier geometry/filters/factory tests remain bounded fixtures. No complete derived Spawn, live player/team/startup or editor compatibility claim.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),dependencies=len(table),guards=len(guards))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
