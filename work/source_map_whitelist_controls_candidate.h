#pragma once
#include "source_command_execution_candidate.h"
#include "source_team_spawn_keyvalue_candidate.h"
#include <utility>
// Logical setter inputs for the map whitelist caller. This borrows a live
// server storage member; it is not CGameServer, the engine command ABI or the
// query/connected-client branch of sv_pure. Only two-argument setter calls are
// admitted. Initial client limit and pure mode reflect the fresh server profile.
template<class Storage>struct SourceMapWhitelistControlsCandidate {
 Storage& storage;int32_t maxClients=0,pureMode=0,error=0;
 SourceConsoleRegistrationNodeCandidate command;
 std::vector<std::pair<uint32_t,int32_t>> events;
 explicit SourceMapWhitelistControlsCandidate(Storage& s):storage(s){command.name="sv_pure";}
 void active()const{if(storage.lifetime()!=Storage::Life::Active)throw std::logic_error("live server storage required");}
 void setMaxClients(int32_t count){active();maxClients=std::max(1,std::min(64,count));}
 void dispatch(const std::vector<std::string>& args){
  active();if(!command.registered||args.size()!=2)throw std::invalid_argument("registered two-argument setter required");
  const auto parsed=sourceEntityDecimalIntCandidate(args[1].c_str());
  if(parsed.value==-1)throw std::invalid_argument("sv_pure query/client branch remains unverified");
  if(parsed.rangeError)error=34;
  events.push_back({0,0});
  if(parsed.value<0||parsed.value>2)events.push_back({3,0});
  else if(parsed.value==pureMode)events.push_back({1,pureMode});
  else{pureMode=parsed.value;events.push_back({2,pureMode});}
  events.push_back({0,0});
 }
};
