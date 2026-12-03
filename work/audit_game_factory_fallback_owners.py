"""Static fallback ownership and exact future reference admission; no DLL load."""
import json,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,ENGINE,sha
from audit_map_plugin_owner_prerequisites import verify_guards,occurrences
from verify_sliding_door_spawn import verify_installed_ranges
PARENT=TEST/'20261203-init-tail-audit1/audit-x7oqmd_q/results.json'
PIN='f43a3fd7dd62ffaf5dba4f7005f6548cd59c7e90b5d57b63d7fb9cf81a61cc3d'
RANGES=[('whole engine game-facing factory',0x101caa70,0x101caae8),('whole static manager accessor',0x101ebd20,0x101ebd26),('whole factory getter',0x102d9cc0,0x102d9cc4),('whole manager static initializer',0x10311a70,0x10311b63),('whole manager static cleanup',0x10319070,0x103190c1),('manager factory installation window ONLY',0x101ed074,0x101ed0dd),('manager module/factory clear window ONLY',0x101ecade,0x101ecafa),('whole optional client factory getter',0x10060b10,0x10060b16),('whole optional client acquisition',0x10060b20,0x10060ba3),('whole optional client unload',0x10060f30,0x10060f50),('matchmaking acquisition window ONLY',0x101ce6cc,0x101ce749),('matchmaking cleanup window ONLY',0x101ccb5c,0x101ccb8b)]
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 out=Path(tempfile.mkdtemp(prefix='audit-',dir=parent));assert sha(PARENT)==PIN
 guard=dict(json.loads(PARENT.read_text())['guarded_inputs']);assert len(guard)==8602;verify_guards(guard);guard[str(PARENT)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 im,spans=verify_installed_ranges(ENGINE,out/'fallbacks.local.txt',RANGES)
 ins={r['address']:r['instruction'] for s in spans for r in s['instructions']}
 for at,wanted in {0x101ebd20:'mov         eax,1040C988h',0x102d9cc0:'mov         eax,dword ptr [ecx+58h]',0x10311b39:'mov         dword ptr ds:[1040C9E0h],ebx',0x101ed09d:'mov         dword ptr [esi+58h],eax',0x101ed0c9:'mov         dword ptr [esi+58h],ecx',0x101ecaf1:'mov         dword ptr [esi+58h],ebx',0x10060b4b:'mov         dword ptr ds:[104B558Ch],eax',0x10060f40:'mov         dword ptr ds:[104B5594h],eax',0x101ce6f4:'mov         dword ptr ds:[1066D53Ch],eax',0x101ccb7d:'mov         dword ptr ds:[1066D53Ch],ebx'}.items():assert ins[at]==wanted,(hex(at),ins.get(at),wanted)
 assert im.word(0x1040c988)==0x1036a3f4 and im.word(0x1036a3f4+0x24)==0x102d9cc0
 assert im.word(0x1040c9e0)==0
 # These optional cells are PE virtual zero-fill, NOT file-backed words.
 pe=im.u32(60);sections=pe+24+im.u16(pe+20);zero_fill=[]
 for value in (0x104b558c,0x1066d53c):
  matching=[]
  for i in range(im.u16(pe+6)):
   a=sections+i*40;vsize,rva,rawsize=im.u32(a+8),im.u32(a+12),im.u32(a+16)
   if rva+rawsize<=value-im.base and value-im.base+4<=rva+vsize:matching.append(dict(address=hex(value),section_rva=hex(rva),raw_size=rawsize,virtual_size=vsize))
  assert len(matching)==1;zero_fill.extend(matching)
 # No direct clear of optional factory in WHOLE unload; do not infer indirect absence.
 assert all('104B558Ch' not in r['instruction'] for r in spans[9]['instructions'])
 strings={hex(a):im.string(a) for a in (0x10325f0c,0x10325f14,0x10325f00,0x10361660,0x1036166c,0x1036164c)}
 assert list(strings.values())==['client','GAMEBIN','VClient016','matchmaking','matchmaking_ds','MATCHFRAMEWORK_001']
 refs={hex(v):occurrences(im,v) for v in (0x1040c988,0x1040c9e0,0x104b558c,0x1066d53c)}
 facts=[dict(status='PROVEN_LOCAL',subject='static manager exists',contract='Accessor returns1040C988,file-backed vptr1036A3F4 and slot24 resolves whole102D9CC0. Getter reads receiver+58 only;file-backed1040C9E0 is0. Missing final factory can safely return0 under these EXACT live preconditions;not every manager method needs or has admitted initialization.'),dict(status='PROVEN_LOCAL',subject='construction/retirement',contract='Whole10311A70 initializes subobjects,sets+58zero and registers10319070. Whole cleanup restores vptrs and releases embedded storage;global CRT/exit reachability and all subobject methods are not claimed. Runtime probe may admit unchanged file-backed getter state without pretending full constructor execution.'),dict(status='PROVEN_LOCAL',subject='install clear',contract='Selected manager installation stores resolved loaded-module factory at+58,or borrows optional client factory104B558C on fallback. Selected module-release path clears+54/+58/B8. Only the stated windows authenticated;wholemanager loading/shutdown remains unverified.'),dict(status='PROVEN_LOCAL',subject='optional client',contract='Whole10060B20 loads client via GAMEBIN,stores module104B5590,CreateInterface104B558C,VClient016104B5594. Whole10060F30 unloads module and clearsinterface/module/104B559C but does NOT directly clear104B558C. Therefore module absence does not imply safe null factory;no stale pointer call authorized.'),dict(status='PROVEN_LOCAL',subject='matchmaking optional factory',contract='Selected101CE6CC window loads matchmaking or matchmaking_ds via GAMEBIN,stores module1066D538 and factory1066D53C,queriesMATCHFRAMEWORK_001. Selected101CCB5C cleanup unloads then clears module/factory/interface. Full acquisition/cleanup scheduling unverified.'),dict(status='CONDITIONAL_ADMISSION',subject='all56query probe',contract='In next NEW isolated real-Connect reference,assert1066CA74 genuineappfactory;1066D53C=0;104B558C=0;manager1040C988/vptr/getter exact;+58=0 BEFORE/EVERY query. Then whole101CAA70 has no live fallback providers and final getter safely returnsnull for unresolved app queries. Check these conditions,not manual zeroing,force no-service answers or alternatefactory substitution.'),dict(status='UNVERIFIED',subject='runtime binder',contract='No actual56query factory pass or server binder executed here. Existing private retired-image proof cannot substitute for intermediate live preflight. Populated optional factories,manager loading,gameInit/Shutdown and native integration remain unverified.')]
 guard[str(out/'fallbacks.local.txt')]=sha(out/'fallbacks.local.txt');verify_guards(guard)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for n,h in deps.items():assert sha(ROOT/n)==h,n
 d=dict(status='VERIFIED_STATIC_FACTORY_FALLBACK_OWNERS_CONDITIONAL_PROBE_ADMISSION',verified_utc=datetime.now(timezone.utc).isoformat(),parent=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),ranges=spans,binary=str(ENGINE),binary_sha256=sha(ENGINE),strings=strings,optional_cells_pe_zero_fill=zero_fill,pointer_occurrences=refs,contracts=facts,editor_dependencies_unchanged=543,editor_rebuilt=False,builds=[],executables_run=[],limitations=['No DLL/process/UI execution or native implementation;static selected ownership only.','Zero-state live runtime admission is required anew;no guarantee for populated optional factories or complete manager startup.','Direct pointer scans do not prove exhaustive indirect writes/callers.'])
 p=out/'results.json';p.write_text(json.dumps(d,indent=2)+'\n');print(json.dumps(dict(receipt=str(p),sha256=sha(p),protected_count=len(guard),ranges=len(spans)),indent=2))
if __name__=='__main__':main(sys.argv[1])
