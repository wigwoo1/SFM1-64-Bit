"""Explicit initialized owner extends frozen started owner without changing it."""
from pathlib import Path
import re
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

INVOKE=r''' std::ofstream initStates(std::string(argv[4])+".init-states.bin",std::ios::binary),initCalls(std::string(argv[4])+".init-calls.bin",std::ios::binary);require(bool(initStates)&&bool(initCalls),"actual native Init streams open");snapshot(1,initStates);
 ownedInitTrace.reserve(4);rules->setInitObservation(&started,&observeOwnedFinalInit);require(rules->rootNode.initialize==&Rules::initializeRegistered&&uintptr_t(rules->rootNode.initialize)>UINT32_MAX,"actual fullwidth registered derived Init callback");
 require(rules->rootNode.initialize(rules->rootNode.context),"actual native final Init returns after skill/config execution");require(rules->initialized&&rules->initAttempted&&ownedInitTrace.size()==4,"actual full native Init completed");
 for(const auto& row:ownedInitTrace)for(auto value:row)put(initCalls,value);snapshot(2,initStates);initStates.close();initCalls.close();require(bool(initStates)&&bool(initCalls),"native Init streams close");
 {std::ostringstream before(std::ios::binary|std::ios::out),after(std::ios::binary|std::ios::out);snapshot(2,before);bool refused=false;try{rules->rootNode.initialize(rules->rootNode.context);}catch(const std::invalid_argument&){refused=true;}snapshot(2,after);require(refused&&before.str()==after.str()&&s.skill.helperCalls==2&&s.skill.executorCalls==2&&ownedInitTrace.size()==4,"repeated native Init rejected before replaying side effects");++initializationRejections;}
'''

def probe_source():
    text=(ROOT/'probe_started_public_rules_owned.cpp').read_text()
    text=replace_once(text,'#include "source_started_public_rules_owner_candidate.h"','#include "source_initialized_final_rules_candidate.h"')
    text=replace_once(text,'using Rules=SourceStartedFinalRulesCandidate<Memory,Memberships,decltype(teamManager),Systems>;',
      'using Rules=SourceInitializedFinalRulesCandidate<Memory,Memberships,decltype(teamManager),Systems>;')
    text=replace_once(text,'#include "started_public_rules_owned_observation_fixture.h"','#include "started_public_rules_owned_observation_fixture.h"\n#include "final_rules_init_owned_observation_fixture.h"')
    # Make the real existing full-state emitter reusable for extra streams.
    a=text.index(' auto snapshot=[&](unsigned phase){');b=text.index('\n snapshot(0);',a)
    block=text[a:b];block=replace_once(block,'auto snapshot=[&](unsigned phase){','auto snapshot=[&](unsigned phase,std::ostream& wireStream){')
    block=re.sub(r'\bout\b','wireStream',block);text=text[:a]+block+text[b:]
    text=re.sub(r'(?<![.\w])snapshot\(([0-3])\)',r'snapshot(\1,out)',text)
    text=replace_once(text,' publication.checkAdmission();constructing=true;',
      ' unsigned initializationRejections=0;{Rules fresh(s,memory,memberships,teamManager);bool refused=false;try{fresh.initialize();}catch(const std::invalid_argument&){refused=true;}require(refused&&!fresh.initAttempted&&!fresh.initialized&&!s.base.currentRules&&!s.skill.helperCalls&&memory.active()==0,"unconstructed Init rejected without root/publication/queue/file mutation");++initializationRejections;}\n publication.checkAdmission();constructing=true;')
    text=replace_once(text,' s.skill.execute();started.snapshot(startedOut,3);',INVOKE+' s.skill.execute();started.snapshot(startedOut,3);')
    text=replace_once(text,'{"owned.events","cfg/skill1.cfg","scripts/voicecommands.txt","cfg/listenserver.cfg","cfg/owned_map.cfg"}',
      '{"owned.events","cfg/skill1.cfg","scripts/voicecommands.txt","cfg/listenserver.cfg","cfg/owned_map.cfg","cfg/skill1.cfg"}')
    text=replace_once(text,'s.skill.helperCalls==1&&s.skill.executorCalls==2&&e.core.tick==2',
      's.skill.helperCalls==2&&s.skill.executorCalls==3&&e.core.tick==3')
    text=replace_once(text,'\\\"commands_dispatched\\\":4,\\\"config_opens\\\":3,\\\"recorder_calls\\\":7',
      '\\\"commands_dispatched\\\":6,\\\"config_opens\\\":4,\\\"recorder_calls\\\":10')
    text=replace_once(text,'<<publication.creation.postCreateCalls<<"}\\n";',
      '<<publication.creation.postCreateCalls<<",\\\"initialization_rejections\\\":"<<initializationRejections<<"}\\n";')
    return '// TEST ONLY genuine initialized derived final owner,all prior full checks retained.\n'+text

def build_source():
    return (ROOT/'build_started_public_rules_owned.cmd').read_text().replace('probe_started_public_rules_owned.cpp','probe_final_rules_init_owned.cpp').replace('started_public_rules_owned_x64','final_rules_init_owned_x64')

def verifier_source():
    text=(ROOT/'verify_started_public_rules_owned.py').read_text()
    text=replace_once(text,'from started_rules_owner_test_adaptation import candidate_source,fixture_source,probe_source,build_source',
      'from started_rules_owner_test_adaptation import candidate_source,fixture_source\nfrom final_rules_init_owned_test_adaptation import probe_source,build_source')
    text=replace_once(text,'from verify_started_public_rules_reference import primary_oracle,started_oracle',
      'from verify_final_rules_init_reference import primary_oracle,started_oracle,init_state_oracle,init_call_oracle')
    text=replace_once(text,"PINNED=TEST/'20261201-native-borrowed-root-dispatch1/verify-hgspl9mv/results.json'\nPIN='c4d3f36d0f34cee47479a61fecb2ac3ea31ce6966f0901422680756da6d29df5'",
      "PINNED=TEST/'20261201-native-started-public-rules2/verify-2hkn6ro3/results.json'\nPIN='454f82469fd316bc819c5bed40946380764588d2c3cc2fd42f2bbbd64a016f3a'")
    text=text.replace('probe_started_public_rules_owned.cpp','probe_final_rules_init_owned.cpp').replace('build_started_public_rules_owned.cmd','build_final_rules_init_owned.cmd').replace('verify_started_public_rules_owned.py','verify_final_rules_init_owned.py').replace('started_public_rules_owned_x64.exe','final_rules_init_owned_x64.exe').replace('verify_started_public_rules_reference.py','verify_final_rules_init_reference.py')
    text=replace_once(text,"'verify_final_rules_init_owned.py'):visit",
      "'verify_final_rules_init_owned.py','source_initialized_final_rules_candidate.h','final_rules_init_owned_observation_fixture.h','final_rules_init_owned_test_adaptation.py'):visit")
    text=replace_once(text,"streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started}",
      "streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started,'init-states':init_state_oracle(primary,labels),'init-calls':init_call_oracle()}")
    text=replace_once(text,'commands_dispatched=4,config_opens=3,recorder_calls=7,unsupported_rejections=10,public_rejections=16,table_rejections=13,factory_calls=1,post_create_calls=1)',
      'commands_dispatched=6,config_opens=4,recorder_calls=10,unsupported_rejections=10,public_rejections=16,table_rejections=13,factory_calls=1,post_create_calls=1,initialization_rejections=2)')
    text=replace_once(text,"compare(str(wire)+'.started.bin',started)",
      "compare(str(wire)+'.started.bin',started);compare(str(wire)+'.init-states.bin',streams['init-states']);compare(str(wire)+'.init-calls.bin',streams['init-calls'])")
    text=text.replace('5independent streams,real borrowed registration/removal and balanced owners','7independent streams,actual native Init/forced config plus full lifecycle')
    text=text.replace('VERIFIED_BOUNDED_NATIVE64_STARTED_PUBLIC_FINAL_RULES_CONSTRUCTION_RETIREMENT','VERIFIED_BOUNDED_NATIVE64_FINAL_INIT_WITH_ACTUAL_SKILL_CONFIG_EXECUTION')
    text=replace_once(text,"verified=['fresh strict original x86 and independent native x64 builds;zero warnings,two complete runs each match5independently authored streams'",
      "verified=['actual registered derived native Init forwards force-true through typed skill helper and returns true only after real controls/config/queue execution;full actual owner/context/root/function identities','native Init consumes pending listen/map then second skill file,6commands/4files/10recording hooks/3finalticks and unchanged processed-entry/root/whole-owner data match original','unconstructed and repeated Init refuse before side-effect replay;39prior final/public/table refusals retained','fresh strict original x86 and independent native x64 builds;zero warnings,two complete runs each match7independently authored streams'")
    text=replace_once(text,"'late-added final root Init is NOT automatically invoked by construction;native explicit initializer refuses unverified final Init instead of generic success;separate reference must close true101505E0->virtualA8 skill/config effects'",
      "'one direct late Init after public creation and before deferred command execution verified;general repeated/restart/failed Init behavior remains outside domain and repeated native calls deliberately reject'")
    text=replace_once(text,"'known preEntity/post-create are installed RET leaves;general callbacks,initialization retry/replacement/failure/concurrent mutation not verified'",
      "'known preEntity/post-create are installed RET leaves;general callbacks,initialization retry/replacement/failure/concurrent mutation not verified;observer callbacks are optional native test instrumentation,not original C++ABI'")
    text=text.replace('whole config/voice/team/event/queue/control lifetime behavior match original;13table+16public+10final refusals preserved','whole config/voice/team/event/queue/control lifetime behavior match original;13table+16public+10final refusals preserved')
    return '# New actual native final Init profile;prior setup and protections retained.\n'+text

if __name__=='__main__':
    for name,body in [('probe_final_rules_init_owned.cpp',probe_source()),('build_final_rules_init_owned.cmd',build_source()),('verify_final_rules_init_owned.py',verifier_source())]:
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
