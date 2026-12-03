"""Correct repeated-tracking admission using the actual PE import identity.

Static only: an instruction following Error does not prove normal return.
Preserves the preceding evidence and records its interpretation correction.
"""
import json,sys,hashlib,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_map_entry_caller_invariants import ROOT,TEST,sha,FILESYSTEM
from verify_sliding_door_spawn import verify_installed_ranges
PRIOR=TEST/'20261203-map-entry-audit1/audit-ulg1qpe5/results.json'
PIN='1060db56d0f88df44f3d47c77cdf9d0df797f134a7d20faa204bada7cc125623'
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST);directory.mkdir(parents=True,exist_ok=True)
 out=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);guard[str(PRIOR)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 for p,h in guard.items():assert sha(p)==h,p
 fs=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers/filesystem_stdio.dll'
 im,spans=verify_installed_ranges(fs,out/'tracking-admission.local.txt',FILESYSTEM)
 pe=im.u32(60);opt=pe+24;desc=im.offset(im.base+im.u32(opt+104));found=[]
 while im.u32(desc+12):
  module=im.string(im.base+im.u32(desc+12));ilt=im.u32(desc) or im.u32(desc+16);iat=im.u32(desc+16);i=0
  while (hint:=im.word(im.base+ilt+i*4)):
   if im.base+iat+i*4==0x10046214:
    assert not hint&0x80000000;found.append(dict(iat='0x10046214',module=module,symbol=im.string(im.base+hint+2)))
   i+=1
  desc+=20
 assert found==[dict(iat='0x10046214',module='tier0.dll',symbol='Error')]
 assert im.string(0x100464a0)=='CBaseFileSystem::EnableWhitelistFileTracking called more than once.'
 contracts=prior['contracts']
 contracts[2]=dict(status='STATIC_PROVEN_WITH_RETURN_LIMIT',contract='Startup singleplayer_only selects false, other type true, failed load skips tracking selection. Setter old state==-1 takes first-admission store; otherwise invokes actual tier0!Error. A following store is not proof Error returns normally. Repeated writable tracking is NOT established.',evidence=['0x10152970..0x101529ee','filesystem0x100019e0..0x10001a1b','filesystem IAT0x10046214 -> tier0!Error'])
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_STATIC_CALLER_CONTRACTS_WITH_TRACKING_ERROR_CORRECTION',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,prior_receipt=str(PRIOR),prior_receipt_sha256=PIN,tracking_import=found,tracking_ranges=spans,contracts=contracts,call_and_pointer_search=prior['call_and_pointer_search'],editor_dependencies_unchanged=543,builds=[],executables_run=[],correction='Supersedes earlier claim that the setter merely warns and can change tracking. Actual import is Error; normal repeated return remains UNVERIFIED. Original evidence/source preserved.',limitations=prior['limitations']+['No runtime Error invocation or return/termination test; do not admit repeated tracking changes.'])
 receipt=out/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),guarded=len(guard)),indent=2))
if __name__=='__main__':main(sys.argv[1])
