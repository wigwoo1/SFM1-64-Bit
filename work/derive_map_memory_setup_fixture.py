"""Reuse frozen memory-test helpers without renaming its C++ main function."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def fixture_source():
    source=(ROOT/'probe_map_memory_stack.cpp').read_text()
    assert source.count('int main(int argc,char** argv)')==1
    return '// Mechanically checked helper prefix; frozen parent remains unchanged.\n'+source.split('int main(int argc,char** argv)',1)[0]
if __name__=='__main__':
    (ROOT/'map_memory_setup_test_fixture.h').write_text(fixture_source(),encoding='utf-8',newline='\n')
