"""Exact new test-source adaptations of frozen final-factory acceptance.

No original image instructions or existing accepted source files are modified.
The new fixture changes only the outer entry call. Existing constructor/owner/
voice/team/event/control/deferred-execution/retirement assertions remain intact.
"""
from pathlib import Path

ROOT=Path(__file__).resolve().parent
def replace_once(text,old,new):
    assert text.count(old)==1,(old,text.count(old))
    return text.replace(old,new)

def fixture_source():
    text=(ROOT/'final_rules_reference_fixture.h').read_text()
    text=replace_once(text,'struct FinalRulesReferenceFixture {','struct FinalRulesReferenceFixture;\nvoid invokePublicRulesCreation(FinalRulesReferenceFixture&);\nstruct FinalRulesReferenceFixture {')
    text=replace_once(text,'auto* returned=reinterpret_cast<void*(__cdecl*)()>(server.at(0x102ffe30))();require(returned==rules,"factory result matches observed actual owner");','invokePublicRulesCreation(*this);')
    return '// TEST ONLY public entry adaptation; all remaining accepted checks preserved.\n'+text

def probe_source():
    text=(ROOT/'probe_unified_final_rules_reference.cpp').read_text()
    text=replace_once(text,'#include "final_rules_reference_fixture.h"','#include "public_rules_creation_reference_fixture.h"')
    text=replace_once(text,'#include "final_rules_observation_test_fixture.h"','#include "final_rules_observation_test_fixture.h"\n#include "public_rules_table_runtime_test_fixture.h"')
    anchor=' PrivateX86BoundaryObserverFixture recordingObserver'
    text=replace_once(text,anchor,' PublicRulesCreationTableReference publicCreation(inherited,providers);std::ofstream publicationWire(std::string(argv[5])+".publication.bin",std::ios::binary);require(bool(publicationWire),"publication wire opens");publicCreation.snapshot(publicationWire,0);\n'+anchor)
    text=replace_once(text,'},observeMiddleRecorder};recordingObserver.configure(true);','},observePublicRulesCreation};recordingObserver.configure(true);')
    text=replace_once(text,'constructing=true;inherited.construct();constructing=false;','constructing=true;inherited.construct();constructing=false;publicCreation.snapshot(publicationWire,1);publicCreation.query[0]=\'X\';')
    anchor='finalSnapshot(wire,2,inherited,image,rulesIdentity);finalServiceSnapshot(serviceWire,2,inherited);'
    text=replace_once(text,anchor,anchor+'publicCreation.snapshot(publicationWire,2);')
    text=replace_once(text,'inherited.stop();checkFinalSubscriptions(nullptr);','inherited.stop();checkFinalSubscriptions(nullptr);publicCreation.snapshot(publicationWire,3);')
    anchor='stopFinalTeams(inherited,image,recordingObserver);'
    text=replace_once(text,anchor,anchor+'publicCreation.stop();publicCreation.snapshot(publicationWire,4);publicationWire.close();require(bool(publicationWire),"publication wire closes");')
    return '// TEST ONLY mechanical public-entry composition of frozen final probe.\n'+text

def build_source():
    return (ROOT/'build_unified_final_rules_reference.cmd').read_text().replace('probe_unified_final_rules_reference.cpp','probe_public_rules_creation_reference.cpp').replace('unified_final_rules_reference_x86','public_rules_creation_reference_x86')

if __name__=='__main__':
    for name,body in (('public_rules_creation_reference_fixture.h',fixture_source()),('probe_public_rules_creation_reference.cpp',probe_source()),('build_public_rules_creation_reference.cmd',build_source())):
        path=ROOT/name
        assert not path.exists(),str(path)
        path.write_text(body)
