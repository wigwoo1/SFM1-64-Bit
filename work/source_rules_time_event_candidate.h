#pragma once
#include "source_game_event_dispatch_candidate.h"
#include <cmath>
#include <cstring>

// Observed pending mp_timelimit integer-setting domain: flags2100,one clamp
// callback,no bound rules object or cvar queue. Not a general ConVar system.
struct SourceMapTimeLimitCandidate {
 int32_t value=0;float number=0;uint32_t callbacks=0,capacity=2;bool retired=false;
 std::vector<uint8_t> bytes{'0',0};
 void set(int32_t requested){
  if(retired)throw std::invalid_argument("live time limit required");
  if(value==requested)return;
  value=requested;number=float(requested);auto text=std::to_string(requested);
  if(text.size()+1>capacity){capacity=uint32_t(text.size()+1);bytes.assign(capacity,0xa5);}
  std::memcpy(bytes.data(),text.c_str(),text.size()+1);++callbacks;
  if(value<0)set(0);
 }
 void retire(){retired=true;bytes.clear();}
};
struct SourceRulesTimeEventCandidate {
 float start=0;
 template<class Dispatch,class Notify,class Debug,class Receive>
 void update(int32_t minutes,float now,int32_t split,Dispatch& events,Notify notify,Debug debug,Receive receive){
  if(!std::isfinite(start)||!std::isfinite(now))throw std::invalid_argument("finite clock domain required");
  if(start!=now){notify();start=now;}
  auto event=events.create("teamplay_map_time_remaining",false,split);if(!event)return;
  uint32_t wrapped=uint32_t(minutes)*60u;int32_t scaled;std::memcpy(&scaled,&wrapped,4);
  float end=float(float(scaled)+start),remaining=float(end-now);
  int32_t seconds=INT32_MIN;
  if(std::isfinite(remaining)&&remaining>=-2147483648.0f&&remaining<2147483648.0f)seconds=int32_t(remaining);
  if(seconds<0)seconds=0;event->setInt("seconds",seconds);
  (void)events.fire(std::move(event),false,false,debug,receive);
 }
};
