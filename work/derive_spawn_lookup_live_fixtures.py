"""Exact declared derivations from accepted test-only service code."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent

def lookup_fixture():
    text=(ROOT/'probe_spawn_lookup_eligibility.cpp').read_text().split('int main(int argc,char** argv)',1)[0]
    first=text.index('Trace traceService(');last=text.index('Vec origin(',first)
    text=text[:first]+'Trace traceService(const Vec&,const Vec&,const Vec&,const Vec&,uint32_t,unsigned);\n'+text[last:]
    text=text.replace('void composedBoundary(unsigned slot,CONTEXT& c)', 'void liveTraceBoundary(CONTEXT&);\nvoid composedBoundary(unsigned slot,CONTEXT& c)',1)
    first=text.index(' }else{\n  require(slot==3');last=text.index('\n}\nvoid composedRun()',first)
    text=text[:first]+' }else{require(slot==3,"live trace observer slot");liveTraceBoundary(c);}\n'+text[last:]
    return '// Derived accepted clean-state composition; trace is a live service.\n'+text

def geometry_fixture():
    text=(ROOT/'probe_selection_live_geometry.cpp').read_text()
    first=text.index('std::string childPath');last=text.index('void liveBoundary(unsigned slot,CONTEXT& c)',first)
    text=text[first:last]
    needle='(void)computeGeometry();std::memcpy(output,latestGeometry.data(),60);'
    assert text.count(needle)==1
    text=text.replace(needle,'(void)traceService(latestQuery[0],latestQuery[1],latestQuery[2],latestQuery[3],latestMask,latestGroup);std::memcpy(output,latestGeometry.data(),60);')
    return '// Accepted live child services; interface logs the complete live answer.\n'+text+'#endif\n'

if __name__=='__main__':
    (ROOT/'lookup_live_policy_services_test_fixture.h').write_text(lookup_fixture(),encoding='utf-8',newline='\n')
    (ROOT/'live_static_geometry_child_services_test_fixture.h').write_text(geometry_fixture(),encoding='utf-8',newline='\n')
