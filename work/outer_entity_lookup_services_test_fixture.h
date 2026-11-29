// Isolate the accepted standalone lookup result name in this fixture.
// Accepted lookup service prefix; expanded stable objects for chooser origin.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include "source_entity_classname_lookup_candidate.h"
#ifndef _WIN64
#include "native_private_world_image_fixture.h"
#include "private_x86_boundary_observer_fixture.h"
#endif
void require(bool v,const char* s){if(!v)throw std::runtime_error(s);}
std::vector<std::string> names;std::vector<unsigned> order,nextIds;std::vector<uint32_t> events;unsigned currentNode=0,hole=0,previousId=0,serialMode=0;
bool missing(unsigned id){return hole&&id%hole==0;}
int fold(int c){require(c>=0&&c<128,"ASCII fixture only");events.insert(events.end(),{4,uint32_t(c)});return c>='A'&&c<='Z'?c+32:c;}
void visited(unsigned id){currentNode=id;events.insert(events.end(),{1,id});}
void warningService(){events.insert(events.end(),{2,currentNode});}
uint32_t handleService(unsigned id){events.insert(events.end(),{3,id});return serialMode==2?UINT32_MAX:((serialMode?0x8123u:7u)<<16)|(id-1);}
unsigned lookupStandaloneSelected=0;
#ifndef _WIN64
std::vector<uint8_t> list;std::vector<std::array<uint8_t,0x400>> objects;std::array<uintptr_t,3> table{};uint32_t handleValue=0;
template<class T>T& at(uintptr_t p){return *reinterpret_cast<T*>(p);}
uintptr_t entityPointer(unsigned id){return id?uintptr_t(objects.at(id-1).data()):0;}
unsigned entityId(uintptr_t p){for(unsigned i=1;i<=names.size();++i)if(entityPointer(i)==p)return i;require(!p,"unknown entity pointer");return 0;}
uintptr_t nodePointer(unsigned id){return id?uintptr_t(list.data())+4+(id-1)*16:0;}
uint32_t* __fastcall getHandle(void* self,void*){handleValue=handleService(entityId(uintptr_t(self)));return &handleValue;}
void __cdecl warn(const char*){warningService();}
void boundary(unsigned slot,CONTEXT& c){using O=PrivateX86BoundaryObserverFixture;
 if(slot==0){const auto base=uintptr_t(list.data())+4;require(c.Edi>=base&&(c.Edi-base)%16==0&&(c.Edi-base)/16<names.size(),"lookup node");visited(unsigned((c.Edi-base)/16)+1);c.EFlags|=0x10000u;}
 else{require(slot==1,"unexpected service");O::returnCdecl(c,uint32_t(fold(at<int>(c.Esp+4))));}
}
void prepare(const char* query,unsigned alias){list.assign(0x20010,0);objects.assign(names.size(),{});table[2]=uintptr_t(&getHandle);
 for(unsigned id=1;id<=names.size();++id){const auto p=entityPointer(id);at<uintptr_t>(p)=uintptr_t(table.data());at<uintptr_t>(p+0x5c)=names[id-1]=="<null>"?0:uintptr_t(names[id-1].c_str());at<uintptr_t>(nodePointer(id))=missing(id)?0:p;at<uintptr_t>(nodePointer(id)+12)=nodePointer(nextIds[id]);}
 at<uintptr_t>(uintptr_t(list.data())+0x20004)=nodePointer(order.front());at<uintptr_t>(0x1043c230)=uintptr_t(&warn);(void)query;(void)alias;
}
void run(const char* query,unsigned alias){prepare(query,alias);const auto beforeList=list;const auto beforeObjects=objects;
 lookupStandaloneSelected=entityId(uintptr_t(reinterpret_cast<void*(__thiscall*)(void*,void*,const char*)>(0x1010f010)(list.data(),reinterpret_cast<void*>(entityPointer(previousId)),query)));require(list==beforeList&&objects==beforeObjects,"lookup mutated stable entities/list");}
#else
struct Host{unsigned first(){return order.front();}uint32_t handle(unsigned id){return handleService(id);}unsigned nextForHandle(uint32_t h){return h==UINT32_MAX?0:nextIds[(h&0xffffu)+1];}void visited(unsigned n){::visited(n);}unsigned entity(unsigned n){return missing(n)?0:n;}void warnMissing(unsigned){warningService();}unsigned next(unsigned n){return nextIds[n];}const char* classname(unsigned id){return names[id-1]=="<null>"?nullptr:names[id-1].c_str();}int fold(char c){return ::fold(c);}};
void run(const char* query,unsigned){Host host;lookupStandaloneSelected=sourceEntityClassnameLookupCandidate(host,previousId,query);}
#endif
