"""Explicit started ownership extension, sharing frozen typed leaf algorithms.

The new services contain one actual borrowed membership service. There is no
old pre-start membership, shadow root, startup flip or copied root state.
"""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

SERVICE=r'''#pragma once
#include "source_final_rules_candidate.h"
// Newly verified construction/retirement profile, not the old pre-start owner.
// Systems/Memory/cache must outlive these services and every registered owner.
template<class Systems>struct SourceStartedFinalRulesServicesCandidate {
 SourceBaseRulesContextCandidate base;Systems& systems;
 SourceRootGameSystemCandidate configRoot;typename Systems::Node configNode;
 SourceSkillConfigExecutionCandidate skill;
 std::array<SourceSkillConfigExecutionCandidate::Setting,4> controls;
 std::array<uint8_t,16> buffer{};uint32_t serviceHeader=0,module=0;bool retired=false;
 std::array<int32_t,32> teamScores{};std::array<std::array<uint8_t,16>,32> teamNames{};
 uint32_t teamCount=0;int32_t maxClients=1;const void* edicts=nullptr;
 unsigned tokenizerCalls=0,playerLookupCalls=0;
 float clock=0;SourceEventSchemaRegistryCandidate eventSchemas;bool preStartNetworkProxyBound=false;
 SourcePendingStringControlCandidate debugControl,restartControl;
 unsigned notificationAttempts=0,deliveredNotifications=0,deliveredEvents=0,eventCreateAttempts=0;
 SourceServerEdictStateCandidate* records=nullptr;size_t recordCount=0;uint32_t tick=120;
 std::string mapName="owned_map";std::array<SourcePendingStringControlCandidate,3> finalControls;
 // Actual installed config Init102468E0=true,PreEntity1002AC90=RET leaves.
 // This does not implement the rest of CGlobalState's save/restore interface.
 static bool initializeConfig(void* context){auto& s=*static_cast<SourceStartedFinalRulesServicesCandidate*>(context);if(s.configRoot.stage!=1)throw std::runtime_error("live config root required");return true;}
 static void preEntityConfig(void* context){auto& s=*static_cast<SourceStartedFinalRulesServicesCandidate*>(context);if(s.configRoot.stage!=1)throw std::runtime_error("live config root required");}
 explicit SourceStartedFinalRulesServicesCandidate(Systems& membership):systems(membership),configNode(configRoot){
  if(systems.started()||systems.count()||systems.count(true)||systems.ordinaryDeferred()||systems.frameDeferredIdentity())throw std::invalid_argument("fresh actual systems required before config construction");
  base.service.header=uintptr_t(&serviceHeader);SourceInheritedRulesServicesCandidate::resetBounds(base);
  module=skill.execution.core.registry.allocateModule();const char* settingNames[]={"skill","servercfgfile","lservercfgfile","nextlevel"};const char* defaults[]={"1","server.cfg","listenserver.cfg",""};
  for(unsigned i=0;i<4;++i){auto& v=controls[i];v.name=settingNames[i];v.owner=module;v.flags=i==0?0x1000080u:i==3?0x104u:0u;v.control.construct(defaults[i]);skill.execution.core.registry.add(v);}skill.setting=&controls[0];
  debugControl.construct("0");restartControl.construct("0");finalControls[0].construct("0");finalControls[1].construct("RED");finalControls[2].construct("BLU");
  static const char name[]="CGlobalState";systems.construct(configNode,uintptr_t(&configRoot),uintptr_t(name),false,this,&initializeConfig,&preEntityConfig);
 }
 SourceStartedFinalRulesServicesCandidate(const SourceStartedFinalRulesServicesCandidate&)=delete;
 SourceStartedFinalRulesServicesCandidate&operator=(const SourceStartedFinalRulesServicesCandidate&)=delete;
 void retire(){
  if(retired||base.currentRules||!systems.started()||systems.count()!=1||systems.count(true)||systems.entry(0)!=configRoot.identity||configRoot.stage!=1)throw std::runtime_error("retire actual rules before config/services");
  for(size_t i=3;i>0;--i)finalControls[i-1].retire();restartControl.retire();debugControl.retire();
  skill.execution.core.registry.unregisterModule(module);for(size_t i=controls.size();i>0;--i)controls[i-1].control.retire();skill.setting=nullptr;skill.entries.clear();systems.retire(configNode);retired=true;
 }
};
'''

def candidate_source():
    old=(ROOT/'source_final_rules_candidate.h').read_text()
    body=old[old.index('template<class Memory,class Memberships,class Teams>'):]
    body=body.replace('SourceFinalRulesCandidate','SourceStartedFinalRulesCandidate').replace('SourceFinalRulesServicesCandidate','SourceStartedFinalRulesServicesCandidate<Systems>')
    body=replace_once(body,'template<class Memory,class Memberships,class Teams>','template<class Memory,class Memberships,class Teams,class Systems>')
    body=replace_once(body,' : SourceRoundRulesCandidate<Memory>','')
    body=replace_once(body,'    using Inherited=SourceInheritedRulesCandidate<Memory>;','''    SourceBaseGameRulesCandidate base;typename Systems::Node rootNode;
    SourceVoiceCommandsCandidate<Memory> voices;bool live=false;
    typename Round::Fields round;SourceRoundStateDescriptorCandidate pregame;SourceRulesTimeEventCandidate mapTime;
    uint16_t word24=0,word227=0;uint8_t flag26=0;std::array<uint8_t,512> teamList{};
    static uint32_t floatBits(float value){return Round::floatBits(value);}
    // Late-added roots are registered without automatically invoking Init.
    // Refuse the unverified final Init instead of faking generic bool success.
    static bool initializeOutsideProfile(void*){throw std::logic_error("final Init requires its own original reference gate");}
    static void knownPreEntity(void* context){auto& s=*static_cast<SourceStartedFinalRulesCandidate*>(context);if(!s.live||s.base.root.stage!=1)throw std::runtime_error("live final callback owner required");}
''')
    body=replace_once(body,':Round(s,m),finalServices(s),memberships(eventMemberships),teams(manager){}',
      ':rootNode(base.root),voices(m),finalServices(s),memberships(eventMemberships),teams(manager){}')
    body=replace_once(body,'s.base.currentRules||s.systems.started||',
      's.base.currentRules||!s.systems.started()||s.systems.ordinaryDeferred()||s.systems.frameDeferredIdentity()||s.systems.count()!=1||s.systems.count(true)||s.configRoot.stage!=1||s.systems.entry(0)!=s.configRoot.identity||')
    body=body.replace('final factory requires the verified fresh zero-clock/free-edict1 pre-start profile','final factory requires actual started systems with one live config root and verified fresh zero-clock/free-edict1 data')
    body=replace_once(body,'s.systems.construct(this->base.root,uintptr_t(this),uintptr_t(name));',
      's.systems.construct(rootNode,uintptr_t(this),uintptr_t(name),true,this,&initializeOutsideProfile,&knownPreEntity);')
    body=replace_once(body,'uintptr_t(static_cast<Inherited*>(this))','uintptr_t(&this->base)')
    body=replace_once(body,'Inherited::destroy();finalReady=false;',
      'voices.clear();safetyRetireRoot();finalReady=false;')
    body=replace_once(body,'    ~SourceStartedFinalRulesCandidate(){if(this->live)destroy();}',
      '    void safetyRetireRoot(){finalServices.systems.retire(rootNode);finalServices.base.currentRules=0;base.live=live=false;}\n'
      '    ~SourceStartedFinalRulesCandidate(){if(this->live)destroy();}')
    body=replace_once(body,'Round::emitExtra(roundStream);','emitRoundExtra(roundStream);')
    # Reuse exact deterministic round-state helpers/wire, no inherited service
    # object or copied root is constructed just to access these leaf operations.
    round_text=(ROOT/'source_round_rules_candidate.h').read_text()
    helpers=round_text[round_text.index('    void enterPregame(){'):round_text.index('    template<class Files,class Diagnostic>')]
    helpers=helpers.replace('roundServices.clock','finalServices.clock')
    emit=round_text[round_text.index('    void emitExtra(std::ostream& out) const {'):round_text.rindex('\n};')]
    emit=emit.replace('void emitExtra(','void emitRoundExtra(')
    middle=(ROOT/'source_middle_rules_candidate.h').read_text()
    token=middle[middle.index('    static char* nextToken('):middle.index('    bool lookupPlayer(')]
    body=replace_once(body,'    bool lookupBackedFreePlayer(int index){',helpers+token+'    bool lookupBackedFreePlayer(int index){')
    body=body[:body.rindex('\n};')]+'\n'+emit+'\n};\n'
    body=body.replace('// Same accepted pre-start root/config/voice leaves, now with the actual\n        // nonempty map argument. Do not pass false/null inputs to frozen gates.',
      '// Actual borrowed started membership; unchanged typed config/voice leaves.\n        // No old pre-start service or guard is invoked or temporarily bypassed.')
    return SERVICE+'\n// Full final constructor body preserves the frozen leaf sequence; only the\n// explicit started root/service policy and its lifetime differ.\n'+body

def fixture_source():
    text=(ROOT/'public_rules_creation_owned_test_fixture.h').read_text().replace('SourceFinalRulesServicesCandidate','Services')
    return '// TEST ONLY reuse actual registry/table admission and publication checks.\n'+text

def probe_source():
    text=(ROOT/'probe_public_rules_creation_owned.cpp').read_text()
    text=replace_once(text,'#include "source_final_rules_candidate.h"',
      '#include "source_started_public_rules_owner_candidate.h"\n#include "source_cache_resource_section_candidate.h"\n#include "source_three_cache_sections_candidate.h"\n#include "source_borrowed_root_game_system_dispatch_candidate.h"')
    text=replace_once(text,'using Rules=SourceFinalRulesCandidate<Memory,Memberships,decltype(teamManager)>;',
      'using Cache=SourceCacheResourcesCandidate<Memory>;using Frames=SourceThreeCacheSectionsCandidate<Cache>;using Systems=SourceBorrowedRootGameSystemDispatchCandidate<Memory,Frames>;\n'
      'using Services=SourceStartedFinalRulesServicesCandidate<Systems>;using Rules=SourceStartedFinalRulesCandidate<Memory,Memberships,decltype(teamManager),Systems>;')
    text=text.replace('SourceFinalRulesServicesCandidate','Services')
    text=replace_once(text,'#include "public_rules_creation_owned_test_fixture.h"',
      '#include "started_public_rules_owned_test_fixture.h"\n#include "started_public_rules_owned_observation_fixture.h"')
    text=replace_once(text,' auto services=std::make_unique<Services>();',
      ' Memory cacheMemory;Cache cache(cacheMemory);std::array<Cache::Section*,3> parts{};for(unsigned i=0;i<3;++i)parts[i]=cache.create("Started"+std::to_string(i),{&cacheMemory,&StartedOwnedObservation::noRetirement});Frames frames(cache,parts);Systems systems(cacheMemory,frames);\n'
      ' auto services=std::make_unique<Services>(systems);')
    text=replace_once(text,' require(verifyOwnedCreationTableStandalone()==13,',
      ' StartedOwnedObservation started(cache,parts,s);cache.setObserver({&started,&StartedOwnedObservation::cacheEvent});s.configNode.initialize=&StartedOwnedObservation::initializeConfig;std::ofstream startedOut(std::string(argv[4])+".started.bin",std::ios::binary);require(bool(startedOut),"native started wire opens");started.snapshot(startedOut,0);require(systems.start(),"actual native config startup");started.snapshot(startedOut,1);\n'
      ' require(verifyOwnedCreationTableStandalone()==13,')
    text=replace_once(text,'  word(uint32_t(s.systems.started));require(s.ordinaryDeferred==uintptr_t(&s.configRoot)&&s.configRoot.identity==s.ordinaryDeferred&&s.ordinaryDeferred>UINT32_MAX,"fullwidth distinct global-system pending identity");word(1);word(id(s.systems.deferred));word(s.systems.count);word(s.systems.perFrameCount);',
      '  require(s.systems.started()&&!s.systems.ordinaryDeferred()&&!s.systems.frameDeferredIdentity(),"real drained started membership");word(1);word(0);word(0);word(s.systems.count());word(s.systems.count(true));')
    text=replace_once(text,'constructing=false;publication.checkLiveGuards();',
      'constructing=false;started.rulesIdentity=uintptr_t(rules.get());started.snapshot(startedOut,2);publication.checkLiveGuards();')
    text=replace_once(text,'uintptr_t(static_cast<SourceInheritedRulesCandidate<Memory>*>(rules.get()))',
      'uintptr_t(&rules->base)')
    text=replace_once(text,'s.skill.execute();snapshot(2);','s.skill.execute();started.snapshot(startedOut,3);snapshot(2);')
    text=replace_once(text,'rules.reset();require(memory.active()==0',
      'rules.reset();started.snapshot(startedOut,4);require(memory.active()==0')
    text=replace_once(text,'s.retire();require(s.debugControl.stage==2',
      's.retire();started.snapshot(startedOut,5);systems.close();started.snapshot(startedOut,6);cache.close();cacheMemory.check();require(cacheMemory.active()==0,"native cache/collection storage balanced");startedOut.close();require(bool(startedOut),"native started wire closes");require(s.debugControl.stage==2')
    return '// TEST ONLY actual started config/root policy with full native final/public leaves.\n'+text

def build_source():
    return (ROOT/'build_public_rules_creation_owned.cmd').read_text().replace('probe_public_rules_creation_owned.cpp','probe_started_public_rules_owned.cpp').replace('public_rules_creation_owned_x64','started_public_rules_owned_x64')

if __name__=='__main__':
    for name,body in [('source_started_public_rules_owner_candidate.h',candidate_source()),('started_public_rules_owned_test_fixture.h',fixture_source()),('probe_started_public_rules_owned.cpp',probe_source()),('build_started_public_rules_owned.cmd',build_source())]:
        path=ROOT/name;assert not path.exists(),str(path);path.write_text(body)
