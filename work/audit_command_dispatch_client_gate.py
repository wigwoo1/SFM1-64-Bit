"""Authenticate the real dispatch-to-primary-client prerequisite, read only."""
import hashlib,json,sys
from pathlib import Path
from audit_skill_config_command_pipeline import GAME,PIN_ENGINE
from verify_sliding_door_spawn import verify_installed_ranges
from pe_image import Image
ROOT=Path(__file__).resolve().parent.parent
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 out=Path(sys.argv[1]).resolve();assert out.is_relative_to(Path('D:/SFM64-development-tests').resolve());out.mkdir(parents=True,exist_ok=False)
 prior=Path('D:/SFM64-development-tests/20261130-empty-executor-final/verify-xy9mimcd/results.json')
 assert sha(prior)=='76d630a9d441ff2e08e2f515c535e2c4416a3aed71ac0d7280e83b67e88b7f8b'
 guards=json.loads(prior.read_text())['guarded_inputs'];assert all(sha(p)==h for p,h in guards.items())
 engine_path=GAME/'bin/engine.dll';assert sha(engine_path)==PIN_ENGINE
 engine,spans=verify_installed_ranges(engine_path,out/'dispatch.local.txt',[
 ('whole dispatch',0x10144a00,0x10144d4a),('whole client-state predicate',0x1017da60,0x1017da88),('whole primary client getter',0x100832d0,0x100832d9)])
 assert engine.word(0x103ffaa4)==0
 # Engine .data virtual tail is BSS. This private image has no engine-wide
 # initialization; the proven empty executor never used these state globals.
 try:engine.offset(0x1060d4ec)
 except ValueError:pass
 else:raise RuntimeError('expected zero-filled state global changed backing')
 provider_path=GAME/'bin/vstdlib.dll';provider=Image(provider_path)
 assert provider.word(0x10023754+14*4)==0x10003640
 result=dict(status='VERIFIED_STATIC_CLIENT_INITIALIZATION_GATE',engine_sha256=PIN_ENGINE,provider_sha256=sha(provider_path),spans=spans,
  facts=['Dispatch10144A00 invokes actual VEngineCvar007 slot14 lookup then unconditionally calls1017DA60 at10144ABA before ordinary command dispatch.',
  'In current private image1060D4EC is zero-filled BSS, below2; predicate calls100832D0.',
  'Getter100832D0 returns [103FFAA4]+8. Installed initial103FFAA4 is zero; predicate dereferences getter+150, hence address158 for the uninitialized private image.',
  'Changing command flags alone cannot bypass this earlier state predicate. Actual client construction/install is required before ordinary dispatch can be claimed.'],
  unverified=['Primary client construction/install/retirement','registered authored command constructor and callbacks','populated executor/tokenizer/forwarding','native64 executor/config helper'],
  non_actions=['no original code execution in this audit','no original writes or SFM control','no mock client or forced state branch','no editor rebuild'],protected_hash_count=len(guards))
 assert sha(engine_path)==PIN_ENGINE and all(sha(p)==h for p,h in guards.items())
 (out/'results.json').write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(receipt=str(out/'results.json'),sha256=sha(out/'results.json'),status=result['status']),indent=2))
if __name__=='__main__':main()
