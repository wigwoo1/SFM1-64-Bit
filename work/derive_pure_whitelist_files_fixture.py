"""Promote frozen rules inspection with explicit caller-input accounting only."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent

def fixture_source():
    source=(ROOT/'probe_pure_whitelist_rules.cpp').read_text()
    assert source.count('int main(int argc,char** argv)')==1
    source=source.split('int main(int argc,char** argv)',1)[0]
    old='std::vector<Row> originalRows()'
    assert source.count(old)==1
    source=source.replace(old,'std::vector<Row> fileOriginalRows(size_t callerAllocations)')
    old='owners.size()+1==liveCount()'
    assert source.count(old)==1
    source=source.replace(old,'owners.size()+1+callerAllocations==liveCount()')
    return '// Mechanically checked frozen rules prefix; caller input remains a distinct owner.\n'+source

if __name__=='__main__':(ROOT/'pure_whitelist_files_test_fixture.h').write_text(fixture_source(),encoding='utf-8',newline='\n')
