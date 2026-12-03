"""Static game Init ABI/service-ownership preflight. No original code executed."""
import json,sys,tempfile,re,struct
from pathlib import Path
from datetime import datetime,timezone
from audit_game_service_player_limits import ROOT,TEST,ENGINE,SERVER,sha
from audit_map_plugin_owner_prerequisites import verify_guards,occurrences
from verify_sliding_door_spawn import verify_installed_ranges
PARENT=TEST/'20261203-init-order-audit1/audit-4xpn0tx9/results.json'
PIN='12ba5da6b0f231fe2a6a98a7c5d9d9758c88284209d247a1053fd1997b4d3399'
def main(parent):
 parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve());parent.mkdir(parents=True,exist_ok=True)
 out=Path(tempfile.mkdtemp(prefix='audit-',dir=parent));print(out,flush=True)
 assert sha(PARENT)==PIN;d=json.loads(PARENT.read_text());guard=dict(d['guarded_inputs']);assert len(guard)==8592
 guard[str(PARENT)]=PIN;guard[str(Path(__file__).resolve())]=sha(__file__);verify_guards(guard)
 si,ss=verify_installed_ranges(SERVER,out/'server-inputs.local.txt',[
 ('whole game Init method',0x10146e30,0x101474b9),
 ('whole service binding trampoline',0x1038ba50,0x1038ba59),
 ('whole actual service binder',0x103608c0,0x10360a09),
 ('whole binding disconnect',0x10360a10,0x10360a4d),
 ('whole conditional system-initialization dispatcher',0x1038ea00,0x1038ea4a),
 ('whole conditional system-disconnect dispatcher',0x1038ea50,0x1038ea77),
 ('whole original leaf;not a substituted success stub',0x1002ac90,0x1002ac91)])
 ei,es=verify_installed_ranges(ENGINE,out/'engine-inputs.local.txt',[
 ('whole engine-facing game factory',0x101caa70,0x101caae8),
 ('whole genuine Connect',0x101cdfc0,0x101ce0f7),
 ('whole genuine Disconnect',0x101ce100,0x101ce13c),
 ('four original argument construction window',0x1011d7c5,0x1011d7e6),
 ('selected live globals writes ONLY',0x10180900,0x1018093a)])
 ins={r['address']:r['instruction'] for span in ss+es for r in span['instructions']}
 for at,wanted in {0x1038ba54:'jmp         103608C0',0x10360926:'call        ecx',0x1036092b:'mov         dword ptr [esi],eax',0x10360953:'cmp         edi,1C0h',0x10360a40:'mov         dword ptr [esi],0',0x1002ac90:'ret',0x10146e72:'cmp         dword ptr ds:[106DE1B0h],0',0x10146e81:'ret         10h',0x1014717c:'mov         dword ptr ds:[10635CA0h],ecx',0x101474b6:'ret         10h'}.items():assert ins[at]==wanted,(hex(at),ins.get(at),wanted)
 rows=[dict(index=i,name=si.string(si.word(0x105f1d00+i*8)),cell=hex(si.word(0x105f1d04+i*8))) for i in range(56)]
 assert rows[0]['name']==rows[1]['name']=='VEngineCvar007' and rows[0]['cell']=='0x106de1b0'
 # Factory queries in complete Init: immediate name push followed by first
 # argument call. Authenticate each selected instruction's exact bytes/range.
 queries=[];instructions=[r for span in ss[:1] for r in span['instructions']]
 for i,row in enumerate(instructions):
  if row['instruction']=='call        dword ptr [ebp+8]' and i and instructions[i-1]['instruction'].startswith('push        '):
   text=instructions[i-1]['instruction'];m=re.fullmatch(r'push        ([0-9A-F]+)h',text)
   if m:
    name=si.string(int(m[1],16));queries.append(dict(call=hex(row['address']),name=name,factory_argument=1))
 assert queries and queries[0]['name']=='VEngineServer022'
 direct=out/'direct-init-queries.local.json';direct.write_text(json.dumps(queries,indent=2)+'\n')
 table=out/'bindings.local.json';table.write_text(json.dumps(rows,indent=2)+'\n')
 assert ei.word(0x1040b7f4)==0x101caa70 and all(ei.word(0x104024c8+i*4)==0 for i in range(12))
 assert si.word(0x10495404)==0x10146e30 and si.word(0x10495404+0x20)==0x10142d90
 refs={hex(value):occurrences(ei,value) for value in (0x1040b7f4,0x1066ca74,0x104024c8)}
 facts=[
 dict(status='PROVEN',subject='first argument binding',contract='1038BA50 tail-jumps103608C0,which queries56 name/cell pairs from105F1D00..105F1EC0. Initial no-history path skips nonnull cells,queries actual factories with null status,stores real return and records successful aliases with binding depth. Rebinding path differs;zero-filled service cells are a runtime prerequisite,not assumed from names.'),
 dict(status='PROVEN',subject='first gate is console',contract='106DE1B0 is first VEngineCvar007 table cell;duplicate name also binds106DE1B4. Init checks106DE1B0 after all first calls and returnsfalse/ret16 if null. This immediate failure block does not call binding disconnect or clear previous acquired aliases.'),
 dict(status='PROVEN',subject='other prefix calls corrected',contract='1038EA00 does not consume the passed factory array/count;it conditionally uses existing106DE21C and106DE1D4 plus once flags10704A01/00,with tail path1038EC50.1002AC90 is an ORIGINAL ret leaf,not a generic binder or fabricated stub. Existing handoff role labels were provisional.'),
 dict(status='PROVEN',subject='retirement primitive',contract='10360A10 decrements binding depth106DE294 and clears aliases whose recorded depth matches;it neither releases provider modules nor establishes that every Init failure invokes it. Conditional system dispatcher1038EA50 has separate flag/virtual24 cleanup.'),
 dict(status='PROVEN',subject='fourth argument borrowed',contract='10147179 loads fourth argument and1014717C stores it atserver10635CA0. Engine passes address104024C8;selected10180900 writes engine-owned scalar fields from live clock/tick globals. It is borrowed state,not a returned factory or newly allocated scene owner;full field layout/lifetime remains unverified.'),
 dict(status='PROVEN',subject='first argument factory path',contract='Engine file default1040B7F4=101CAA70. Its first query uses1066CA74 published/cleared by genuine Connect/Disconnect;otherwise optional1066D53C,10060B10 and101EBD20 virtual24 factory fallbacks apply. File-default and raw reference search do not prove no indirect writes or production readiness.'),
 dict(status='OBSERVED_PRIOR',subject='real service availability',contract='Accepted private Connect and module/discovery references use genuine console/filesystem/material/cache providers. They do not execute this56row server binder or full game Init.'),
 dict(status='UNVERIFIED',subject='full callback runtime',contract='Whole function bytes authenticated,but game Init/Shutdown,all provider callbacks and rollback/global ownership not executed. Passing cvar gate alone cannot establish successful Init or native parity.'),
 dict(status='INFERRED',subject='next smallest owner',contract='Before runtime server binding,authenticate engine game-factory fallback manager101EBD20 and optional factory acquisition10060B10. Unknown56row queries may reach those paths;do not substitute appFactory directly or stub fallback results.')]
 for n in ('server-inputs.local.txt','engine-inputs.local.txt','direct-init-queries.local.json','bindings.local.json'):guard[str(out/n)]=sha(out/n)
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for n,h in deps.items():assert sha(ROOT/n)==h,n
 verify_guards(guard)
 result=dict(status='VERIFIED_STATIC_GAME_INIT_INPUTS_RUNTIME_UNVERIFIED',verified_utc=datetime.now(timezone.utc).isoformat(),parent=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),server=str(SERVER),server_sha256=sha(SERVER),engine=str(ENGINE),engine_sha256=sha(ENGINE),server_ranges=ss,engine_ranges=es,bindings=rows,selected_first_argument_queries=queries,input_references=refs,contracts=facts,editor_dependencies_unchanged=543,editor_rebuilt=False,builds=[],executables_run=[],limitations=['Static complete function byte authentication is not runtime correctness or exhaustive callee/lifetime analysis.','Selected direct query inventory covers first-stack-argument immediate-name syntax only;other factory arguments and indirect queries are not exhausted.','No original process/UI/install/session writes;no native/editor integration. Disabled-tracking CRC issue unchanged.'])
 p=out/'results.json';p.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(p),sha256=sha(p),protected_count=len(guard),server_ranges=len(ss),engine_ranges=len(es),bindings=len(rows),selected_queries=len(queries)),indent=2))
if __name__=='__main__':main(sys.argv[1])
