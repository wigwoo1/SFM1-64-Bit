#pragma once
#include "source_pure_whitelist_files_candidate.h"
#include "source_pure_whitelist_rules_candidate.h"
#include "source_whitelist_elapsed_candidate.h"
#include <new>

// EXPERIMENTAL: complete mounted-filesystem comparison is not yet passing.
// Do not integrate this helper into the editor on the strength of isolated tests.
// Independent orchestration, borrowing the existing server controls, filesystem,
// trace control and checksum cache. No original object layout or runtime ABI.
// Admitted ordinary map names, successful allocation/read profile and synchronous
// checksum work. The caller supplies the clock and diagnostic services.
template<class Memory,class Files,class Controls,class Trace,class Cache>
class SourceMapWhitelistCandidate {
public:
 using Rules=SourcePureWhitelistRulesCandidate<Memory,Files>;
private:
 Memory& memory;Files& files;Controls& controls;Trace& trace;Cache& cache;
 Rules* rules=nullptr;
 void reset()noexcept{if(rules){rules->~Rules();memory.release(rules);rules=nullptr;}}
public:
 SourceMapWhitelistCandidate(Memory& m,Files& f,Controls& c,Trace& t,Cache& k):memory(m),files(f),controls(c),trace(t),cache(k){}
 SourceMapWhitelistCandidate(const SourceMapWhitelistCandidate&)=delete;
 SourceMapWhitelistCandidate&operator=(const SourceMapWhitelistCandidate&)=delete;
 ~SourceMapWhitelistCandidate(){reset();}
 const Rules* owner()const noexcept{return rules;}
 template<class Clock,class Diagnostics,class Observer>
 void configure(const std::string& map,Clock& clock,Diagnostics& diagnostics,Observer& observer){
  controls.active();
  if(map.empty()||map.size()>160||map.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. ")!=std::string::npos||map=="."||map=="..")throw std::invalid_argument("ordinary bounded map name required");
  // The old whitelist is retired even when the new server configuration skips it.
  reset();
  if(controls.maxClients<=1||controls.pureMode==0)return;
  if(controls.pureMode!=1&&controls.pureMode!=2)throw std::invalid_argument("verified pure mode required");
  auto* storage=memory.allocate(sizeof(Rules));if(!storage)throw std::bad_alloc();
  try{rules=new(storage)Rules(memory,files);}catch(...){memory.release(storage);throw;}
  if(controls.pureMode==2){rules->clearForAllFiles();diagnostics.allFiles();}
  else{
   SourceMaterialPatchNodeCandidate input;input.key="";
   auto warning=[&](const std::string& text){diagnostics.ruleWarning(text);};
   if(sourcePureWhitelistReadFileCandidate(files,"pure_server_whitelist.txt","game",input))rules->parse(input,warning);
   else diagnostics.missingBase();
   sourcePureWhitelistClearFileInputCandidate(input);
   if(sourcePureWhitelistReadFileCandidate(files,"maps\\"+map+"_whitelist.txt",nullptr,input))rules->parse(input,warning);
  }
  const double begin=clock();diagnostics.caching();
  const auto previous=cache.flags();
  struct Restore {Cache& cache;uint32_t flags;bool active=true;~Restore(){if(active)cache.flags(flags);}} restore{cache,previous};
  if(trace.spewEnabled())cache.flags(previous|1u);
  cache.cache(*rules,observer);
  cache.flags(previous);restore.active=false;
  diagnostics.cached(sourceWhitelistElapsedCandidate(begin,clock()));
 }
};
