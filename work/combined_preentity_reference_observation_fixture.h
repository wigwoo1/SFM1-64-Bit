#pragma once
// TEST ONLY observe real section Begin/End and both real callback RET entries.
// Every observed instruction resumes via RF. No replaced bodies or replies.
std::vector<std::array<uint32_t,5>> combinedPreEntityTrace;
void observeCombinedPreEntity(unsigned slot,CONTEXT& c){
 auto* f=FinalRulesReferenceFixture::current;auto* cache=StartedPublicRulesReferenceCache::current;
 require(f&&cache&&slot<3&&combinedPreEntityTrace.size()<14,"actual combined dispatcher entry");unsigned id=0;
 if(slot<2){for(unsigned i=0;i<3;++i)if(c.Ecx==uintptr_t(cache->parts[i]))id=i+1;require(id!=0,"actual model section receiver");}
 else{if(c.Ecx==uintptr_t(f->server.at(0x10638418)))id=1;if(c.Ecx==uintptr_t(f->rules))id=2;require(id!=0,"actual config/final callback receiver");require(c.Eip==uintptr_t(f->server.at(0x1002ac90)),"actual installed callback RET");}
 std::array<uint32_t,5> row{{slot,id,0,0,0}};
 for(unsigned i=0;i<3;++i){auto frame=rd<uint32_t>(cache->parts[i],0xc+cache->thread*4);row[2+i]=frame?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),0):0;if(frame)require(rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),4)==0,"no invented model records");}
 combinedPreEntityTrace.push_back(row);c.EFlags|=0x10000;
}
