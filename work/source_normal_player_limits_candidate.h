#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>

// Independent normal-limit policy, NOT yet accepted whole-original runtime parity.
// Borrow existing live controls: maxClients remains its sole authority. This
// object owns only the normal initializer's persistent min/max bounds.
// Inputs are already-parsed service/control values, not a command-line parser,
// game factory, type detector or replacement filesystem/bootstrap.
struct SourceNormalPlayerLimitInputsCandidate {
 bool gameClientsPresent=false;
 int32_t minimum=1,maximum=64,defaultPlayers=1,maxPlayersArgument=-1;
 bool sourceTv=false,hl2=false,portal=false,serverModeAllowsMultiple=false;
};
template<class Controls>class SourceNormalPlayerLimitsCandidate {
 Controls& controls;int32_t lower=0,upper=0;
 static int32_t increment(int32_t n){uint32_t bits=uint32_t(n)+1u;int32_t result;std::memcpy(&result,&bits,sizeof(result));return result;}
public:
 explicit SourceNormalPlayerLimitsCandidate(Controls& c):controls(c){}
 SourceNormalPlayerLimitsCandidate(const SourceNormalPlayerLimitsCandidate&)=delete;
 SourceNormalPlayerLimitsCandidate&operator=(const SourceNormalPlayerLimitsCandidate&)=delete;
 int32_t minimum()const noexcept{return lower;}int32_t maximum()const noexcept{return upper;}
 void initialize(const SourceNormalPlayerLimitInputsCandidate& input){
  controls.active();
  const int32_t minimum=input.gameClientsPresent?input.minimum:1;
  const int32_t maximum=input.gameClientsPresent?input.maximum:64;
  const int32_t initial=input.gameClientsPresent?input.defaultPlayers:1;
  // Invalid-provider diagnostics/fatal policy are deliberately outside this
  // admitted valid-service domain; reject before changing any native state.
  if(minimum<1||maximum>64||minimum>maximum||initial<1||initial>maximum)
   throw std::invalid_argument("verified valid game-client limit domain required");
  int32_t selected=input.maxPlayersArgument;int32_t nextUpper=maximum;
  if(input.sourceTv){selected=increment(selected);nextUpper=increment(nextUpper);}
  if(selected>=1)nextUpper=std::max(minimum,std::min(selected,maximum));
  else selected=initial;
  if(selected>nextUpper||selected<minimum)selected=selected>nextUpper?nextUpper:minimum;
  int32_t nextLower=minimum;
  if((input.hl2||input.portal)&&!input.serverModeAllowsMultiple)nextLower=nextUpper=selected=1;
  controls.setMaxClients(selected);lower=nextLower;upper=nextUpper;
 }
};
