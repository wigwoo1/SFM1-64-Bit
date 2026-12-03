"""Complete the conditional tail's local ABI evidence; prior audit frozen."""
import json,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,SERVER,sha
from audit_map_plugin_owner_prerequisites import verify_guards
from verify_sliding_door_spawn import verify_installed_ranges
PARENT=TEST/'20261203-init-input-audit2/audit-crr5a1a9/results.json'
PIN='6d3d1fe12a4fb29c44640984958073f4001dfff6c284471a2f8133910439da5b'
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
 out=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));assert sha(PARENT)==PIN
 guard=dict(json.loads(PARENT.read_text())['guarded_inputs']);assert len(guard)==8598;verify_guards(guard)
 guard[str(PARENT)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 _,spans=verify_installed_ranges(SERVER,out/'tail.local.txt',[('whole conditional list registration tail',0x1038ec50,0x1038ec77)])
 ins={r['address']:r['instruction'] for s in spans for r in s['instructions']}
 assert ins[0x1038ec51]=='mov         esi,dword ptr ds:[10704A44h]' and ins[0x1038ec76]=='ret'
 assert not any('esp+' in t or 'ebp+' in t for t in ins.values())
 guard[str(out/'tail.local.txt')]=sha(out/'tail.local.txt')
 failed=TEST/'20261203-init-input-audit1/audit-58cba8_p/audit_game_initialization_inputs.attempt1.local.py';guard[str(failed)]=sha(failed)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for n,h in deps.items():assert sha(ROOT/n)==h,n
 verify_guards(guard)
 result=dict(status='VERIFIED_STATIC_GAME_INIT_INPUTS_WITH_DISPATCH_TAIL',verified_utc=datetime.now(timezone.utc).isoformat(),parent=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),ranges=spans,clarification='Dispatcher1038EA00 and tail1038EC50 have no local factory-array/count stack reads;tail walks existing10704A44 list and calls existing resource interface106DE1D4 virtual30. This does not establish those provider lifetimes or arbitrary indirect callee behavior.',first_failed_attempt=dict(path=str(failed.parent),reason='Verifier incorrectly expected VEngineServer023;actual authenticated string10495CE0 is VEngineServer022. Archived failed source;corrected exact literal only. No runtime attempt or frozen-source edit.'),editor_dependencies_unchanged=543,builds=[],executables_run=[],editor_rebuilt=False)
 p=out/'results.json';p.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(p),sha256=sha(p),protected_count=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
