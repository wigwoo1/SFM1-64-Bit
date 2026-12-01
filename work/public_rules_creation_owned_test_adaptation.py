"""Exact new-probe adaptation preserving the frozen native final acceptance."""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent
def probe_source():
    text=(ROOT/'probe_unified_final_rules_owned.cpp').read_text()
    text=replace_once(text,'#include "source_final_rules_candidate.h"','#include "source_final_rules_candidate.h"\n#include "source_public_rules_creation_candidate.h"')
    text=replace_once(text,'int main(int argc,char** argv){try{','#include "public_rules_creation_owned_test_fixture.h"\nint main(int argc,char** argv){try{')
    text=replace_once(text,'Files files{root,{}};Memory memory;','Files files{root,{}};Memory memory;Memory tableMemory;')
    anchor=' std::unique_ptr<Rules> rules;uintptr_t identity=0;'
    text=replace_once(text,anchor,' require(verifyOwnedCreationTableStandalone()==13,"native standalone table behavior and admission tests");PublicRulesOwnedFixture publication(s,memory,memberships,files,finalHost,diagnostics,tableMemory);std::ofstream publicationOut(std::string(argv[4])+".publication.bin",std::ios::binary);require(bool(publicationOut),"native publication wire opens");publication.snapshot(publicationOut,0);\n'+anchor)
    anchor='constructing=true;rules=Rules::create(s,memory,memberships,teamManager,files,finalHost,[&](const std::string& value){diagnostics.push_back(value);});constructing=false;'
    text=replace_once(text,anchor,'publication.checkAdmission();constructing=true;rules=publication.create();constructing=false;publication.checkLiveGuards();publication.snapshot(publicationOut,1);publication.query[0]=\'X\';')
    text=replace_once(text,'s.skill.execute();snapshot(2);servicesSnapshot(serviceOut,2,s,memberships);','s.skill.execute();snapshot(2);servicesSnapshot(serviceOut,2,s,memberships);publication.snapshot(publicationOut,2);')
    text=replace_once(text,'snapshot(3);servicesSnapshot(serviceOut,3,s,memberships);','snapshot(3);servicesSnapshot(serviceOut,3,s,memberships);publication.snapshot(publicationOut,3);')
    text=replace_once(text,'pool.clear();registry.clear();memberships.reset();','pool.clear();registry.clear();memberships.reset();publication.stop();publication.snapshot(publicationOut,4);publicationOut.close();require(bool(publicationOut),"native publication wire closes");')
    text=replace_once(text,'<<sizeof(Rules)<<"}\\n";','<<sizeof(Rules)<<",\\\"native_table_bytes\\\":"<<sizeof(PublicTable)<<",\\\"public_rejections\\\":"<<publication.refusals<<",\\\"table_rejections\\\":13,\\\"factory_calls\\\":"<<publication.creation.factoryCalls<<",\\\"post_create_calls\\\":"<<publication.creation.postCreateCalls<<"}\\n";')
    return '// TEST ONLY mechanically adapted frozen native full-final probe.\n'+text
def build_source():
    return (ROOT/'build_unified_final_rules_owned.cmd').read_text().replace('probe_unified_final_rules_owned.cpp','probe_public_rules_creation_owned.cpp').replace('unified_final_rules_owned_x64','public_rules_creation_owned_x64')
if __name__=='__main__':
    for name,body in (('probe_public_rules_creation_owned.cpp',probe_source()),('build_public_rules_creation_owned.cmd',build_source())):
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
