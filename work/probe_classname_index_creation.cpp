#include "classname_index_creation_test_fixture.h"
#include "source_entity_factory_registry_candidate.h"
#include <set>

std::vector<std::string> registeredNames;
unsigned missingWarnings=0;
const std::array<const char*,5> createNames{{"tf_team","TEAM_ALIAS_0","team_alias_138","TEAM_ALIAS_69","Tf_TeAm"}};
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
void emitRegistry(std::ofstream& out,const std::vector<std::string>& entryNames){
 const uint32_t count=uint32_t(entryNames.size());out.write(reinterpret_cast<const char*>(&count),4);
 for(const auto& n:entryNames){const std::array<uint32_t,2> h{uint32_t(n.size()),1};out.write(reinterpret_cast<const char*>(h.data()),8);out.write(n.data(),std::streamsize(n.size()));}
}
#ifndef _WIN64
void registryExit(unsigned slot,CONTEXT& c){require(slot==0&&*reinterpret_cast<uint32_t*>(c.Esp+4)==0x10436ff0,"actual registry exit registration");startupCalls.push_back(0x10436ff0);PrivateX86BoundaryObserverFixture::returnCdecl(c);}
void __cdecl missingFactoryWarning(const char* format,const char* name){require(format&&std::strcmp(format,reinterpret_cast<const char*>(0x104e6c70))==0&&name&&std::strcmp(name,"absent_team_factory")==0,"real missing-factory diagnostic arguments");++missingWarnings;}
void* dictionary=nullptr;uint8_t* registryStorage=nullptr;std::vector<const char*> registryCopies;
void checkRegistry(){
 auto* p=static_cast<const uint8_t*>(dictionary);require(get<uint32_t>(p,0)==0x104e6ff8&&get<uint32_t>(p,4)==0x10001950&&get<uint32_t>(p,12)==256&&get<uint32_t>(p,16)==0,"actual registry header/comparator/capacity/grow");
 require(get<uint32_t>(p,8)==uintptr_t(registryStorage)&&get<uint32_t>(p,28)==uintptr_t(registryStorage)&&get<uint16_t>(p,22)==140&&get<uint16_t>(p,24)==0xffff&&get<uint16_t>(p,26)==139,"registry controls and storage identity");
 require(live(registryStorage)&&block(registryStorage).size==4096,"registry retained node storage");std::set<unsigned> seen;std::set<const char*> entryNames;
 auto visit=[&](auto&& self,unsigned id,unsigned parent,const std::string* lo,const std::string* hi)->unsigned{
  if(id==0xffff)return 1;require(id<140&&seen.insert(id).second,"actual registry node range/unique reachability");auto* n=registryStorage+16*id;const auto left=get<uint16_t>(n,0),right=get<uint16_t>(n,2),up=get<uint16_t>(n,4),color=get<uint16_t>(n,6);require(up==parent&&color<=1&&get<uint32_t>(n,12)==0x105eec78,"registry parent/color/borrowed factory");
  const auto* text=reinterpret_cast<const char*>(get<uint32_t>(n,8));require(live(text)&&entryNames.insert(text).second&&block(const_cast<char*>(text)).size==std::strlen(text)+1,"registry exclusive copied name ownership");const auto key=lower(text);require((!lo||*lo<key)&&(!hi||key<*hi),"registry strict ASCII ordering");
  if(color==0)for(unsigned child:{unsigned(left),unsigned(right)})if(child!=0xffff)require(child<140&&get<uint16_t>(registryStorage+16*child,6)==1,"registry no adjacent red nodes");
  const auto a=self(self,left,id,lo,&key),b=self(self,right,id,&key,hi);require(a==b,"registry equal black depth");return a+color;
 };
 const auto root=get<uint16_t>(p,20);require(root<140&&get<uint16_t>(registryStorage+16*root,6)==1,"registry black root");visit(visit,root,0xffff,nullptr,nullptr);require(seen.size()==140,"registry complete reachability");
 std::vector<std::string> actual;registryCopies.clear();for(unsigned i=0;i<140;++i){const auto* text=reinterpret_cast<const char*>(get<uint32_t>(registryStorage+16*i,8));actual.push_back(text);registryCopies.push_back(text);}auto expected=registeredNames;std::sort(actual.begin(),actual.end());std::sort(expected.begin(),expected.end());require(actual==expected,"registry complete copied entryNames after caller mutation");
 for(size_t j=140*16;j<4096;++j)require(registryStorage[j]==0xa5,"registry untouched capacity tail");require(*reinterpret_cast<uint32_t*>(0x105eec78)==0x105128ac,"borrowed factory object preserved");guards();
}
void registrySnapshot(std::ofstream& out){checkRegistry();auto entryNames=registeredNames;std::sort(entryNames.begin(),entryNames.end());emitRegistry(out,entryNames);}
#else
FactoryHost factoryServices;SourceClassnamePoolCandidate<FactoryHost> entityNames(factoryServices);
struct TeamFactory{
 void* create(const char* name){const SourceBaseEntityConstructionBindingsCandidate binding{uintptr_t(current),0x10000e101ull,0x10000e102ull,0x10000e103ull,0x10000e105ull,uintptr_t(current+16),0x10000e107ull};states[actor]=sourceTeamEntityFreshFactoryCandidate(factoryServices,entityNames,logical,notificationState,binding,0x10000e109ull,uintptr_t(current+12),120,name,pending,[&](unsigned stage,const auto& value){ownedObserve(stage,value,entityNames.size());});return current+12;}
} teamFactory;
SourceEntityFactoryRegistryCandidate<TeamFactory,FactoryHost> registry(factoryServices);
void registrySnapshot(std::ofstream& out){std::vector<std::string> entryNames;std::set<const char*> copies;for(const auto& e:registry.entries()){require(e.factory==&teamFactory&&live(e.name)&&copies.insert(e.name).second&&block(const_cast<char*>(e.name)).size==std::strlen(e.name)+1,"owned registry borrowed factory/exclusive name storage");require(uintptr_t(e.factory)>UINT32_MAX&&uintptr_t(e.name)>UINT32_MAX,"registry native-width identities");entryNames.emplace_back(e.name);}auto expected=registeredNames;std::sort(entryNames.begin(),entryNames.end());std::sort(expected.begin(),expected.end());require(entryNames==expected,"owned registry copied entryNames");emitRegistry(out,entryNames);guards();}
#endif
#include "classname_index_inspection_test_fixture.h"
int main(int argc,char** argv){try{
 require(argc==3,"server or -, output required");
#ifndef _WIN64
 indexHistory.open(std::string(argv[2])+".index.local.bin",std::ios::binary);require(bool(indexHistory),"index metadata output");
#endif
SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);registeredNames.push_back("tf_team");for(unsigned i=0;i<139;++i)registeredNames.push_back("team_alias_"+std::to_string(i));
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1],0x723670);image.seal();table[1]=uintptr_t(&factoryAllocate);table[3]=uintptr_t(&resizeBoundary);table[5]=uintptr_t(&factoryRelease);engineTable[0x58/4]=uintptr_t(&createRecord);*reinterpret_cast<uint32_t*>(0x1043c254)=uint32_t(uintptr_t(&allocatorOwner));*reinterpret_cast<uint32_t*>(0x10635ca0)=uint32_t(uintptr_t(clockBytes.data()));*reinterpret_cast<uint32_t*>(0x10635ca8)=uint32_t(uintptr_t(&engine));*reinterpret_cast<uint32_t*>(0x1043c29c)=uint32_t(uintptr_t(&randomService));*reinterpret_cast<uint32_t*>(0x1043c234)=uint32_t(uintptr_t(&missingFactoryWarning));std::memset(reinterpret_cast<void*>(0x106de6ac),0,12);*reinterpret_cast<uint32_t*>(0x1072366c)=1;*reinterpret_cast<uint32_t*>(0x106065dc)=7;
 const std::vector<uint8_t> imageInitial(image.base,image.base+image.size);PrivateX86BoundaryObserverFixture bp{{0x103ebfce,0,0,0},registryExit};bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1042dc70)();bp.configure(false);require(startupCalls==std::vector<uint32_t>{0x10436ff0},"genuine registry startup");dictionary=reinterpret_cast<void*>(0x1066f3a8);require(reinterpret_cast<void*(__cdecl*)()>(0x10266af0)()==dictionary,"same lazy registry without repeat initialization");auto** methods=*reinterpret_cast<void***>(dictionary);
 for(size_t i=1;i<registeredNames.size();++i){auto name=registeredNames[i];reinterpret_cast<void(__thiscall*)(void*,void*,const char*)>(methods[0])(dictionary,reinterpret_cast<void*>(0x105eec78),name.c_str());std::fill(name.begin(),name.end(),'!');}registryStorage=reinterpret_cast<uint8_t*>(get<uint32_t>(static_cast<uint8_t*>(dictionary),8));require(reallocations==1&&liveCount()==141,"genuine registry growth and owned entryNames");
#else
 require(uintptr_t(entityAt(0))>UINT32_MAX&&uintptr_t(edicts.data())>UINT32_MAX,"native64 entity/record identities");for(const auto& original:registeredNames){auto name=original;registry.install(teamFactory,name.c_str());std::fill(name.begin(),name.end(),'!');}require(liveCount()==140,"owned registry entryNames retained");
#endif
 std::ofstream out(argv[2],std::ios::binary);require(bool(out),"output");registrySnapshot(out);
 unsigned lookups=0,factories=0,epochs=0;
 for(const auto& original:registeredNames)for(unsigned upper=0;upper<2;++upper){auto query=original;if(upper)for(char& c:query)if(c>='a'&&c<='z')c=char(c-32);const auto before=query;
#ifndef _WIN64
  require(reinterpret_cast<uintptr_t(__thiscall*)(void*,const char*)>(methods[3])(dictionary,query.c_str())==0x105eec78,"real registered lookup");
#else
  require(registry.find(query.c_str())==&teamFactory,"owned registered lookup");
#endif
  require(query==before,"borrowed lookup name changed");++lookups;
 }
 for(const char* missing:std::array<const char*,3>{{nullptr,"","absent_team_factory"}}){
#ifndef _WIN64
  require(!reinterpret_cast<void*(__thiscall*)(void*,const char*)>(methods[3])(dictionary,missing),"real missing lookup");
#else
  require(!registry.find(missing),"owned missing lookup");
#endif
  ++lookups;
 }
#ifdef _WIN64
 const auto beforeEntries=registry.entries();const auto beforeBlocks=blocks.size();const char nonAscii[]="\x80";
 for(const char* invalid:std::array<const char*,4>{{nullptr,"","TF_TEAM",nonAscii}}){bool rejected=false;try{registry.install(teamFactory,invalid);}catch(const std::invalid_argument&){rejected=true;}require(rejected&&registry.entries().size()==beforeEntries.size()&&blocks.size()==beforeBlocks,"unsupported registry install refused before mutation");for(size_t i=0;i<beforeEntries.size();++i)require(registry.entries()[i].name==beforeEntries[i].name&&registry.entries()[i].factory==beforeEntries[i].factory,"refusal preserves registered identities");}
#endif
#ifndef _WIN64
 require(!reinterpret_cast<void*(__cdecl*)(const char*,int32_t,bool)>(0x1016fe60)("absent_team_factory",-1,true)&&missingWarnings==1,"actual missing factory diagnostic and refusal");
 bp.entries={0x103ebfce,0,0,0};bp.observe=startup;bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041d6d0)();bp.configure(false);
#else
 require(!registry.create("absent_team_factory",[](const char* name){require(std::strcmp(name,"absent_team_factory")==0,"owned missing name");++missingWarnings;})&&missingWarnings==1,"owned missing factory refusal");
#endif
 for(stream=0;stream<3;++stream)for(provided=0;provided<2;++provided)for(order=0;order<2;++order)for(namePattern=0;namePattern<2;++namePattern){
  events.clear();classIds.clear();randomRequests=entityAllocations=entityReleases=recordRequests=0;clockBytes.fill(0xe7);put<uint32_t>(clockBytes.data(),0x18,120);recordBytes.fill(0xd3);for(auto& a:arenas)a.fill(0xa5);
  for(unsigned i=0;i<actorCount;++i){auto* r=recordAt(indexOrders[order][i]);put<uint32_t>(r,0,0x7fffffff);put<uint32_t>(r,4,0xaabbccdd);put<uint32_t>(r,8,0x12345678);put<uint32_t>(r,12,0x11223344);
#ifdef _WIN64
   edicts[indexOrders[order][i]]={0x7fffffff,0xaabbccdd,0x12345678,0x11223344};
#endif
  }
#ifndef _WIN64
  put<uint32_t>(clockBytes.data(),0x58,uint32_t(uintptr_t(recordBytes.data()+32)));std::memset(owner,0xa5,ownerSpan);bp.entries={0x103ebfce,0,0,0};bp.observe=startup;bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041acc0)();reinterpret_cast<void(__cdecl*)()>(0x1041ad20)();bp.configure(false);
#else
  sourceEntityListInitializeCandidate(logical,0x10000e102ull,true,randomService);notificationState.initialize(0x10000e10aull);
#endif
#ifndef _WIN64
  bp.entries={0x103ebfce,0,0,0};bp.observe=indexExit;bp.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1041ad40)();bp.configure(false);
#else
  require(classnameIndex.groups().empty(),"index must be retired between epochs");indexedBindings={};
#endif
  indexSnapshot(out,0);
  require(randomRequests==8192,"genuine owner serial initialization");checkNotificationInitialization();const auto beforeClock=clockBytes;const std::array<uint32_t,5> header{1,stream,provided,order,namePattern};out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));std::vector<std::pair<const char*,std::string>> classCopies;
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);std::string query=namePattern?"tf_team":createNames[actor];const auto beforeQuery=query;constructing=true;const auto eventStart=events.size();
#ifndef _WIN64
   const auto beforeArenas=arenas;std::array<uint8_t,notificationSpan> beforeNotifications{};std::memcpy(beforeNotifications.data(),notifications,notificationSpan);const std::vector<uint8_t> before(image.base,image.base+image.size);require(*reinterpret_cast<uint32_t*>(0x106065d4)==0,"outer helper starts without pending record");bp.entries={0x100b7ed0,0x10218a70,0x100cd1a0,0x100cd200};bp.observe=factoryObserver;bp.configure(true);require(reinterpret_cast<void*(__cdecl*)(const char*,int32_t,bool)>(0x1016fe60)(query.c_str(),provided?int32_t(indexOrders[order][actor]):-1,true)==current,"real indexed creation true branch");bp.configure(false);require(*reinterpret_cast<uint32_t*>(0x106065d4)==0,"real pending consumed");
   auto expectedImage=before;for(const auto& allowed:std::array<std::pair<uint32_t,size_t>,4>{{{0x1060ee9c,28},{0x1060eeb8,ownerSpan},{0x10637ed8,0x20},{0x106065d4,4}}})std::memcpy(expectedImage.data()+allowed.first-0x10000000,reinterpret_cast<const void*>(allowed.first),allowed.second);const auto oldGuard=get<uint32_t>(before.data(),0x637ed0),newGuard=*reinterpret_cast<uint32_t*>(0x10637ed0);if(oldGuard!=newGuard){require(oldGuard==0&&newGuard==1&&*reinterpret_cast<uint32_t*>(0x10637ec8)==UINT32_MAX&&*reinterpret_cast<uint32_t*>(0x10637ecc)==0x1ffff,"real lazy pool marker transition");put<uint32_t>(expectedImage.data(),0x637ec8,UINT32_MAX);put<uint32_t>(expectedImage.data(),0x637ecc,0x1ffff);put<uint32_t>(expectedImage.data(),0x637ed0,1);}require(std::memcmp(image.base,expectedImage.data(),image.size)==0,"factory changed unrelated registry/server image");require(std::memcmp(beforeNotifications.data(),notifications,notificationSpan)==0,"actual fresh notifications unchanged");for(size_t i=0;i<actorCount;++i)for(size_t j=0;j<arenas[i].size();++j)if((i!=actor&&!(i<actor&&j>=64+0x374&&j<64+0x378))||j<64||j>=64+0x42c)require(arenas[i][j]==beforeArenas[i][j],"other entity and physical guards unchanged");const auto* cls=reinterpret_cast<const char*>(get<uint32_t>(current,0x5c));
#else
   pending=provided?factoryServices.createSpecifiedEdict(int32_t(indexOrders[order][actor])):nullptr;require(registry.create(query.c_str(),[](const char*){++missingWarnings;})==current+12&&!pending,"owned registered positive factory creation");const auto* cls=states[actor].classname;indexedBindings[actor]={&states[actor].base,cls,states[actor].base.network.slot08,nullptr,nullptr};classnameIndex.add(indexedBindings[actor]);if(actor==0){const auto groupsBefore=classnameIndex.groups();const auto bindingsBefore=indexedBindings;bool rejected=false;try{classnameIndex.clear();}catch(const std::invalid_argument&){rejected=true;}require(rejected&&classnameIndex.groups().size()==groupsBefore.size(),"active index clear refused");rejected=false;try{classnameIndex.add(indexedBindings[actor]);}catch(const std::invalid_argument&){rejected=true;}require(rejected&&classnameIndex.groups().size()==groupsBefore.size(),"duplicate membership refused");for(size_t j=0;j<groupsBefore.size();++j)require(classnameIndex.groups()[j].name==groupsBefore[j].name&&classnameIndex.groups()[j].head==groupsBefore[j].head,"refusal preserves index groups");for(size_t j=0;j<actorCount;++j)require(indexedBindings[j].base==bindingsBefore[j].base&&indexedBindings[j].classname==bindingsBefore[j].classname&&indexedBindings[j].identity==bindingsBefore[j].identity&&indexedBindings[j].previous==bindingsBefore[j].previous&&indexedBindings[j].next==bindingsBefore[j].next,"refusal preserves bindings");}const auto& baseState=states[actor].base;require(uintptr_t(&states[actor])>UINT32_MAX&&baseState.primaryInterface==0x10000e109ull&&baseState.network.primaryInterface==0x10000e102ull&&baseState.network.secondaryInterface==0x10000e103ull&&baseState.network.deferredList==0x10000e105ull&&baseState.network.deferredReceiver==uintptr_t(current+16)&&baseState.collisionInterface==0x10000e107ull,"owned full-width constructed interface and receiver bindings");
#endif
   constructing=false;require(query==beforeQuery&&events.size()==eventStart+4&&live(cls)&&cls!=query.c_str(),"query lifetime and genuine factory observations");classCopies.push_back({cls,cls});std::fill(query.begin(),query.end(),'!');for(const auto& e:classCopies)require(live(e.first)&&std::strcmp(e.first,e.second.c_str())==0,"classname survives query mutation");require(clockBytes==beforeClock,"factory clock preserved");out.write(reinterpret_cast<const char*>(events.data()+eventStart),4*sizeof(events[0]));snapshot(out,actor+1);indexSnapshot(out,actor+1);guards();++factories;
  }
  require(entityAllocations==5&&recordRequests==5u,"factory allocation/record requests");
  if(stream==2&&provided==1&&order==1&&namePattern==1){registrySnapshot(out);
#ifndef _WIN64
   reinterpret_cast<void(__cdecl*)()>(0x10436ff0)();for(auto* name:registryCopies)require(!live(name),"actual registry entryNames retired");require(!live(registryStorage)&&*reinterpret_cast<uint32_t*>(0x105eec78)==0x105128ac,"actual registry storage released,borrowed factory unchanged");auto* retiredDictionary=static_cast<const uint8_t*>(dictionary);require(get<uint32_t>(retiredDictionary,0)==0x104e6ff8&&get<uint32_t>(retiredDictionary,4)==0x10001950&&get<uint32_t>(retiredDictionary,8)==0&&get<uint32_t>(retiredDictionary,12)==0&&get<uint32_t>(retiredDictionary,16)==0&&get<uint32_t>(retiredDictionary,20)==0xffff&&get<uint32_t>(retiredDictionary,24)==UINT32_MAX&&get<uint32_t>(retiredDictionary,28)==uintptr_t(registryStorage),"complete retired registry bytes and opaque dangling cache");
#else
   registry.clear();require(registry.entries().empty(),"owned registry cleared");
#endif
   emitRegistry(out,{});for(const auto& e:classCopies)require(live(e.first)&&std::strcmp(e.first,e.second.c_str())==0,"registry cleanup must preserve entity classname copies");snapshot(out,5);indexSnapshot(out,5);
  }
  const std::array<std::array<unsigned,5>,2> removals{{{{2,0,4,3,1}},{{4,3,2,1,0}}}};
  for(unsigned k=0;k<7;++k){const auto selected=k<5?removals[order][k]:k==5?removals[order][0]:UINT32_MAX;
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,void*)>(0x10110430)(owner,selected==UINT32_MAX?nullptr:entityAt(selected));
#else
   classnameIndex.remove(selected==UINT32_MAX?nullptr:&indexedBindings[selected]);
#endif
   snapshot(out,5);indexSnapshot(out,5);
  }
#ifndef _WIN64
  reinterpret_cast<void(__cdecl*)()>(0x10432f00)();
#else
  classnameIndex.clear();
#endif
  snapshot(out,5);indexSnapshot(out,5,true);
  for(actor=0;actor<actorCount;++actor){current=entityAt(actor);
#ifndef _WIN64
   reinterpret_cast<void(__thiscall*)(void*,uint32_t)>(0x10111760)(owner,indexOrders[order][actor]);reinterpret_cast<void(__cdecl*)(void*)>(0x10173400)(current);
#else
   require(sourceEntityListRemoveCandidate(logical,true,indexOrders[order][actor],&states[actor].base,&edicts[indexOrders[order][actor]],uintptr_t(current),[](unsigned){}),"owned reserved retirement");++entityReleases;
#endif
  }
  require(entityReleases==5,"retained entity storage balanced");
#ifndef _WIN64
  reinterpret_cast<void(__thiscall*)(void*)>(0x1038bb10)(reinterpret_cast<void*>(0x10637ed8));
#else
  entityNames.clear();
#endif
  for(const auto& e:classCopies)require(!live(e.first),"separate classname ownership retired");guards();++epochs;
 }
#ifndef _WIN64
 reinterpret_cast<void(__thiscall*)(void*)>(0x1038bbd0)(reinterpret_cast<void*>(0x10637ed8));indexHistory.close();require(bool(indexHistory),"index metadata close");image.verify();require(indexExitRegistrations==24,"index registered lifecycle count");require(startupCalls.size()==50,"actual registry/pool/owner destructor registration count");require(startupCalls[0]==0x10436ff0&&startupCalls[1]==0x10434090,"actual registry/pool registration order");for(size_t i=2;i<50;i+=2)require(startupCalls[i]==0x10432ea0&&startupCalls[i+1]==0x10432ee0,"actual owner/notification exit registration order");auto expected=imageInitial;put<uint32_t>(expected.data(),0x637ed4,0x10497a24);require(*reinterpret_cast<uint32_t*>(0x1066d380)==UINT32_MAX&&*reinterpret_cast<uint32_t*>(0x1066d384)==0x1ffff&&*reinterpret_cast<uint32_t*>(0x1066d388)==1,"actual lazy registry marker values");put<uint32_t>(expected.data(),0x66d380,UINT32_MAX);put<uint32_t>(expected.data(),0x66d384,0x1ffff);put<uint32_t>(expected.data(),0x66d388,1);for(const auto& span:std::array<std::pair<uint32_t,size_t>,7>{{{0x1060ee9c,28},{0x1060eeb8,ownerSpan},{0x105a0208,notificationSpan},{0x10637ec8,12},{0x10637ed8,0x20},{0x1066f3a8,0x20},{0x1066f3c8,4}}})std::memcpy(expected.data()+span.first-0x10000000,reinterpret_cast<const void*>(span.first),span.second);if(std::memcmp(image.base,expected.data(),image.size)!=0){unsigned shown=0;for(size_t j=0;j<image.size&&shown<16;++j)if(image.base[j]!=expected[j]){std::cerr<<"UNDECLARED_FINAL_WRITE va="<<std::hex<<(0x10000000+j)<<" before="<<unsigned(expected[j])<<" after="<<unsigned(image.base[j])<<std::dec<<"\n";++shown;}throw std::runtime_error("whole final server image changed undeclared bytes");}
#endif
 require(liveCount()==0,"all registry/classname allocation lifetimes balanced");guards();out.close();require(bool(out),"output close");std::cout<<"{\"registrations\":140,\"lookups\":"<<lookups<<",\"epochs\":"<<epochs<<",\"factories\":"<<factories<<",\"missing_warnings\":"<<missingWarnings<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
