#pragma once
#include "source_command_execution_candidate.h"
// Owned logical extension for the verified disconnected/source4/wait-disabled,
// inactive-recorder profile. It shares one current argument buffer across nested
// config dispatch, matching the observed engine behavior. No original ABI/code.
struct SourceConfigExecutionCandidate {
 using Command=SourceCommandExecutionCandidate::Command;
 SourceCommandExecutionCandidate core;
 std::function<bool(const std::string&,std::string&)> readFile;
 std::vector<std::string> recordingHookTexts;
 std::string currentText;std::vector<std::string> currentArgs;
 unsigned fileReads=0;bool inConfig=false;
 void enqueue(const std::string& text,int32_t delay=0){core.enqueue(text,delay);}
 void dispatch(const SourceCommandQueueCandidate::Command* record){
  currentText=record->text;currentArgs=core.tokenize(currentText);core.consumed.insert(record);
  if(currentArgs.empty())return;
  auto* base=core.registry.find(currentArgs.front());
  if(!base||(base->flags!=0&&base->flags!=0x20000))throw std::runtime_error("command policy outside verified config domain");
  auto* command=static_cast<Command*>(base);if(!command->callback)throw std::runtime_error("missing callback");
  // Freeze callback arguments; nested dispatch deliberately changes the shared
  // current args/text used by the subsequent recording hook.
  const auto args=currentArgs;command->callback(args);
  if(command->flags==0)recordingHookTexts.push_back(currentText);
 }
 void executeConfig(const std::vector<std::string>& args){
  if(!core.processing||inConfig||args.size()!=2||!readFile)throw std::runtime_error("config invocation outside verified domain");
  std::string name=args[1];if(name.empty()||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)
   throw std::runtime_error("only simple relative config basename verified");
  std::string bytes;++fileReads;if(!readFile("cfg/"+name+".cfg",bytes))throw std::runtime_error("missing config behavior unverified");
  if(bytes.size()>1048576||bytes.find('\0')!=std::string::npos)throw std::runtime_error("config extent/encoding outside verified domain");
  inConfig=true;
  try{
   size_t start=0;
   while(start<bytes.size()){
    size_t end=start;while(end<bytes.size()&&(static_cast<unsigned char>(bytes[end])>=32||bytes[end]=='\t'))++end;
    auto line=bytes.substr(start,end-start);if(line.size()>=511)throw std::runtime_error("long config line outside verified queue domain");
    // Same owned queue/parser, but execute only this newly inserted line before
    // returning to the already scheduled queue tail. Do not consume that tail.
    const auto first=core.queue.records.size();core.queue.enqueue(line,core.tick,false);
    const auto last=core.queue.records.size();for(size_t i=first;i<last;++i)dispatch(core.queue.records[i].get());
    start=end;while(start<bytes.size()&&static_cast<unsigned char>(bytes[start])<32)++start;
   }
   inConfig=false;
  }catch(...){inConfig=false;throw;}
 }
 void execute(){
  if(core.processing||core.tick==INT32_MAX)throw std::runtime_error("execution state outside verified config domain");
  core.processing=true;
  try{
   const auto scheduled=core.queue.order();
   for(auto id:scheduled){auto* record=core.queue.records[id].get();if(!core.consumed.count(record)&&record->tick<=core.tick)dispatch(record);}
   ++core.tick;core.processing=false;if(!core.pending()){core.consumed.clear();core.queue.clear();}
  }catch(...){core.processing=false;throw;}
 }
};
