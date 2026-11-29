#pragma once
#include <cstdint>

// Stable server entity-list lookup. Host owns nodes/entities/handles/string
// lifetime and character folding. This helper does not create or cache actors.
template<class Fold>
bool sourceEntityClassnameMatchCandidate(const char* name,const char* pattern,Fold fold){
 if(!name)return !*pattern||*pattern=='*';
 if(name==pattern)return true;
 while(*name){
  if(!*pattern)break;
  if(*name!=*pattern){const auto a=fold(*pattern),b=fold(*name);if(a!=b)break;}
  ++name;++pattern;
 }
 if(!*pattern&&!*name)return true;
 return *pattern=='*';
}
template<class Host,class Entity>
Entity sourceEntityClassnameLookupCandidate(Host& host,Entity previous,const char* pattern){
 auto node=previous?host.nextForHandle(host.handle(previous)):host.first();
 while(node){
  host.visited(node);const auto entity=host.entity(node);
  if(!entity)host.warnMissing(node);
  else if(host.classname(entity)==pattern||sourceEntityClassnameMatchCandidate(host.classname(entity),pattern,[&](char c){return host.fold(c);}))return entity;
  node=host.next(node);
 }
 return Entity{};
}
