#pragma once
#include "source_base_game_rules_candidate.h"
#include "source_game_system_membership_candidate.h"
#include "source_skill_config_execution_candidate.h"
#include "source_voice_commands_candidate.h"
// Independently owned pre-system-start profile. The frozen base candidate's
// started-system precondition remains intact; this adapter handles the newly
// authenticated pre-start branch using its typed root/context/leaf state.
struct SourceInheritedRulesServicesCandidate {
 SourceBaseRulesContextCandidate base;SourceGameSystemMembershipCandidate systems;
 // The processed-config table is an ordinary root system, distinct from the
 // per-frame rules root. Both pre-start pending identities survive retirement.
 SourceRootGameSystemCandidate configRoot;uintptr_t ordinaryDeferred=0;
 SourceSkillConfigExecutionCandidate skill;
 std::array<SourceSkillConfigExecutionCandidate::Setting,4> controls;
 std::array<uint8_t,16> buffer{};uint32_t serviceHeader=0;uint32_t module=0;
 bool retired=false;
 static void resetBounds(SourceBaseRulesContextCandidate& c){
  for(unsigned i=0;i<9;++i)c.bounds[i]=0;
  for(unsigned i:{9u,10u,11u,18u,20u})c.bounds[i]=UINT32_MAX;
  for(unsigned i:{12u,13u,15u,16u,19u})c.bounds[i]=0;
  c.bounds[14]=0x7f7fffffu; // bounds17 is deliberately preserved.
 }
 SourceInheritedRulesServicesCandidate(){
  static const char name[]="CGlobalState";
  configRoot.identity=uintptr_t(&configRoot);configRoot.name=uintptr_t(name);configRoot.stage=1;ordinaryDeferred=configRoot.identity;
  base.service.header=uintptr_t(&serviceHeader);resetBounds(base);
  module=skill.execution.core.registry.allocateModule();
  const char* names[]={"skill","servercfgfile","lservercfgfile","nextlevel"};
  const char* defaults[]={"1","server.cfg","listenserver.cfg",""};
  for(unsigned i=0;i<4;++i){auto& v=controls[i];v.name=names[i];v.owner=module;v.flags=i==0?0x1000080u:i==3?0x104u:0u;v.control.construct(defaults[i]);skill.execution.core.registry.add(v);}
  skill.setting=&controls[0];
 }
 SourceInheritedRulesServicesCandidate(const SourceInheritedRulesServicesCandidate&)=delete;
 SourceInheritedRulesServicesCandidate& operator=(const SourceInheritedRulesServicesCandidate&)=delete;
 void retire(){
  if(retired||base.currentRules)throw std::runtime_error("rules must retire before services");
  skill.execution.core.registry.unregisterModule(module);
  for(size_t i=controls.size();i>0;--i)controls[i-1].control.retire();
  skill.setting=nullptr;skill.entries.clear();configRoot.stage=2;retired=true;
 }
};
template<class Memory>struct SourceInheritedRulesCandidate {
 SourceInheritedRulesServicesCandidate& services;SourceBaseGameRulesCandidate base;
 SourceVoiceCommandsCandidate<Memory> voices;bool live=false;
 explicit SourceInheritedRulesCandidate(SourceInheritedRulesServicesCandidate& s,Memory& memory):services(s),voices(memory){}
 SourceInheritedRulesCandidate(const SourceInheritedRulesCandidate&)=delete;
 SourceInheritedRulesCandidate& operator=(const SourceInheritedRulesCandidate&)=delete;
 template<class Files,class Diagnostic>static std::unique_ptr<SourceInheritedRulesCandidate> create(SourceInheritedRulesServicesCandidate& s,Memory& memory,Files& files,Diagnostic diagnostic){
  auto owner=std::make_unique<SourceInheritedRulesCandidate>(s,memory);owner->construct(files,diagnostic);return owner;
 }
 template<class Files,class Diagnostic>void construct(Files& files,Diagnostic diagnostic){
  auto& s=services;if(live||base.root.stage||s.retired||s.systems.started||s.base.currentRules)throw std::runtime_error("fresh pre-start rules required");
  static const char name[]="CGameRules";
  s.systems.construct(base.root,uintptr_t(this),uintptr_t(name));s.base.currentRules=uintptr_t(this);
  s.base.service.buffer=uintptr_t(s.buffer.data());s.base.service.limit=1;SourceInheritedRulesServicesCandidate::resetBounds(s.base);base.live=live=true;
  s.skill.invoke(true,"");
  // The tested genuine nondedicated profile selects the registered listen control.
  auto& cfg=s.controls[2];if(!cfg.registered||cfg.control.stage!=1||(cfg.flags&0x1000))throw std::runtime_error("listen config policy outside verified domain");
  const std::string filename(reinterpret_cast<const char*>(cfg.control.bytes.data()));
  if(!filename.empty()){diagnostic("Executing listen server config file");s.skill.execution.enqueue("exec "+filename+"\n");}
  s.controls[3].control.set("");
  if(!voices.load(files,[](SourceVoiceCommandDiagnosticCandidate,const std::string&){throw std::runtime_error("voice diagnostic outside constructed profile");}))throw std::runtime_error("voice load failure outside verified profile");
 }
 void destroy(){
  if(!live)throw std::runtime_error("live inherited rules required");
  voices.clear();services.base.currentRules=0;base.root.stage=2;base.live=live=false;
  // The original pre-start list retains this non-owning identity; no startup or
  // dereference of retired pending identities is supported by this profile.
 }
 ~SourceInheritedRulesCandidate(){if(live)destroy();}
};
