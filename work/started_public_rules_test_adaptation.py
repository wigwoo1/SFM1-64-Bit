"""New started test profile; frozen pre-start acceptance stays unchanged."""
from pathlib import Path
from public_rules_creation_test_adaptation import replace_once
ROOT=Path(__file__).resolve().parent

def fixture_source():
    text=(ROOT/'public_rules_creation_reference_fixture.h').read_text()
    text=replace_once(text,'struct FinalRulesReferenceFixture;','struct FinalRulesReferenceFixture;\nvoid observeStartedRulesRetired(FinalRulesReferenceFixture&);')
    anchor='require(!live(owner)&&rd<uint32_t>(server.at(0x10636664),0)==0,"actual nested/base/owner retirement");'
    text=replace_once(text,anchor,anchor+'observeStartedRulesRetired(*this);')
    return '// TEST ONLY observe completed rules deletion BEFORE config/service cleanup.\n'+text

def snapshot_source():
    text=(ROOT/'final_rules_snapshot_test_fixture.h').read_text()
    text=replace_once(text,'require(rd<uint32_t>(f.server.at(0x10638a44),0)==uintptr_t(f.server.at(0x10638418)),"ordinary pending global-table identity");word(1);word(id(rd<uint32_t>(f.server.at(0x10638a48),0)));',
      'require(rd<uint8_t>(f.server.at(0x10638a34),0)==1&&rd<uint32_t>(f.server.at(0x10638a44),0)==0&&rd<uint32_t>(f.server.at(0x10638a48),0)==0,"real started state and drained ordinary/empty frame pending heads");word(0);word(0);')
    return '// TEST ONLY explicit started snapshot; every other full owner check retained.\n'+text

def probe_source():
    text=(ROOT/'probe_public_rules_creation_reference.cpp').read_text()
    text=replace_once(text,'#include "public_rules_creation_reference_fixture.h"','#include "started_public_rules_reference_fixture.h"')
    text=replace_once(text,'#include "final_rules_snapshot_test_fixture.h"','#include "started_public_rules_snapshot_test_fixture.h"')
    text=replace_once(text,'#include "public_rules_table_runtime_test_fixture.h"','#include "public_rules_table_runtime_test_fixture.h"\n#include "started_public_rules_reference_cache_fixture.h"')
    text=replace_once(text,' PublicRulesCreationTableReference publicCreation',
      ' StartedPublicRulesReferenceCache started(inherited,argv[2]);std::ofstream startedWire(std::string(argv[5])+".started.bin",std::ios::binary);require(bool(startedWire),"started wire opens");started.snapshot(startedWire,0);started.start();started.snapshot(startedWire,1);\n PublicRulesCreationTableReference publicCreation')
    text=replace_once(text,'constructing=true;inherited.construct();constructing=false;','constructing=true;inherited.construct();constructing=false;started.snapshot(startedWire,2);')
    text=replace_once(text,'finalSnapshot(wire,2,inherited,image,rulesIdentity);','started.snapshot(startedWire,3);finalSnapshot(wire,2,inherited,image,rulesIdentity);')
    text=replace_once(text,'inherited.stop();checkFinalSubscriptions(nullptr);','inherited.stop();checkFinalSubscriptions(nullptr);started.snapshot(startedWire,5);started.closeCollections();started.snapshot(startedWire,6);startedWire.close();require(bool(startedWire),"started wire closes");started.stop();')
    return '// TEST ONLY genuine started public rules creation profile.\n'+text

def build_source():
    return (ROOT/'build_public_rules_creation_reference.cmd').read_text().replace('probe_public_rules_creation_reference.cpp','probe_started_public_rules_reference.cpp').replace('public_rules_creation_reference_x86','started_public_rules_reference_x86')

if __name__=='__main__':
    for name,body in [('started_public_rules_reference_fixture.h',fixture_source()),('started_public_rules_snapshot_test_fixture.h',snapshot_source()),('probe_started_public_rules_reference.cpp',probe_source()),('build_started_public_rules_reference.cmd',build_source())]:
        path=ROOT/name
        assert not path.exists(),str(path)
        path.write_text(body)
