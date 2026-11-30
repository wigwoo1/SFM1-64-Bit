#pragma once
#include "source_command_queue_candidate.h"
#include "source_console_registration_candidate.h"
#include <functional>
#include <unordered_set>
#include <limits>
// Bounded logical execution: registered authored commands with flag20000,
// disconnected state and no wait processing/recording/file I/O/reentrant enqueue.
struct SourceCommandExecutionCandidate {
 struct Command : SourceConsoleRegistrationNodeCandidate {std::function<void(const std::vector<std::string>&)> callback;};
 SourceConsoleRegistryCandidate registry;SourceCommandQueueCandidate queue;
 int32_t tick=0;bool processing=false;std::unordered_set<const SourceCommandQueueCandidate::Command*> consumed;
 static std::vector<std::string> tokenize(const std::string& text){
  std::vector<std::string> args;size_t i=0;
  while(i<text.size()){
   while(i<text.size()&&static_cast<unsigned char>(text[i])<=32)++i;
   if(i==text.size())break;
   std::string word;
   if(text[i]=='"'){++i;while(i<text.size()&&text[i]!='"')word+=text[i++];if(i<text.size())++i;}
   else if(std::string("{}()':").find(text[i])!=std::string::npos)word+=text[i++];
   else while(i<text.size()&&static_cast<unsigned char>(text[i])>32&&text[i]!='"'&&std::string("{}()':").find(text[i])==std::string::npos)word+=text[i++];
   args.push_back(std::move(word));
  }
  return args;
 }
 void enqueue(const std::string& text,int32_t delay=0){
  if(processing)throw std::runtime_error("reentrant enqueue outside verified domain");
  const int64_t due=int64_t(tick)+delay;if(due<INT32_MIN||due>INT32_MAX)throw std::runtime_error("tick range outside verified domain");
  queue.enqueue(text,int32_t(due),delay==0);
 }
 size_t pending()const{return queue.records.size()-consumed.size();}
 void execute(){
  if(processing||tick==INT32_MAX)throw std::runtime_error("execution state outside verified domain");
  processing=true;
  try{
   for(auto id:queue.order()){
    auto* record=queue.records[id].get();if(consumed.count(record)||record->tick>tick)continue;
    auto args=tokenize(record->text);consumed.insert(record);if(args.empty())continue;
    auto* base=registry.find(args.front());if(!base||base->flags!=0x20000)throw std::runtime_error("command or recording policy outside verified domain");
    auto* command=static_cast<Command*>(base);if(!command->callback)throw std::runtime_error("missing command callback");command->callback(args);
   }
   ++tick;processing=false;if(!pending()){consumed.clear();queue.clear();}
  }catch(...){processing=false;throw;}
 }
};
