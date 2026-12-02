"""Named composition gate; frozen production/Init sources remain untouched."""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

REFERENCE_DISPATCH=r'''
 std::ofstream preEntityOut(std::string(argv[5])+".preentity.bin",std::ios::binary);require(bool(preEntityOut),"original pre-entity wire opens");combinedPreEntityTrace.reserve(14);
 recordingObserver.configure(false);const auto previousEntries=recordingObserver.entries;const auto previousObserver=recordingObserver.observe;
 recordingObserver.entries={uint32_t(uintptr_t(started.module)+0x1f10),uint32_t(uintptr_t(started.module)+0x2080),uint32_t(uintptr_t(inherited.server.at(0x1002ac90))),0};recordingObserver.observe=&observeCombinedPreEntity;recordingObserver.configure(true);
 reinterpret_cast<void(__cdecl*)(void*)>(inherited.server.at(0x10163360))(inherited.server.at(0x1039f6c0));
 recordingObserver.configure(false);recordingObserver.entries=previousEntries;recordingObserver.observe=previousObserver;recordingObserver.configure(true);
 require(combinedPreEntityTrace.size()==14,"actual two-root dispatcher entry count");for(const auto& row:combinedPreEntityTrace)for(auto value:row)emit(preEntityOut,value);preEntityOut.close();require(bool(preEntityOut),"original pre-entity wire closes");
 for(auto* part:started.parts){require(rd<uint32_t>(part,0xd4)==0x90006,"actual two callback frames retired per section");for(unsigned i=0;i<32;++i)require(rd<uint32_t>(part,0xc+4*i)==0,"all actual original frame slots empty");}
 inherited.check();started.verify();
'''
OWNED_DISPATCH=r'''
 {std::ofstream preEntityOut(std::string(argv[4])+".preentity.bin",std::ios::binary);require(bool(preEntityOut),"native pre-entity wire opens");CombinedPreEntityOwnedObservation preEntityObservation(started,*rules);preEntityObservation.run(preEntityOut);preEntityOut.close();require(bool(preEntityOut),"native pre-entity wire closes");}
'''

def reference_source():
    text=(ROOT/'probe_final_rules_init_reference.cpp').read_text()
    text=replace_once(text,'#include "final_rules_init_reference_observation_fixture.h"','#include "final_rules_init_reference_observation_fixture.h"\n#include "combined_preentity_reference_observation_fixture.h"')
    marker='require(bool(initStates)&&bool(initCalls),"Init streams close");'
    return '// TEST ONLY real config+final pre-entity composition after actual Init.\n'+replace_once(text,marker,marker+REFERENCE_DISPATCH)

def owned_source():
    text=(ROOT/'probe_final_rules_init_owned.cpp').read_text()
    text=replace_once(text,'#include "final_rules_init_owned_observation_fixture.h"','#include "final_rules_init_owned_observation_fixture.h"\n#include "combined_preentity_owned_observation_fixture.h"')
    marker='require(bool(initStates)&&bool(initCalls),"native Init streams close");'
    return '// TEST ONLY actual native config+final callback composition.\n'+replace_once(text,marker,marker+OWNED_DISPATCH)

def build_reference_source():
    return (ROOT/'build_final_rules_init_reference.cmd').read_text().replace('probe_final_rules_init_reference.cpp','probe_combined_preentity_reference.cpp').replace('final_rules_init_reference_x86','combined_preentity_reference_x86')

def build_owned_source():
    return (ROOT/'build_final_rules_init_owned.cmd').read_text().replace('probe_final_rules_init_owned.cpp','probe_combined_preentity_owned.cpp').replace('final_rules_init_owned_x64','combined_preentity_owned_x64')

def dispatch_oracle():
    import struct
    rows=[]
    for root in (1,2):
        depths=[0,0,0]
        for section in range(3):rows.append((0,section+1,*depths));depths[section]+=1
        rows.append((2,root,*depths))
        for section in range(3):rows.append((1,section+1,*depths));depths[section]-=1
        assert depths==[0,0,0]
    assert len(rows)==14
    return b''.join(struct.pack('<5I',*row) for row in rows)

def verifier_reference_source():
    text=(ROOT/'verify_final_rules_init_reference.py').read_text()
    text=replace_once(text,'from final_rules_init_test_adaptation import reference_source as probe_source,build_reference_source as build_source,oracle_source',
      'from final_rules_init_test_adaptation import oracle_source\nfrom combined_preentity_test_adaptation import reference_source as probe_source,build_reference_source as build_source,dispatch_oracle')
    text=text.replace('probe_final_rules_init_reference.cpp','probe_combined_preentity_reference.cpp').replace('build_final_rules_init_reference.cmd','build_combined_preentity_reference.cmd').replace('verify_final_rules_init_reference.py','verify_combined_preentity_reference.py').replace('final_rules_init_reference_x86.exe','combined_preentity_reference_x86.exe')
    text=replace_once(text,"TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json':'454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a'}",
      "TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json':'454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a',\n TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json':'ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7'}")
    text=replace_once(text,'((7 if phase else 6)<<16)|6','((9 if phase>=3 else 7 if phase else 6)<<16)|6')
    text=replace_once(text,"'final_rules_init_test_oracle.py'):visit", "'final_rules_init_test_oracle.py','combined_preentity_reference_observation_fixture.h','combined_preentity_test_adaptation.py'):visit")
    anchor='    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)'
    text=replace_once(text,anchor,'    assert im.word(0x1049c31c+0x10)==im.word(0x10506404+0x10)==0x1002ac90\n'+anchor)
    text=replace_once(text,"'init-calls':init_calls}","'init-calls':init_calls,'preentity':dispatch_oracle()}")
    text=replace_once(text,"compare(str(wire)+'.init-calls.bin',init_calls)","compare(str(wire)+'.init-calls.bin',init_calls);compare(str(wire)+'.preentity.bin',streams['preentity'])")
    text=text.replace('VERIFIED_BOUNDED_ORIGINAL_FULL_FINAL_INIT_NATIVE_INIT_PENDING','VERIFIED_BOUNDED_ORIGINAL_COMBINED_PREENTITY_NATIVE_PENDING')
    text=replace_once(text,"verified=['actual full final virtual4", "verified=['actual cached-count dispatcher10163360 via1039F6C0 executes both installed config/final virtual10 RETs inside real3section cache scopes;14entry280byte independent trace and post-dispatch tag9 checked','actual full final virtual4")
    text=text.replace('full lifecycle plus actual final Init,7started states and2Init states','full lifecycle/Init plus both real pre-entity callbacks,8independent streams')
    text=text.replace("'original x86 Init reference only;native constructor/retirement is verified separately,but late Init/editor integration not claimed by this receipt'", "'original x86 combined dispatcher reference;independent native composition and editor integration not claimed by this receipt'")
    return '# New combined config/final pre-entity composition; all prior checks retained.\n'+text

def verifier_owned_source():
    text=(ROOT/'verify_final_rules_init_owned.py').read_text()
    text=replace_once(text,'from final_rules_init_owned_test_adaptation import probe_source,build_source',
      'from combined_preentity_test_adaptation import owned_source as probe_source,build_owned_source as build_source,dispatch_oracle')
    text=replace_once(text,"PINNED=TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json'\nPIN='454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a'",
      "PINNED=TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json'\nPIN='ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7'")
    text=text.replace('probe_final_rules_init_owned.cpp','probe_combined_preentity_owned.cpp').replace('build_final_rules_init_owned.cmd','build_combined_preentity_owned.cmd').replace('verify_final_rules_init_owned.py','verify_combined_preentity_owned.py').replace('final_rules_init_owned_x64.exe','combined_preentity_owned_x64.exe').replace('verify_final_rules_init_reference','verify_combined_preentity_reference')
    text=replace_once(text,"'final_rules_init_owned_test_adaptation.py'):visit", "'final_rules_init_owned_test_adaptation.py','combined_preentity_owned_observation_fixture.h','combined_preentity_test_adaptation.py'):visit")
    text=replace_once(text,"'init-calls':init_call_oracle()}","'init-calls':init_call_oracle(),'preentity':dispatch_oracle()}")
    text=replace_once(text,"compare(str(wire)+'.init-calls.bin',streams['init-calls'])", "compare(str(wire)+'.init-calls.bin',streams['init-calls']);compare(str(wire)+'.preentity.bin',streams['preentity'])")
    text=text.replace('VERIFIED_BOUNDED_NATIVE64_FINAL_INIT_WITH_ACTUAL_SKILL_CONFIG_EXECUTION','VERIFIED_BOUNDED_NATIVE64_COMBINED_CONFIG_FINAL_PREENTITY_DISPATCH')
    text=text.replace('match7independently authored streams','match8independently authored streams').replace('7independent streams,actual native Init/forced config plus full lifecycle','8independent streams,both actual root callbacks/cache scopes and full Init/lifecycle')
    text=replace_once(text,"verified=['actual registered derived native Init", "verified=['actual systems.levelPreEntity dispatches real config/final callbacks through saved-delegated observation wrappers;14actual section/callback entries match original and independent280byte oracle;all3sections finish tag9/free6/depth0','no production candidates modified;temporary native callback/cache observation bindings restored before all existing state/cleanup checks','actual registered derived native Init")
    text=replace_once(text,"'full application/editor integration still pending;", "'higher-level map-copy wrapper101634A0/world/standard entities/model loading are deliberately outside this gate;full application/editor integration still pending;")
    return '# New bounded actual combined pre-entity dispatch profile.\n'+text

if __name__=='__main__':
    for name,body in [('probe_combined_preentity_reference.cpp',reference_source()),('probe_combined_preentity_owned.cpp',owned_source()),('build_combined_preentity_reference.cmd',build_reference_source()),('build_combined_preentity_owned.cmd',build_owned_source()),('verify_combined_preentity_reference.py',verifier_reference_source()),('verify_combined_preentity_owned.py',verifier_owned_source())]:
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
