"""Declared test-only derivation; preserve accepted policy comparison files."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parent
def lookup_fixture():
    text=(ROOT/'classname_lookup_services_test_fixture.h').read_text()
    return '// Isolate the accepted standalone lookup result name in this fixture.\n'+re.sub(r'\bselected\b','lookupStandaloneSelected',text)
def fixture():
    text=(ROOT/'probe_spawn_lookup_eligibility.cpp').read_text().split('int main(int argc,char** argv)',1)[0]
    text=text.replace('"classname_lookup_services_test_fixture.h"','"outer_entity_lookup_services_test_fixture.h"',1)
    text=re.sub(r'\bselected\b','lookupStandaloneSelected',text)
    assert text.count('std::array<uint8_t,0x400> playerBytes{};')==1
    text=text.replace('std::array<uint8_t,0x400> playerBytes{};','std::array<uint8_t,0x1810> playerBytes{};')
    text=text.replace('void composedBoundary(unsigned slot,CONTEXT& c)','void outerTypeBoundary(CONTEXT&);\nvoid composedBoundary(unsigned slot,CONTEXT& c)',1)
    first=text.index(' else if(slot==2){');last=text.index(' }else{',first)
    text=text[:first]+' else if(slot==2){outerTypeBoundary(c);\n'+text[last:]
    first=text.index('void composedRun(){');cut=text.index(' const auto beforeList',first);last=text.index('\n#else\nstruct QuietLookupHost',cut)
    preparation=text[first:cut].replace('void composedRun(){','void prepareOuterFixture(){',1)
    text=text[:first]+preparation+'}\n'+text[last:]
    return '// Accepted clean composition services; larger actor and outer cast boundary.\n'+text
if __name__=='__main__':
    (ROOT/'outer_entity_lookup_services_test_fixture.h').write_text(lookup_fixture(),encoding='utf-8',newline='\n')
    (ROOT/'outer_spawn_cache_services_test_fixture.h').write_text(fixture(),encoding='utf-8',newline='\n')
