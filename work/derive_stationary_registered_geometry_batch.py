"""Batch the checked stationary child without modifying accepted live selection."""
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def once(s,a,b):
    assert s.count(a)==1,(a,s.count(a))
    return s.replace(a,b,1)
s=(ROOT/'probe_selection_geometry_child.cpp').read_text()
s=once(s,'uint32_t requestMask=0,requestGroup=0,requestExcluded=0;', 'uint32_t requestMask=0,requestGroup=0,requestExcluded=0,requestCount=0;')
s=once(s,'request.seekg(48);', 'request.seekg(0,std::ios::end);const auto bytes=request.tellg();require(bytes>0&&bytes%60==0&&bytes/60<=10000,"batch input extent");requestCount=uint32_t(bytes/60);request.seekg(48);')
s=once(s,'&&request.peek()==std::char_traits<char>::eof(),"live selection context"', ',"live selection context"')
s=once(s,'for(unsigned ordinal=0;ordinal<1;++ordinal){','for(unsigned ordinal=0;ordinal<requestCount;++ordinal){')
s=once(s,'throw std::runtime_error("measured spawn query extent");', 'throw std::runtime_error("measured spawn query extent");\n   std::array<uint32_t,3> context{};require(bool(queries.read(reinterpret_cast<char*>(context.data()),12))&&context==std::array<uint32_t,3>{requestMask,requestGroup,requestExcluded},"batch row context");')
s=once(s,'queries.seekg(12,std::ios::cur);require(bool(queries)&&queries.peek()', 'require(bool(queries)&&queries.peek()')
s=once(s,'cases==2&&positionsOff==0&&offsetCases<=2', 'cases==2*requestCount&&positionsOff==0&&offsetCases<=cases')
# The standalone batch creates canonical rays from each physical box. Unlike
# live server requests there is no caller Ray_t storage/padding to forward.
begin=s.index('const auto semantic=input;')
end=s.index('activeInputRay=',begin)
s=s[:begin]+s[end:]
(ROOT/'probe_stationary_registered_geometry_batch.cpp').write_text(s,encoding='utf-8')
b=(ROOT/'build_selection_live_geometry.cmd').read_text()
lines=b.splitlines();lines=[line for line in lines if 'probe_selection_live_geometry.cpp' not in line]
b='\n'.join(lines)+'\n'
b=b.replace('probe_selection_geometry_child.cpp','probe_stationary_registered_geometry_batch.cpp').replace('live_spawn_collision_child_x','stationary_batch_x')
(ROOT/'build_stationary_registered_geometry_batch.cmd').write_text(b,encoding='utf-8')
