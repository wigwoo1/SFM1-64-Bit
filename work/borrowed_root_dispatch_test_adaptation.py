"""Narrow named borrowed-root profile, preserving frozen owning-node gate.

Generated candidate retains its independently tested dispatch/storage algorithm;
only root binding/admission and the explicit registrar token change. It never
copies root state, resets a live stage, or adopts a previously registered root.
"""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

def candidate_source():
    text=(ROOT/'source_mixed_game_system_cache_dispatch_candidate.h').read_text()
    text=text.replace('SourceMixedGameSystemCacheDispatchCandidate','SourceBorrowedRootGameSystemDispatchCandidate')
    text=replace_once(text,'  SourceRootGameSystemCandidate root;Node* next=nullptr;bool perFrame=false;',
      '  SourceRootGameSystemCandidate& root;Node* next=nullptr;bool perFrame=false;\n'
      '  explicit Node(SourceRootGameSystemCandidate& borrowed):root(borrowed){}\n'
      '  Node(const Node&)=delete;Node& operator=(const Node&)=delete;\n'
      '  Node(Node&&)=delete;Node& operator=(Node&&)=delete;\n'
      ' private:\n  const SourceBorrowedRootGameSystemDispatchCandidate* registrar=nullptr;\n'
      '  friend class SourceBorrowedRootGameSystemDispatchCandidate;\n public:')
    text=replace_once(text,'admission();if(node.root.stage||!identity||!name||!context||!initialize||!preEntity)',
      'admission();if(node.registrar||node.root.stage||!identity||!name||!context||!initialize||!preEntity)')
    text=replace_once(text,'if(p==&node||p->root.identity==identity)',
      'if(p==&node||&p->root==&node.root||p->root.identity==identity)')
    text=replace_once(text,'node.root.stage=1;nodes.push_back(&node);','node.root.stage=1;nodes.push_back(&node);node.registrar=this;')
    text=replace_once(text,'if(!storage.started||found==nodes.end()||node.root.stage!=1)',
      'if(!storage.started||found==nodes.end()||node.registrar!=this||node.root.stage!=1)')
    text=replace_once(text,'node.root.stage=2;nodes.erase(found);','node.root.stage=2;node.registrar=nullptr;nodes.erase(found);')
    return ('// New explicit BORROWED-root policy. Root,Node,context,name,Memory/cache\n'
      '// must remain live until explicit retirement/close. Node owns no root;\n'
      '// borrowed config/final owner fields are the sole authoritative state.\n'
      '// Fresh roots only: no preconstructed-root adoption or implicit reset.\n'+text)

def probe_source():
    text=(ROOT/'probe_mixed_game_system_cache_owned.cpp').read_text()
    text=replace_once(text,'#include "source_mixed_game_system_cache_dispatch_candidate.h"',
      '#include "source_borrowed_root_game_system_dispatch_candidate.h"\n#include <type_traits>')
    text=text.replace('SourceMixedGameSystemCacheDispatchCandidate','SourceBorrowedRootGameSystemDispatchCandidate')
    text=replace_once(text,'struct Root {Systems::Node node;unsigned id;const char* name;};',
      'struct Root {SourceRootGameSystemCandidate state;Systems::Node node;unsigned id;const char* name;Root():node(state){}};\n'
      'static_assert(!std::is_copy_constructible_v<Systems::Node>&&!std::is_move_constructible_v<Systems::Node>,"borrowed node address remains stable");')
    text=replace_once(text,'require(current&&root->node.root.identity==uintptr_t(root),"native actual init receiver");',
      'require(current&&&root->node.root==&root->state&&root->state.identity==uintptr_t(root),"actual borrowed init root/owner receiver");')
    text=replace_once(text,'require(current&&root->node.root.identity==uintptr_t(root),"native actual callback receiver");',
      'require(current&&&root->node.root==&root->state&&root->state.identity==uintptr_t(root),"actual borrowed callback root/owner receiver");')
    text=replace_once(text,'Systems::Node unused;auto validInit=',
      'SourceRootGameSystemCandidate unusedRoot;Systems::Node unused(unusedRoot);auto validInit=')
    text=replace_once(text,'  for(size_t point=0;point<2;++point)',
      '  Systems::Node alias(roots[0]->state);\n'
      '  refused(systems,*observation,memory,[&]{systems.construct(alias,uintptr_t(&alias),uintptr_t(names[0]),false,roots[0].get(),validInit,validPre);});\n'
      '  {Systems another(memory,frames);const auto before=memory.active();bool rejected=false;try{construct(another,*roots[0],false);}catch(const std::invalid_argument&){rejected=true;}require(rejected&&memory.active()==before&&!another.started()&&!another.count()&&another.ordinaryDeferred()==0,"borrowed node cannot join another service");another.close();++refusals;}\n'
      '  for(const auto& root:roots)require(&root->node.root==&root->state&&uintptr_t(&root->state)>UINT32_MAX&&uintptr_t(&root->node)>UINT32_MAX,"actual separate fullwidth borrowed root/node bindings");\n'
      '  for(size_t point=0;point<2;++point)')
    text=replace_once(text,'require(refusals==20,"all twenty mixed dispatch admission/failure cases");',
      'require(refusals==22,"all twenty-two borrowed dispatch admission/failure cases");')
    text=replace_once(text,'\\\"native_refusals\\\":20','\\\"native_refusals\\\":22')
    # Prove changes in the existing owner field survive retirement, no copied
    # parallel root that merely produces the comparison wire.
    text=replace_once(text,'  systems.close();bool closedRejected=false;',
      '  for(const auto& root:roots)require(root->state.stage==2&&&root->node.root==&root->state,"retirement updates actual owner field");\n'
      '  require(unusedRoot.stage==0&&unusedRoot.identity==0&&unusedRoot.name==0&&unusedRoot.next==0,"all failed admissions preserve unregistered external root");\n'
      '  systems.close();bool closedRejected=false;')
    return '// TEST ONLY borrowed actual owner-root fields; original mixed oracle unchanged.\n'+text

def build_source():
    return (ROOT/'build_mixed_game_system_cache_owned.cmd').read_text().replace('probe_mixed_game_system_cache_owned.cpp','probe_borrowed_root_game_system_dispatch_owned.cpp').replace('mixed_game_system_cache_owned_x64','borrowed_root_game_system_dispatch_owned_x64')

if __name__=='__main__':
    for name,body in [('source_borrowed_root_game_system_dispatch_candidate.h',candidate_source()),('probe_borrowed_root_game_system_dispatch_owned.cpp',probe_source()),('build_borrowed_root_game_system_dispatch_owned.cmd',build_source())]:
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
