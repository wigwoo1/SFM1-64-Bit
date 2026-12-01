#pragma once
// TEST ONLY resumed original entries; no skipped body or desired return value.
bool observingFinalInit=false;unsigned finalInitPhase=0;
std::vector<std::array<uint32_t,7>> finalInitTrace;
void observeFinalInitRecorder(unsigned slot,CONTEXT& c){
 if(!observingFinalInit||slot<3){observePublicRulesCreation(slot,c);return;}
 auto* f=FinalRulesReferenceFixture::current;auto* cache=StartedPublicRulesReferenceCache::current;
 require(f&&cache&&slot==3&&finalInitPhase<4,"actual active final Init observation");
 const uint32_t offsets[]{0x101505e0,0x10179040,0x10150790,0x101505ee};
 require(c.Eip==uintptr_t(f->server.at(offsets[finalInitPhase])),"actual whole Init/thunk/helper/return path");
 std::array<uint32_t,7> row{{finalInitPhase,0,0,0,0,0,0}};
 if(finalInitPhase<3){require(c.Ecx==uintptr_t(f->rules)&&rd<uint32_t>(f->server.at(0x10636664),0)==c.Ecx,"actual published full final Init receiver");row[1]=1;}
 if(finalInitPhase==1||finalInitPhase==2){row[2]=rd<uint32_t>(reinterpret_cast<void*>(c.Esp),4);require(row[2]==1,"actual forced skill helper argument");}
 if(finalInitPhase==3){row[3]=c.Eax&255;require(row[3]==1,"actual Init returns true after helper body");}
 for(unsigned i=0;i<3;++i){const auto frame=rd<uint32_t>(cache->parts[i],0xc+cache->thread*4);row[4+i]=frame?rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(frame)),0):0;require(row[4+i]==0,"direct world Init outside game-system dispatcher frames");}
 finalInitTrace.push_back(row);++finalInitPhase;
 const auto next=finalInitPhase<4?uint32_t(uintptr_t(f->server.at(offsets[finalInitPhase]))):0x100acd50u;
 PrivateX86BoundaryObserverFixture::active->entries[3]=next;c.Dr3=next;c.ContextFlags|=CONTEXT_DEBUG_REGISTERS;c.EFlags|=0x10000;
}
