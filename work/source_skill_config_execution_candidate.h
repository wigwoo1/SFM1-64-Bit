#pragma once
#include "source_config_execution_candidate.h"
#include "source_rules_skill_candidate.h"
#include "source_pending_string_control_candidate.h"
// Logical pre-system-start skill helper. This is not a GlobalState/ConVar ABI.
struct SourceSkillConfigExecutionCandidate {
 struct Entry {std::string name,map;int32_t state;};
 struct Setting:SourceConsoleRegistrationNodeCandidate {SourcePendingStringControlCandidate control;};
 SourceConfigExecutionCandidate execution;SourceRulesSkillCandidate skill;
 std::vector<Entry> entries;Setting* setting=nullptr;
 unsigned helperCalls=0,executorCalls=0;
 void executeConfigWithSuffix(const std::vector<std::string>& args){
  if(args.size()!=2||args[1].size()<=4||args[1].compare(args[1].size()-4,4,".cfg")!=0)throw std::runtime_error("only verified .cfg spelling accepted");
  auto normalized=args;normalized[1].resize(normalized[1].size()-4);
  execution.executeConfig(normalized); // Frozen basename validation still applies.
 }
 bool invoke(bool force,const std::string& map){
  ++helperCalls;
  auto found=std::find_if(entries.begin(),entries.end(),[](const Entry& e){return e.name=="skill.cfg";});
  if(!force&&found!=entries.end())return false;
  if(found==entries.end())entries.push_back({"skill.cfg",map,1});
  if(!setting||!setting->registered||execution.core.registry.find("skill")!=setting||setting->control.stage!=1)throw std::runtime_error("registered skill setting required");
  skill.set(setting->control.integer,[](int32_t){}); // Proven base change callback has no effects.
  execution.enqueue("exec skill"+std::to_string(skill.get())+".cfg\n");
  execute();return true;
 }
 void execute(){execution.execute();++executorCalls;}
};
