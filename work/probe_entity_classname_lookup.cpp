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
unsigned selected=0;
#ifndef _WIN64
std::vector<uint8_t> list;std::vector<std::array<uint8_t,0x80>> objects;std::array<uintptr_t,3> table{};uint32_t handleValue=0;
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
 selected=entityId(uintptr_t(reinterpret_cast<void*(__thiscall*)(void*,void*,const char*)>(0x1010f010)(list.data(),reinterpret_cast<void*>(entityPointer(previousId)),query)));require(list==beforeList&&objects==beforeObjects,"lookup mutated stable entities/list");}
#else
struct Host{unsigned first(){return order.front();}uint32_t handle(unsigned id){return handleService(id);}unsigned nextForHandle(uint32_t h){return h==UINT32_MAX?0:nextIds[(h&0xffffu)+1];}void visited(unsigned n){::visited(n);}unsigned entity(unsigned n){return missing(n)?0:n;}void warnMissing(unsigned){warningService();}unsigned next(unsigned n){return nextIds[n];}const char* classname(unsigned id){return names[id-1]=="<null>"?nullptr:names[id-1].c_str();}int fold(char c){return ::fold(c);}};
void run(const char* query,unsigned){Host host;selected=sourceEntityClassnameLookupCandidate(host,previousId,query);}
#endif
int main(int argc,char** argv){try{require(argc==4,"server or -, classname input, output required");std::ifstream input(argv[2],std::ios::binary);uint32_t n=0;require(bool(input.read(reinterpret_cast<char*>(&n),4))&&n>0&&n<1024,"map classname count");for(unsigned i=0;i<n;++i){uint32_t bytes;require(bool(input.read(reinterpret_cast<char*>(&bytes),4))&&bytes<1024,"classname extent");std::string s(bytes,'\0');require(bool(input.read(s.data(),bytes)),"classname read");for(unsigned char c:s)require(c&&c<128,"ASCII classname");names.push_back(s);}require(input.peek()==std::char_traits<char>::eof(),"input trailing data");names.insert(names.end(),{"<null>","","info_player_*literal"});
#ifndef _WIN64
 NativePrivateWorldImageFixture image(argv[1],0x6de6c4);image.seal();PrivateX86BoundaryObserverFixture observer{{0x1010f054,0x103ef5a3,0x10002800,0x10002600},boundary};observer.configure(true);
#endif
 unsigned cases=0;std::ofstream out(argv[3],std::ios::binary);require(bool(out),"output");const std::vector<std::string> patterns{"info_player_teamspawn","INFO_PLAYER_TEAMSPAWN","info_player_start","info_player_*","*ignored_suffix","","not_a_class","info_player_?","info_player_*literal"};
 for(unsigned permutation=0;permutation<3;++permutation){order.clear();for(unsigned i=1;i<=names.size();++i)order.push_back(i);if(permutation==1)std::reverse(order.begin(),order.end());if(permutation==2){order.clear();for(unsigned parity=0;parity<2;++parity)for(unsigned i=1;i<=names.size();++i)if(i%2==parity)order.push_back(i);}nextIds.assign(names.size()+1,0);for(size_t i=1;i<order.size();++i)nextIds[order[i-1]]=order[i];
 for(unsigned holeCase: {0u,3u,7u})for(previousId=0;previousId<=names.size();++previousId)for(serialMode=0;serialMode<3;++serialMode)for(unsigned pattern=0;pattern<patterns.size();++pattern)for(unsigned alias=0;alias<2;++alias){hole=holeCase;const char* query=patterns[pattern].c_str();if(alias)for(const auto& name:names)if(name==patterns[pattern]){query=name.c_str();break;}events.clear();run(query,alias);std::vector<uint32_t> row{permutation,hole,previousId,serialMode,pattern,alias,selected,uint32_t(events.size())};row.insert(row.end(),events.begin(),events.end());out.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*4));require(bool(out),"write");++cases;}}
#ifndef _WIN64
 observer.configure(false);image.verify();
#endif
 out.close();require(bool(out),"close");std::cout<<"{\"cases\":"<<cases<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
