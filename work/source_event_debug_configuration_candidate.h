#pragma once
#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <stdexcept>
// Typed pending default configuration for the two event debug controls. This
// does not implement public ConVar registration, setters, callbacks or aliases.
struct SourceEventDebugValueCandidate {
 unsigned phase=0;SourceEventDebugValueCandidate* parent=nullptr,*next=nullptr;
 std::string name,help,initial,text;float number=0;int32_t integer=0;
 bool enabled()const{if(phase!=1||parent!=this)throw std::runtime_error("event debug value is not live");return integer!=0;}
};
struct SourceEventDebugConfigurationCandidate {
 std::array<SourceEventDebugValueCandidate,2> values;
 SourceEventDebugValueCandidate* pending=nullptr;
 void construct(unsigned i){
  if(i>1||values[i].phase||(!i&&pending)||(i&&values[0].phase!=1))throw std::runtime_error("event debug construction order");
  auto& v=values[i];v.name=i?"net_showeventlisteners":"net_showevents";v.help=i?"Show listening addition/removals":"Dump game events to console (1=client only, 2=all).";
  v.initial="0";v.text=v.initial;v.parent=&v;v.next=pending;
  auto result=std::from_chars(v.text.data(),v.text.data()+v.text.size(),v.number);
  if(result.ec!=std::errc{}||result.ptr!=v.text.data()+v.text.size())throw std::runtime_error("event debug default parsing");
  v.integer=static_cast<int32_t>(v.number);v.phase=1;pending=&v;
 }
 void retire(unsigned i){if(i>1||values[i].phase!=1||(!i&&values[1].phase!=2))throw std::runtime_error("event debug retirement order");values[i].text.clear();values[i].phase=2;}
};
