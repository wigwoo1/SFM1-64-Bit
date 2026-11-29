"""Compose accepted outer/cache and live trace services without editing them."""
from pathlib import Path
from derive_outer_spawn_cache_fixture import fixture as outer_fixture
ROOT=Path(__file__).resolve().parent
def inner_fixture():
    text=outer_fixture();first=text.index('Trace traceService(');last=text.index('Vec origin(',first)
    text=text[:first]+'Trace traceService(const Vec&,const Vec&,const Vec&,const Vec&,uint32_t,unsigned);\n'+text[last:]
    text=text.replace('void composedBoundary(unsigned slot,CONTEXT& c)','void liveTraceBoundary(CONTEXT&);\nvoid composedBoundary(unsigned slot,CONTEXT& c)',1)
    first=text.index(' }else{\n  require(slot==3');last=text.index('\n}\nvoid prepareOuterFixture()',first)
    return text[:first]+' }else{require(slot==3,"outer live trace slot");liveTraceBoundary(c);}\n'+text[last:]
def outer_services():
    text=(ROOT/'probe_outer_spawn_cache.cpp').read_text().split('int main(int argc,char** argv)',1)[0]
    return '// Accepted outer/cache composition with live inner trace service.\n'+text.replace('"outer_spawn_cache_services_test_fixture.h"','"outer_spawn_live_inner_services_test_fixture.h"',1)
def dispatch():
    text=(ROOT/'probe_spawn_lookup_live_geometry.cpp').read_text();first=text.index('Trace traceService(');last=text.index('int main(int argc,char** argv)',first)
    return '// Exact accepted live request/result dispatch.\n'+text[first:last]
if __name__=='__main__':
    for name,text in [('outer_spawn_live_inner_services_test_fixture.h',inner_fixture()),('outer_spawn_live_services_test_fixture.h',outer_services()),('outer_live_dispatch_services_test_fixture.h',dispatch())]:
        (ROOT/name).write_text(text,encoding='utf-8',newline='\n')
