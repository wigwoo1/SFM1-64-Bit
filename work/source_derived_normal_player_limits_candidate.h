#pragma once
#include "source_normal_player_limits_candidate.h"
#include "source_pending_string_control_candidate.h"
// Admitted ordinary0/1 control service. BORROWS the sole TV/deathmatch values;
// no duplicate integer cache,console registry,server or document ownership.
struct SourceNormalServerControlsCandidate {
 SourcePendingStringControlCandidate& tv;SourcePendingStringControlCandidate& deathmatch;
 void active()const{if(tv.stage!=1||deathmatch.stage!=1)throw std::logic_error("live normal-server controls required");}
 template<class Callback>void setTv(const std::string& text,Callback& callback){active();if(text!="0"&&text!="1")throw std::invalid_argument("verified TV string profile required");tv.set(text);callback();}
 void setDeathmatch(int32_t value){active();if(deathmatch.integer!=value)deathmatch.set(std::to_string(value));}
};
template<class Controls,class Services,class Diagnostics>class SourceDerivedNormalPlayerLimitsCandidate {
 Controls& controls;Services& services;Diagnostics& diagnostics;int32_t lower=0,upper=0;
 static int32_t increment(int32_t n){uint32_t b=uint32_t(n)+1u;int32_t r;std::memcpy(&r,&b,4);return r;}
public:
 SourceDerivedNormalPlayerLimitsCandidate(Controls& c,Services& s,Diagnostics& d):controls(c),services(s),diagnostics(d){}
 SourceDerivedNormalPlayerLimitsCandidate(const SourceDerivedNormalPlayerLimitsCandidate&)=delete;
 SourceDerivedNormalPlayerLimitsCandidate&operator=(const SourceDerivedNormalPlayerLimitsCandidate&)=delete;
 int32_t minimum()const noexcept{return lower;}int32_t maximum()const noexcept{return upper;}
 void initialize(const SourceNormalPlayerLimitInputsCandidate& input){
  controls.active();services.active();const int32_t lo=input.gameClientsPresent?input.minimum:1,cap=input.gameClientsPresent?input.maximum:64,def=input.gameClientsPresent?input.defaultPlayers:1;
  if(lo<1||cap>64||lo>cap||def<1||def>cap)throw std::invalid_argument("valid game-limit domain required");
  int32_t selected=input.maxPlayersArgument;lower=lo;upper=cap;
  if(services.tv.integer!=0){selected=increment(selected);upper=increment(upper);}
  if(selected>=1)upper=std::max(lo,std::min(selected,cap));else selected=def;
  selected=std::max(lower,std::min(selected,upper));
  if((input.hl2||input.portal)&&!input.serverModeAllowsMultiple)lower=upper=selected=1;
  // Derived setter uses the stored bounds,NOT the base1..64 policy. Current
  // count remains the existing controls member's sole authority.
  controls.maxClients=std::max(lower,std::min(selected,upper));
  diagnostics.maxPlayers(services.tv.integer!=0,controls.maxClients);
  services.setDeathmatch(int32_t(controls.maxClients>1));
 }
};
