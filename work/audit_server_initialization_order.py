"""Static normal-init order/prerequisites. Never loads an original DLL."""
import json,re,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from audit_game_service_player_limits import ROOT,TEST,ENGINE,SERVER,sha,import_at
from audit_map_plugin_owner_prerequisites import verify_guards
from verify_sliding_door_spawn import verify_installed_ranges
from verify_native_fps_value_parity import DUMPBIN
from audit_map_entry_service_schedule import RANGES as PRIOR_RANGES
PARENT=TEST/'20261203-empty-plugin1/verify-5xt6pyuh/results.json'
PIN='b280ba72fb535c46e3706a42f68f5d60abbaefd7d8f87523f5f740f2de90c060'
RANGES=[('whole normal server initialization',0x1011d650,0x1011d966),
 ('whole module bootstrap wrapper',0x101caef0,0x101cb0b4),
 ('whole acquisition command wrapper',0x1011ce70,0x1011ce8a),
 ('whole guarded game shutdown',0x1011c9d0,0x1011ca10),
 ('whole unload tail trampoline',0x1011c9c0,0x1011c9c5),
 ('whole engine game-facing factory',0x101caa70,0x101caae8),
 ('whole server pre-init',0x1011e1d0,0x1011e208),
 ('selected normal-init caller window',0x10183300,0x1018332a),
 ('selected fallback caller window',0x101905f4,0x1019061d),
 ('whole SourceTV callback',0x1011df00,0x1011df29)]
RANGES += [r for r in PRIOR_RANGES if r[0] in ('whole map entry','whole server mode getter','whole derived server constructor','whole server global initializer','whole fps_max initializer','whole SourceTV initializer','whole deathmatch initializer','startup constructor traversal window')]
FACTS=[
 ('PROVEN','module acquisition is separate','1011CE70 calls101CAEF0; that wrapper conditionally calls101CACA0 unless -noserver. Normal1011D650 requires1066CA84 already nonnull; it does not acquire the module itself.'),
 ('PROVEN','game callback precedes discovery','1011D650 sets latch1060D715 before virtual0 on real game interface1066CA84 at1011D7E4. Four stack arguments in callee order:contents1040B7F4,contents1066CA74,contents1066CA74,address104024C8. No substituted factory equivalence is implied.'),
 ('PROVEN','callback failure is not proved clean','If ALfalse,1011D7EF calls101CA7D0. No explicit unload/latch-clear occurs in this local failure block. Diagnostic return/fatal semantics and actual callback failures are UNVERIFIED.'),
 ('PROVEN','conditional discovery then more services','Without -NoLoadPluginsForClient,1011D821 calls10122FE0 after the Init callback. Then1017F870,1069414C virtual40,game virtual28/24,gameclient virtual48 and1069414C virtual74 occur before1011D95A normal limits. Module/interface presence alone is insufficient.'),
 ('PROVEN','guarded shutdown order','When latch1060D715 nonzero:game virtual28,1016CE40,plugin unloading10122980,game virtual20,normal module unload101CB4A0,then latch clear. Separate1011C9C0 tail-jumps directly to unload; it is not proof of game shutdown parity.'),
 ('PROVEN','local constructor order','On reaching forward CRT traversal,selected server,tv_enable,deathmatch,fps_max table entries occur in that order. Whole production CRT and registration/exit reachability remain UNVERIFIED.'),
 ('PROVEN','map prefix is distinct','Map entry checks the plugin switch with opposite presence condition and server+268 once byte,then derived virtual5C reads byte128 and selects fps_max30 versus parent default before whitelist call1011EE92. No gameinfo/type equivalence proved.'),
 ('OBSERVED','accepted reference compositions only','Parent receipt proves genuine module acquire/empty discovery/unload; earlier profiles prove normal-limit arithmetic and callbacks. They do not execute game Init or prove normal full startup order.'),
 ('INFERRED','next prerequisite priority','Establish real game Init input/factory/global ownership and its first service-binding requirements before attempting a complete normal-init composition.'),
 ('UNVERIFIED','production reachability','No whole game Init/Shutdown,whole map,native integration or disabled-tracking CRC repair is established by this audit.')]
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 out=Path(tempfile.mkdtemp(prefix='audit-',dir=parent));print(out,flush=True)
 assert sha(PARENT)==PIN;prior=json.loads(PARENT.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8587
 guard[str(PARENT)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__)
 guard[str(ROOT/'work/audit_map_entry_service_schedule.py')]=sha(ROOT/'work/audit_map_entry_service_schedule.py')
 verify_guards(guard)
 im,spans=verify_installed_ranges(ENGINE,out/'engine-order.local.txt',RANGES)
 si,ss=verify_installed_ranges(SERVER,out/'server-init-prefix.local.txt',[('game Init prefix ONLY;not complete body',0x10146e30,0x10146e84)])
 ins={r['address']:r['instruction'] for s in spans for r in s['instructions']}
 checks={0x1011d7bc:'mov         byte ptr ds:[1060D715h],1',0x1011d7d7:'push        104024C8h',0x1011d7e4:'call        edx',0x1011d7ef:'call        101CA7D0',0x1011d819:'jne         1011D826',0x1011d821:'call        10122FE0',0x1011d95a:'call        1011D500',0x101cb07e:'call        101CACA0',0x1011c9f1:'call        10122980',0x1011ca01:'call        edx',0x1011ca03:'call        101CB4A0',0x1011ca08:'mov         byte ptr ds:[1060D715h],0',0x101caa7d:'call        dword ptr ds:[1066CA74h]',0x1011ee92:'call        1011CF50'}
 for at,text in checks.items():assert ins[at]==text,(hex(at),ins.get(at),text)
 assert im.word(0x1040b7f4)==0x101caa70 and si.word(0x10495404)==0x10146e30
 assert im.word(0x10348664+0x5c)==0x1000bdc0
 table=[(0x1031b188,0x1030b400,'server'),(0x1031b1d8,0x1030b7c0,'tv_enable'),(0x1031b588,0x1030e290,'deathmatch'),(0x1031b924,0x10310ae0,'fps_max')]
 for cell,target,_ in table:assert im.word(cell)==target
 strings={hex(at):im.string(at) for at in (0x10347ba8,0x1035808c,0x1036087c,0x10360870)}
 assert list(strings.values())==['-NoLoadPluginsForClient','-nogamedll','-noserver','server.dll']
 full=out/'engine-full.local.txt'
 with full.open('wb') as f:subprocess.run([str(DUMPBIN),'/nologo','/disasm:bytes',str(ENGINE)],stdout=f,check=True,timeout=90)
 targets={0x1011d650:[],0x101caca0:[],0x101cb4a0:[],0x101caef0:[],0x1011d500:[]}
 for line in full.read_text().splitlines():
  m=re.match(r'\s+([0-9A-F]{8}):\s+E8 ((?:[0-9A-F]{2} ){3}[0-9A-F]{2})\s+call\s+([0-9A-F]{8})\s*$',line)
  if m and int(m[3],16) in targets:
   at=int(m[1],16);target=int(m[3],16);off=im.offset(at);assert im.b[off]==0xe8 and at+5+struct.unpack_from('<i',im.b,off+1)[0]==target;targets[target].append(hex(at))
 expected={0x1011d650:['0x10183325','0x10190601'],0x101caca0:['0x101cb07e'],0x101cb4a0:['0x1011ca03'],0x101caef0:['0x1011ce76'],0x1011d500:['0x1011d95a','0x1011df20']};assert targets==expected,targets
 refs={}
 for target in targets:
  needle=struct.pack('<I',target);found=[]
  for rva,n,raw in im.sections:
   block=im.b[raw:raw+n];at=-1
   while (at:=block.find(needle,at+1))!=-1:found.append(hex(im.base+rva+at))
  refs[hex(target)]=dict(decoded_direct_calls=targets[target],absolute_pointer_occurrences=found)
 command=import_at(im,0x1031a4d0);assert command==('tier0.dll','CommandLine')
 for name in ('engine-order.local.txt','server-init-prefix.local.txt','engine-full.local.txt'):guard[str(out/name)]=sha(out/name)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for name,wanted in deps.items():assert sha(ROOT/name)==wanted,name
 verify_guards(guard)
 result=dict(status='VERIFIED_STATIC_NORMAL_SERVER_INIT_ORDER_RUNTIME_UNVERIFIED',verified_utc=datetime.now(timezone.utc).isoformat(),parent=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),binary=str(ENGINE),binary_sha256=sha(ENGINE),server=str(SERVER),server_sha256=sha(SERVER),ranges=spans,server_prefix_ranges=ss,selected_constructor_entries=[dict(cell=hex(c),target=hex(t),name=n) for c,t,n in table],strings=strings,command_import=command,call_search=refs,contracts=[dict(status=s,subject=n,contract=c) for s,n,c in FACTS],editor_dependencies_unchanged=543,editor_rebuilt=False,builds=[],executables_run=[],limitations=['Static byte-authenticated local code only. Direct/pointer scans do not exhaust computed,virtual or external callers.','Callback names are descriptive roles;four exact ABI inputs are recorded without inventing semantic equivalence. Full game initialization,global owner structure and callback failure semantics remain unverified.','No new runtime/build/native/editor/rendering claim. Original installation not touched.'])
 receipt=out/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected_count=len(guard),engine_ranges=len(spans),server_prefix_ranges=len(ss),editor_dependencies=543),indent=2))
if __name__=='__main__':main(sys.argv[1])
