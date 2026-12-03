"""Static-only authenticated map-entry prerequisite audit; never loads DLLs.

This establishes local code contracts, not complete indirect-call reachability
or successful whole-map execution. Private disassembly stays on D:.
"""
import hashlib,json,re,struct,subprocess,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_source_inline_numbering import DUMP
from verify_sliding_door_spawn import verify_installed_ranges

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261203-path-id-crc1/verify-zsf66ybc/results.json'
PIN='fdea94ad8586fa4095b23f907874df785ad4610af1fbedf4479a3d861b5ffb31'
ENGINE=[('whole map entry',0x1011ee10,0x1011f771),
 ('whole whitelist map helper',0x1011cf50,0x1011d1af),
 ('whole pure command',0x1011cda0,0x1011ce6b),
 ('whole lower-level client setter',0x1012da80,0x1012daae),
 ('whole client getter',0x1012dbe0,0x1012dbe7),
 ('whole game-service player limit initialization',0x1011d500,0x1011d64e),
 ('whole bounded maxplayers setter',0x1011de00,0x1011de63),
 ('whole type detector hl2',0x10079c90,0x10079d3b),
 ('whole type predicate hl2',0x10079d40,0x10079d4b),
 ('whole type detector portal',0x10079d50,0x10079dfb),
 ('whole type predicate portal',0x10079e00,0x10079e0b),
 ('startup type and tracking selection window',0x10152970,0x101529ee),
 ('normal server init calls limit initialization window',0x1011d947,0x1011d966),
 ('first map caller argument window',0x1017f57d,0x1017f5b3),
 ('second map caller argument window',0x10180dcc,0x10180de2)]
FILESYSTEM=[('whole tracking setter',0x100019e0,0x10001a1b)]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def pointer_refs(im,target):
 result=[];needle=struct.pack('<I',target)
 for rva,size,raw in im.sections:
  block=im.b[raw:raw+size];at=-1
  while (at:=block.find(needle,at+1))!=-1:result.append(hex(im.base+rva+at))
 return result
def main(directory):
 directory=Path(directory).resolve();assert directory.is_relative_to(TEST)
 directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
 assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8244
 guard[str(PRIOR)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 for b in prior['builds'].values():guard[b['executable']]=b['sha256']
 for p,h in guard.items():assert sha(p)==h,p
 libs=PRIOR.parent/'providers';engine=libs/'engine.dll';fs=libs/'filesystem_stdio.dll'
 assert str(engine) in guard and str(fs) in guard
 im,er=verify_installed_ranges(engine,run/'engine-ranges.local.txt',ENGINE)
 fm,fr=verify_installed_ranges(fs,run/'filesystem-ranges.local.txt',FILESYSTEM)
 instructions={int(row['address']):row['instruction'] for span in er for row in span['instructions']}
 def need(va,text):assert instructions[va]==text,(hex(va),instructions[va],text)
 for va,text in [(0x1011ee92,'call        1011CF50'),(0x1011cf91,'cmp         eax,1'),
  (0x1011cf94,'jle         1011D19E'),(0x1011cfb3,'cmp         dword ptr ds:[1060D21Ch],0'),
  (0x1011cfba,'je          1011D19E'),(0x1011ce02,'mov         dword ptr ds:[1060D21Ch],esi'),
  (0x1011d53a,'call        eax'),(0x1011d645,'call        eax'),
  (0x1011d62e,'mov         dword ptr [edi+00000224h],ebx'),
  (0x1011d634,'mov         dword ptr [edi+00000228h],ebx'),
  (0x101529df,'mov         eax,dword ptr [edx+00000178h]')]:need(va,text)
 assert im.word(0x1034c104+0x14)==0x1012dbe0 and im.word(0x1034c104+0x98)==0x1012da80
 assert fm.word(0x10048074+0x178)==0x100019e0
 assert im.string(0x10351254)=='type' and im.string(0x1035125c)=='singleplayer_only'
 assert im.string(0x103479f8)=='-maxplayers' and im.string(0x10330444)=='hl2' and im.string(0x10330448)=='portal'
 # Direct-call search plus separate all-file-backed-section pointer scan.
 # Neither search proves absence of computed/indirect/external callers.
 full=run/'engine-full-disassembly.local.txt'
 with full.open('wb') as out:subprocess.run([str(DUMP),'/nologo','/disasm:bytes',str(engine)],stdout=out,check=True,timeout=90)
 targets={0x1011cf50:[],0x1011ee10:[],0x1011d500:[],0x1011de00:[],0x1012da80:[]}
 for line in full.read_text().splitlines():
  m=re.match(r'\s+([0-9A-F]{8}):\s+E8 ((?:[0-9A-F]{2} ){3}[0-9A-F]{2})\s+call\s+([0-9A-F]{8})\s*$',line)
  if not m:continue
  va,target=int(m[1],16),int(m[3],16)
  if target not in targets:continue
  offset=im.offset(va);assert im.b[offset]==0xe8 and va+5+struct.unpack_from('<i',im.b,offset+1)[0]==target
  targets[target].append(hex(va))
 assert targets[0x1011cf50]==['0x1011ee92'] and targets[0x1011ee10]==['0x1017f5a6','0x10180dd9']
 refs={hex(target):dict(decoded_direct_calls=sites,absolute_pointer_occurrences=pointer_refs(im,target)) for target,sites in targets.items()}
 assert refs['0x1012da80']['absolute_pointer_occurrences']==['0x1034c19c']
 facts=[
  dict(status='STATIC_PROVEN',contract='Whitelist loader retires old rules, skips clients<=1 or pure0; no explicit tracking guard in the authenticated helper.',evidence=['0x1011cf50..0x1011d1af']),
  dict(status='STATIC_PROVEN',contract='Map entry passes its existing server receiver/map name to whitelist helper early; dependencies before call include command-line API, server virtual5C and branch-specific service calls. Entire map authenticated but not executed.',evidence=['0x1011ee10..0x1011f771']),
  dict(status='STATIC_PROVEN',contract='Startup reads gameinfo type; singleplayer_only selects tracking false, other type selects true, failed load skips selection. Actual setter warns on repeat but still writes byte-converted argument; not a hard immutable switch.',evidence=['0x10152970..0x101529ee','filesystem0x100019e0..0x10001a1b']),
  dict(status='STATIC_PROVEN',contract='Lower-level setter clamps1..64 only, unlike normal initializer which calls game-service global1066CA8C virtual0 for min/max/default player limits, uses -maxplayers and conditional overrides, then dispatches server virtual98. Maxplayers command uses separate bounded helper.',evidence=['0x1011d500..0x1011d64e','0x1012da80..0x1012daae','0x1011de00..0x1011de63']),
  dict(status='STATIC_PROVEN',contract='Limit initializer forces1 only when hl2/portal predicate true and server virtual5C false; these predicates have service/command-line inputs. No proven equivalence to gameinfo singleplayer_only.',evidence=['0x10079c90..0x10079e0b','0x1011d60d..0x1011d63a']),
  dict(status='PRIOR_RUNTIME_OBSERVED',contract='Earlier private failure forcibly used lower-level maxclients2/pure1 after disabled-tracking startup. Mechanism verified in prior receipt, not rerun here.',evidence=[str(TEST/'20261202-whitelist-tracking-failure4/verify-bqwp3483/results.json')]),
  dict(status='UNVERIFIED',contract='Normal SFM reachability of disabled-tracking plus clients>1/pure1; actual game provider player-limit outputs, type predicates and real caller lifecycle must be established before claiming unreachable or repaired.',evidence=[])]
 for p,h in guard.items():assert sha(p)==h,p
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for p,h in deps.items():assert sha(ROOT/p)==h,p
 result=dict(status='VERIFIED_STATIC_LOCAL_CALLER_CONTRACTS_GLOBAL_REACHABILITY_UNVERIFIED',verified_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=guard,ranges=dict(engine=er,filesystem=fr),call_and_pointer_search=refs,contracts=facts,editor_dependencies_unchanged=543,builds=[],executables_run=[],limitations=['Static verification only; no build, runtime, original DLL load, original SFM launch/control or editor test. No production change.','Direct-call decoding and pointer occurrence search are complementary evidence, not exhaustive indirect/computed/cross-module caller analysis.','Whole map execution remains gated on real game-service identities/limits, initialized server/world/edicts and complete callback lifetimes.'])
 receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),guarded=len(guard),references=refs),indent=2))
if __name__=='__main__':main(sys.argv[1])
