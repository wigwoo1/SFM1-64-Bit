#pragma once
#include "source_rules_creation_table_candidate.h"
#include <memory>
#include <string>
#include <type_traits>

// Rules-specific registry: BORROWS static names, factory objects and nodes.
// Distinct from the entity registry's owning name pool/tree. Current admission
// is one fresh CTFGameRules registration; replacement/fatal/restart is outside
// the accepted profile and is rejected before any factory side effects.
template<class Factory> class SourceRulesFactoryRegistryCandidate {
public:
 struct Node {const char* name=nullptr;Factory* factory=nullptr;Node* next=nullptr;bool registered=false;};
private:
 Node* first=nullptr;
public:
 void install(Node& node,const char* name,Factory& factory){
  if(first||node.registered||node.name||node.factory||node.next||!name||std::string_view(name)!="CTFGameRules")throw std::invalid_argument("one fresh static CTF rules registration required");
  node.name=name;node.factory=&factory;node.next=first;node.registered=true;first=&node;
 }
 Factory* find(std::string_view query)const{
  for(auto* node=first;node;node=node->next)if(sourceRulesAsciiEqualCandidate(query,node->name))return node->factory;
  return nullptr;
 }
 const Node* head()const{return first;}
};

// This installed final-class post-create target was authenticated as a whole
// RET, and actually observed after publication. The no-op is justified only for
// this known final class, not as a substitute for arbitrary event callbacks.
template<class Rules> void sourceKnownFinalRulesPostCreateCandidate(const Rules&)noexcept{}

template<class Factory,class Memory> class SourcePublicRulesCreationCandidate {
 SourceRulesFactoryRegistryCandidate<Factory>& registry;
 SourceRulesCreationTableContainerCandidate<Memory>& tables;
 uintptr_t& currentRules;
public:
 unsigned factoryCalls=0,postCreateCalls=0;
 SourcePublicRulesCreationCandidate(SourceRulesFactoryRegistryCandidate<Factory>& r,SourceRulesCreationTableContainerCandidate<Memory>& t,uintptr_t& publicationRoot):registry(r),tables(t),currentRules(publicationRoot){}
 using Owner=decltype(std::declval<Factory&>().create());
 Owner create(std::string_view query){
  if(currentRules||factoryCalls||postCreateCalls||tables.retired||tables.creationOpen||tables.count()!=1||!sourceRulesAsciiEqualCandidate(query,"CTFGameRules"))throw std::invalid_argument("fresh public CTF rules creation required; replacement is unverified");
  auto* factory=registry.find(query);auto* table=tables.find("GameRulesCreation");
  if(!factory||!table||table->present||table->key.size()||table->payload.size()||tables.publishedTableIdentity!=uintptr_t(table))throw std::invalid_argument("fresh registered factory and live empty creation table required");
  std::string request(query);request.push_back(0);
  table->requirePublication(true,"classname",request.size(),request.data());
  factory->validate(); // Real frozen final-profile admission, before counters/I/O.
  ++factoryCalls;auto owner=factory->create();
  if(!owner||!currentRules||currentRules!=uintptr_t(owner.get()))throw std::runtime_error("native factory must publish its actual fullwidth owner");
  if(table->addString(true,"classname",request.size(),request.data())!=0)throw std::runtime_error("genuine owned classname publication required");
  sourceKnownFinalRulesPostCreateCandidate(*owner);++postCreateCalls;
  return owner;
 }
};
