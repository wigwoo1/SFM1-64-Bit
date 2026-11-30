"""Static rules factory/constructor/retirement provenance; no original execution."""
import argparse,json,re,struct,tempfile
from pathlib import Path
from audit_derived_spawn_dependencies import sha
from verify_sliding_door_spawn import verify_installed_ranges
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-derived-spawn-dependencies/audit-ptatk1lx/results.json'
PIN='769d374c7c62c124380c442a0ca19248fea3a8ad6182fb88fa375ba47bc82bed'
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
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    assert all(sha(p)==h for p,h in guards.items())
    server=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll')
    spans=[('factory registration initializer',0x1042c100,0x1042c115),('registry insertion',0x10151920,0x10151942),
        ('rules replacement and creation',0x10151970,0x10151a22),('zero-allocated derived factory',0x102ffe30,0x102ffe64),
        ('complete derived constructor',0x102ffb90,0x102ffdf5),('complete base2 constructor',0x102465e0,0x102468c9),
        ('complete middle constructor',0x1023de00,0x1023de54),('complete base1 constructor',0x1017aab0,0x1017abb9),
        ('complete base rules constructor',0x10150b60,0x10150b9e),('root system constructor',0x101639f0,0x10163a31),
        ('derived deleting destructor',0x102ffe00,0x102ffe2b),('derived destructor',0x102ffa90,0x102ffb19),
        ('base destructor',0x101508f0,0x10150905),('root destructor',0x10163640,0x101636d2)]
    image,evidence=verify_installed_ranges(server,run/'rules-lifetime-reference.local.txt',spans)
    def transfer(at,want):
        o=image.offset(at);assert image.b[o] in (0xe8,0xe9)
        assert at+5+struct.unpack_from('<i',image.b,o+1)[0]==want,(hex(at),hex(want))
    chain=[(0x102ffe5d,0x102ffb90),(0x102ffba5,0x102465e0),(0x102465eb,0x1023de00),
        (0x1023de04,0x1017aab0),(0x1017aac8,0x10150b60),(0x10150b68,0x101639f0),
        (0x102ffe06,0x102ffa90),(0x102ffb14,0x101508f0),(0x10150900,0x10163640)]
    for a,b in chain:transfer(a,b)
    assert image.word(0x1043ec8c)==0x1042c100 and 0x1043c2ac<=0x1043ec8c<0x1043f560
    assert image.string(0x105036d4)=='CTFGameRules'
    assert image.word(0x1042c101)==0x102ffe30 and image.word(0x1042c106)==0x105036d4 and image.word(0x1042c10b)==0x106cd274
    assert image.word(0x102ffe3e)==0x90c and image.word(0x102ffe45)==0x90c
    assert image.word(0x10506404+0x30)==0x102ffe00
    calls={}
    for span in evidence:
        calls[span['name']]=[row for row in span['instructions'] if re.search(r'\bcall\b',str(row),re.I)]
    table=[
        dict(item='registration/creation',proof='CRT table1043EC8C ->1042C100 registers CTFGameRules/name105036D4/factory102FFE30 in node106CD274 via10151920/head10636850;10151970 performs case-insensitive lookup and calls matched factory',unverified='Normal DLL initialization, registry ownership concurrency, failure paths, network-string-table publication and post-create virtual204 execution'),
        dict(item='storage/constructor chain',proof='102FFE30 requests allocator virtual4 size90C, clears90C bytes, null-checks result then tailcalls complete derived constructor; six direct factory/base/root transitions authenticated',unverified='Allocator failure semantics and native64 representation; do not reuse reference90C as owned ABI size'),
        dict(item='global publication timing',proof='10150B60 publishes this to10636664 during base construction, before complete derived construction returns',unverified='A non-null rules global alone cannot prove fully initialized derived state'),
        dict(item='root system membership',proof='101639F0 checks startup flag10638A34: either calls101636E0 immediate registration or links this into deferred head10638A48. Root destructor10163640 calls actual collection removal1013D120 and RTTI/list cleanup103EB9C7',unverified='Flag lifecycle, live/deferred collection ownership, drain/retirement and collection implementation must be authenticated before runtime use'),
        dict(item='constructor external services',proof='Full derived constructor reads clock/global10635CA0, calls engine10635CA8 virtual94 and repeated service10635CD4 virtual0C registrations; bases also call engine/ConVars/network notification helpers and mutate global containers',unverified='Transitive services are not implemented by this static audit; do not skip constructors or supply arbitrary success callbacks as complete construction proof'),
        dict(item='retirement/replacement',proof='Rules replacement10151970 calls existing rules virtual30 with deleting flag1; table10506404+30 ->102FFE00 ->102FFA90 ->101508F0 ->10163640. Deleting wrapper frees via allocator virtual14 only after destructor when flag bit0 set',unverified='Listener removal, nested containers, game-system deregistration and real allocator lifetime still need runtime gates; clearing10636664 is not sufficient retirement proof')]
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items())
    result=dict(status='VERIFIED STATIC RULES LIFETIME PATH; RUNTIME CONSTRUCTION UNVERIFIED',source_sha256=frozen,guards=guards,server_sha256=sha(server),verified_spans=evidence,direct_transfers=[dict(at=hex(a),target=hex(b)) for a,b in chain],call_inventory=calls,findings=table,editor_dependencies_unchanged=543,editor_rebuilt=False,builds_run=[],original_code_executed=False,limits=['Complete selected function bodies and exact bytes checked; transitive callees/service implementations and live startup not executed or claimed.','The prior root-registration flag and collection states are unknown; rules global is published before derived completion. Full derived Spawn/editor integration remains incomplete.'])
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'),guards=len(guards),spans=len(evidence))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
