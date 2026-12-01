"""New Init profile with all frozen construction/teardown assertions retained.

Command/tick/history expectations change explicitly for the forced second skill
execution. Existing accepted probes/candidates/oracles remain untouched.
"""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

DELIVERIES='''{{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"},{"owned_observe","listen-config"},{"owned_observe","map-config"},{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"}}'''
HOOKS='''{"owned_observe cfg-first","owned_observe cfg-second \\"two words\\"","owned_observe cfg-second \\"two words\\"","owned_observe listen-config","owned_observe listen-config","owned_observe map-config","owned_observe map-config","owned_observe cfg-first","owned_observe cfg-second \\"two words\\"","owned_observe cfg-second \\"two words\\""}'''

def oracle_source():
    text=(ROOT/'unified_final_rules_test_oracle.py').read_text()
    text=replace_once(text,"callbacks=[['owned_observe','cfg-first'],['owned_observe','cfg-second','two words'],['owned_observe','listen-config'],['owned_observe','map-config']]",
      "callbacks=[['owned_observe','cfg-first'],['owned_observe','cfg-second','two words'],['owned_observe','listen-config'],['owned_observe','map-config'],['owned_observe','cfg-first'],['owned_observe','cfg-second','two words']]")
    anchor="'owned_observe map-config','owned_observe map-config']"
    text=replace_once(text,anchor,"'owned_observe map-config','owned_observe map-config','owned_observe cfg-first','owned_observe cfg-second \"two words\"','owned_observe cfg-second \"two words\"']")
    text=replace_once(text,'tick=(0,1,2,2)[phase]','tick=(0,1,3,3)[phase]')
    text=replace_once(text,'count=(0,2,4,4)[phase];observations=(0,3,7,7)[phase]','count=(0,2,6,6)[phase];observations=(0,3,10,10)[phase]')
    text=replace_once(text,"w('config_reads',(0,1,3,3)[phase])","w('config_reads',(0,1,4,4)[phase])")
    return '// Independent new forced-Init expected sequence, not reference output.\n'.replace('//','#')+text

INVOKE=r''' std::ofstream initStates(std::string(argv[5])+".init-states.bin",std::ios::binary),initCalls(std::string(argv[5])+".init-calls.bin",std::ios::binary);require(bool(initStates)&&bool(initCalls),"Init observation streams open");
 finalSnapshot(initStates,1,inherited,image,rulesIdentity);
 recordingObserver.configure(false);recordingObserver.entries[3]=uint32_t(uintptr_t(inherited.server.at(0x101505e0)));observingFinalInit=true;recordingObserver.configure(true);
 auto* initTable=*reinterpret_cast<uintptr_t**>(inherited.rules);require(initTable[1]==uintptr_t(inherited.server.at(0x101505e0)),"actual final virtual4 Init target");
 require(reinterpret_cast<bool(__thiscall*)(void*)>(initTable[1])(inherited.rules),"actual full final Init succeeds");
 recordingObserver.configure(false);observingFinalInit=false;recordingObserver.entries[3]=0x100acd50;recordingObserver.configure(true);
 require(finalInitPhase==4&&finalInitTrace.size()==4,"whole original Init/thunk/helper/return observed");for(const auto& row:finalInitTrace)for(auto value:row)emit(initCalls,value);
 inherited.check();finalSnapshot(initStates,2,inherited,image,rulesIdentity);initStates.close();initCalls.close();require(bool(initStates)&&bool(initCalls),"Init streams close");
 require(configOpens==4&&recorderCalls[0]==10&&recorderCalls[1]==10&&recorderCalls[3]==0,"forced Init executes pending listen/map then second skill config");
 for(unsigned i=0;i<5;++i){auto* b=image.base+0x6297b0+i*0x2554;require(rd<uint32_t>(b,0x2034)==2&&rd<uint32_t>(b,0x2020)==0&&rd<uint8_t>(b,0x2048)==0,"Init drains actual pending queue and advances one tick");}
'''

def reference_source():
    text=(ROOT/'probe_started_public_rules_reference.cpp').read_text()
    text=replace_once(text,'#include "started_public_rules_reference_cache_fixture.h"','#include "started_public_rules_reference_cache_fixture.h"\n#include "final_rules_init_reference_observation_fixture.h"')
    text=replace_once(text,'configOpens==1?"{*}cfg/listenserver.cfg":"{*}cfg/owned_map.cfg"','configOpens==1?"{*}cfg/listenserver.cfg":configOpens==2?"{*}cfg/owned_map.cfg":"{*}cfg/skill1.cfg"')
    text=replace_once(text,'},observePublicRulesCreation};recordingObserver.configure(true);','},observeFinalInitRecorder};recordingObserver.configure(true);')
    call=' reinterpret_cast<void(__thiscall*)(void*)>(queueEngineTable[0x98/4])(queueEngineObject);'
    text=replace_once(text,call,INVOKE+call)
    old='{{"owned_observe","cfg-first"},{"owned_observe","cfg-second","two words"},{"owned_observe","listen-config"},{"owned_observe","map-config"}}'
    text=replace_once(text,old,DELIVERIES)
    old='{"owned_observe cfg-first","owned_observe cfg-second \\"two words\\"","owned_observe cfg-second \\"two words\\"","owned_observe listen-config","owned_observe listen-config","owned_observe map-config","owned_observe map-config"}'
    text=replace_once(text,old,HOOKS)
    text=replace_once(text,'configOpens==3&&recorderCalls[0]==7&&recorderCalls[1]==7','configOpens==4&&recorderCalls[0]==10&&recorderCalls[1]==10')
    text=replace_once(text,'rd<uint32_t>(b,0x2034)==2&&rd<uint8_t>(b,0x2048)==0','rd<uint32_t>(b,0x2034)==3&&rd<uint8_t>(b,0x2048)==0')
    text=replace_once(text,'\\\"commands_dispatched\\\":4,\\\"config_opens\\\":3,\\\"recorder_calls\\\":7','\\\"commands_dispatched\\\":6,\\\"config_opens\\\":4,\\\"recorder_calls\\\":10')
    return '// TEST ONLY actual late final Init with full native-comparable lifecycle.\n'+text

def build_reference_source():
    return (ROOT/'build_started_public_rules_reference.cmd').read_text().replace('probe_started_public_rules_reference.cpp','probe_final_rules_init_reference.cpp').replace('started_public_rules_reference_x86','final_rules_init_reference_x86')

def verifier_reference_source():
    text=(ROOT/'verify_started_public_rules_reference.py').read_text()
    text=replace_once(text,'from started_public_rules_test_adaptation import fixture_source,snapshot_source,probe_source,build_source',
      'from started_public_rules_test_adaptation import fixture_source,snapshot_source\nfrom final_rules_init_test_adaptation import reference_source as probe_source,build_reference_source as build_source,oracle_source')
    text=replace_once(text,'from verify_unified_final_rules_reference import oracle,extra_fields,',
      'from final_rules_init_test_oracle import oracle\nfrom verify_unified_final_rules_reference import extra_fields,')
    text=replace_once(text,"TEST/'20261201-native-public-rules-accepted/verify-1e4dr9v8/results.json':'d6811c2cd0a81fd9330cb742a3790b2761f581daff5f1f0e018ba13990e8d18a'}",
      "TEST/'20261201-native-public-rules-accepted/verify-1e4dr9v8/results.json':'d6811c2cd0a81fd9330cb742a3790b2761f581daff5f1f0e018ba13990e8d18a',\n TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json':'454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a'}\nEXPECTED_RESULT=dict(EXPECTED_RESULT,commands_dispatched=6,config_opens=4,recorder_calls=10)")
    text=text.replace('probe_started_public_rules_reference.cpp','probe_final_rules_init_reference.cpp').replace('build_started_public_rules_reference.cmd','build_final_rules_init_reference.cmd').replace('verify_started_public_rules_reference.py','verify_final_rules_init_reference.py').replace('started_public_rules_reference_x86.exe','final_rules_init_reference_x86.exe')
    text=replace_once(text,"'verify_final_rules_init_reference.py'):visit", "'verify_final_rules_init_reference.py','final_rules_init_reference_observation_fixture.h','final_rules_init_test_adaptation.py','final_rules_init_test_oracle.py'):visit")
    text=replace_once(text,'    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)',
      '''    assert (ROOT/'work/final_rules_init_test_oracle.py').read_text()==oracle_source()
    from verify_sliding_door_spawn import verify_installed_ranges
    im,init_spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'final-init-services.local.txt',[
      ('whole actual Init',0x101505e0,0x101505ef),('whole A8 forwarding thunk',0x10179040,0x10179049),
      ('whole forced skill/config helper',0x10150790,0x1015087c),('whole processed-entry insertion',0x1015c950,0x1015c9f1),
      ('whole processed-entry wrapper',0x1015ca00,0x1015ca1b),('whole skill getter',0x10150950,0x10150956),('whole skill setter',0x10150960,0x1015099a)])
    assert [im.word(0x10506404+o) for o in (4,0xa8,0xbc,0xc4)]==[0x101505e0,0x10179040,0x10150950,0x10150960]
    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)''')
    text=replace_once(text,"    streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started}",
      "    init_states=init_state_oracle(primary,labels);init_calls=init_call_oracle()\n    streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started,'init-states':init_states,'init-calls':init_calls}")
    text=replace_once(text,"compare(str(wire)+'.started.bin',started)",
      "compare(str(wire)+'.started.bin',started);compare(str(wire)+'.init-states.bin',init_states);compare(str(wire)+'.init-calls.bin',init_calls)")
    text=text.replace('VERIFIED_BOUNDED_ORIGINAL_STARTED_PUBLIC_RULES_NATIVE_STARTED_PENDING','VERIFIED_BOUNDED_ORIGINAL_FULL_FINAL_INIT_NATIVE_INIT_PENDING')
    text=replace_once(text,'static_evidence=evidence,dispatch_evidence=dispatch_evidence,','static_evidence=evidence,dispatch_evidence=dispatch_evidence,init_spans=init_spans,')
    text=text.replace("'original x86 reference only;native full final/public profile still pre-start-only;no native started adapter/editor integration claim'","'original x86 Init reference only;native constructor/retirement is verified separately,but late Init/editor integration not claimed by this receipt'")
    text=text.replace('or final Init virtual4 call after creation','or full world initialization beyond selected actual final Init call')
    text=replace_once(text,"verified=['genuine nonempty config startup before actual registered public final factory with real cache/3original model-owned empty sections'",
      "verified=['actual full final virtual4 Init/A8/force-true skill helper and actual boolean return execute intact;four resumed entry observations;two additional full owner/queue states and independent Init call wire checked','forced second skill execution drains pending listen/map before second skill file;6ordinary callbacks/4file opens/10recording hooks and final3ticks independently checked','genuine nonempty config startup before actual registered public final factory with real cache/3original model-owned empty sections'")
    text=text.replace('full owner/service/team/publication plus7started states','full lifecycle plus actual final Init,7started states and2Init states')
    text=replace_once(text,'def main(directory):',INIT_ORACLE_HELPERS+'\ndef main(directory):')
    return '# New explicit forced-final-Init profile; setup/guards retained.\n'+text

INIT_ORACLE_HELPERS='''def init_state_oracle(primary,labels):
    starts=[next(offset for offset,name in labels if name==f'phase{i}.phase') for i in range(4)]+[len(primary)]
    first=primary[starts[1]:starts[2]];second=bytearray(primary[starts[2]:starts[3]])
    # After Init one forced execution finished (tick2). The subsequent empty
    # explicit execution advances tick3 in the main lifecycle stream.
    positions={name:offset for offset,name in labels}
    for i in range(5):struct.pack_into('<I',second,positions[f'phase2.queue[{i}].tick']-starts[2],2)
    return first+bytes(second)

def init_call_oracle():
    return b''.join(struct.pack('<7I',phase,int(phase<3),int(phase in (1,2)),int(phase==3),0,0,0) for phase in range(4))
'''

if __name__=='__main__':
    for name,body in [('final_rules_init_test_oracle.py',oracle_source()),('probe_final_rules_init_reference.cpp',reference_source()),('build_final_rules_init_reference.cmd',build_reference_source()),('verify_final_rules_init_reference.py',verifier_reference_source())]:
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
