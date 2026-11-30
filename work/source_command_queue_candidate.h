#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// Logical owned queue; no original ABI or runtime. Wait processing is disabled
// in the authenticated domain. Execution and text compaction are separate work.
struct SourceCommandQueueCandidate {
 struct Command {std::string text;int32_t tick;};
 std::vector<std::unique_ptr<Command>> records;
 size_t textBytes=0;unsigned diagnostics=0,warnings=0;
 void enqueue(const std::string& input,int32_t delay=0,bool validate=true){
  if(input.find('\0')!=std::string::npos)throw std::runtime_error("embedded NUL outside queue domain");
  if(validate&&(input.empty()||(input.back()!='\n'&&input.back()!=';'))){++diagnostics;return;}
  size_t begin=0;
  while(begin<input.size()){
   bool quoted=false,comment=false;size_t end=begin,meaningful=begin;
   for(;end<input.size();++end){char c=input[end];
    if(c=='\n'||(!quoted&&!comment&&c==';'))break;
    if(!comment){
     if(c=='"')quoted=!quoted;
     if(!quoted&&c=='/'&&end+1<input.size()&&input[end+1]=='/'){comment=true;continue;}
     meaningful=end+1;
    }
   }
   auto text=input.substr(begin,meaningful-begin);
   if(!text.empty()){
    if(text.size()>=511){++warnings;++diagnostics;return;}
    if(textBytes+text.size()+1>8192)throw std::runtime_error("text compaction/overflow outside verified queue domain");
    textBytes+=text.size()+1;records.push_back(std::make_unique<Command>(Command{std::move(text),delay}));
   }
   begin=end<input.size()?end+1:end;
  }
 }
 std::vector<size_t> order()const{std::vector<size_t> ids;for(size_t i=0;i<records.size();++i)ids.push_back(i);std::stable_sort(ids.begin(),ids.end(),[&](size_t a,size_t b){return records[a]->tick<records[b]->tick;});return ids;}
 size_t capacity()const{return std::max(size_t(32),((records.size()+31)/32)*32);}
 void clear(){records.clear();textBytes=0;}
};
