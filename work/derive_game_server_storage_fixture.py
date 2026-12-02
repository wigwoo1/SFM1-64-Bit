"""Reuse exact accepted original server helpers, without editing its main."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def fixture_source():
    source=(ROOT/'probe_game_server_global_reference.cpp').read_text()
    assert source.count('int main(int argc,char** argv)')==1
    return '// Checked original-only helper prefix. Frozen parent unchanged.\n'+source.split('int main(int argc,char** argv)',1)[0]
if __name__=='__main__':(ROOT/'game_server_storage_reference_fixture.h').write_text(fixture_source(),encoding='utf-8',newline='\n')
