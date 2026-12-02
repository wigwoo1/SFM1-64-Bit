// TEST ONLY whole original maintenance with genuine CRT/FS versus owned64 plan.
#include "engine_keyvalues_reference_fixture.h"
#include "engine_crt_reference_fixture.h"
#include "engine_real_filesystem_reference_fixture.h"
#include "event_schema_reference_inspection_fixture.h"
#ifdef _WIN64
#include "source_addon_list_maintenance_candidate.h"
#include "source_gameinfo_document_reader_candidate.h"
#endif
#include <filesystem>
#include <optional>

void addonTreeWire(std::ostream& out,const SourceMaterialPatchNodeCandidate& node){text(out,node.key);emit(out,node.kind);if(node.kind==1)text(out,node.text);else if(node.kind==2||node.kind==3)emit(out,node.bits);else require(node.kind==0,"checked addon tree kind");std::vector<const SourceMaterialPatchNodeCandidate*> children;for(const auto& child:node.children)children.push_back(&child);std::stable_sort(children.begin(),children.end(),[](auto* a,auto* b){return a->key<b->key;});emit(out,uint32_t(children.size()));for(auto* child:children)addonTreeWire(out,*child);}
std::string addonFileBytes(const std::filesystem::path& p){std::ifstream in(p,std::ios::binary);require(bool(in),"actual addon file observation");std::string bytes((std::istreambuf_iterator<char>(in)),{});require(!in.bad(),"addon file read");return bytes;}
#ifndef _WIN64
std::filesystem::path addonCurrentPath;void* addonFs=nullptr;void* addonSecondary=nullptr;unsigned addonSaves=0,addonOpens=0,addonExists=0,addonDeletes=0;uint32_t addonSaveResult=UINT32_MAX;std::optional<SourceMaterialPatchNodeCandidate> addonIntended;
void addonObserve(unsigned slot,CONTEXT& c){auto* stack=reinterpret_cast<void*>(c.Esp);
 if(slot==0){require(c.Eip==0x10171026,"whole actual SaveToFile returned to maintenance");auto* node=reinterpret_cast<Node>(uintptr_t(c.Ebx));std::vector<const void*> allocations;addonIntended=extract(node,allocations);addonSaveResult=c.Eax&255;++addonSaves;}
 else{
  require(c.Ecx==uintptr_t(slot==2?addonFs:addonSecondary),"actual filesystem owner/subobject");auto* path=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4)));require(path&&std::filesystem::path(path).lexically_normal()==addonCurrentPath.lexically_normal(),"only exact disposable addonlist file read/write/delete");
  if(slot==1){require(rd<uint32_t>(stack,8)==0,"actual FileExists null path id");if(rd<uint32_t>(stack,0)==0x10171039){auto* node=reinterpret_cast<Node>(uintptr_t(c.Ebx));std::vector<const void*> allocations;addonIntended=extract(node,allocations);++addonExists;}}
  else if(slot==2){require(rd<uint32_t>(stack,8)==0,"actual RemoveFile null path id");++addonDeletes;}
  else{require(std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8))))=="wb"&&rd<uint32_t>(stack,12)==0,"actual SaveToFile opens wb with null path id");++addonOpens;}
 }
 c.EFlags|=0x10000;
}
#else
struct AddonNativeReader{bool read(const std::string& path,std::string& bytes){std::ifstream in(path,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();}};
SourceAddonInventoryCandidate addonInventory(const std::filesystem::path& folder){SourceAddonInventoryCandidate result;for(const auto& entry:std::filesystem::directory_iterator(folder/"addons")){const auto name=entry.path().filename().string();if(sourceMaterialPatchLowerCandidate(entry.path().extension().string())==".vpk")result.packages.push_back(name);if(entry.is_directory())result.directories.push_back({name,std::filesystem::exists(entry.path()/"addoninfo.txt")});}return result;}
#endif

int main(int argc,char** argv){try{
 require(argc==6,"engine/providers/imports/root/wire or dash/dash/dash/root/wire");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);const auto folder=std::filesystem::canonical(argv[4]);require(folder.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated disposable addon fixtures");std::ofstream out(argv[5],std::ios::binary);require(bool(out),"addon plan wire");
#ifndef _WIN64
 AddVectoredExceptionHandler(0,diagnostic);NativePrivateWorldImageFixture image(argv[1]);image.seal();Providers providers(argv[2]);NativeMaterialFileSystemFixture filesystem(argv[2]);addonFs=filesystem.object;addonSecondary=static_cast<uint8_t*>(addonFs)+4;
 std::ifstream imports(argv[3]);uint32_t address;std::string symbol;unsigned bound=0;auto kernel=GetModuleHandleW(L"kernel32.dll");while(imports>>std::hex>>address>>symbol){auto target=GetProcAddress(kernel,symbol.c_str());require(target,"actual kernel I/O import");wr<uint32_t>(image.base,address-0x10000000,uint32_t(uintptr_t(target)));++bound;}require(bound>50,"complete authenticated kernel I/O import set");
 kvTable.fill(uintptr_t(&unsupported));kvTable[1]=uintptr_t(&kvAllocate);kvTable[2]=uintptr_t(&kvFree);kvTable[3]=uintptr_t(&ciSymbol);kvTable[4]=uintptr_t(&csName);kvTable[9]=uintptr_t(&combinedSymbol);wr<uint32_t>(image.base,0x31a6a0,uint32_t(uintptr_t(&keyValuesSystem)));
 for(const auto& entry:std::vector<std::pair<uint32_t,const char*>>{{0x1031a4c0,"?Lock@CThreadFastMutex@@ACEXII@Z"},{0x1031a4d4,"?DevMsg@@YAXPBDZZ"},{0x1031a4dc,"Error"},{0x1031a4e4,"Warning"},{0x1031a480,"DevMsg"}}){auto target=GetProcAddress(providers.tier,entry.second);require(target,"actual tier0 I/O/diagnostic import");wr<uint32_t>(image.base,entry.first-0x10000000,uint32_t(uintptr_t(target)));}
 EngineCRTReferenceFixture runtime(image);reinterpret_cast<void(__cdecl*)()>(0x10312cb0)();const auto quote=expectedQuote();require(std::memcmp(image.base+0x6b82b0,quote.data(),quote.size())==0,"genuine quote converter");require(reinterpret_cast<int(__cdecl*)()>(0x102f11a2)()==0,"genuine lowIO startup");auto* low=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1120)));require(live(low)&&block(low).size==2048,"actual lowIO owner");require(reinterpret_cast<int(__cdecl*)()>(0x102e2e45)()==0,"genuine stdio startup");auto* streams=reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(image.base,0x6c1244)));require(live(streams)&&block(streams).size==2048,"actual stream table owner");const auto baseline=liveCount();require(baseline==3,"CRT/lowIO/stdio exact selected baseline");
 std::vector<void*> baselineOwners;for(const auto& b:blocks)if(b.live)baselineOwners.push_back(b.bytes.get()+32);require(baselineOwners.size()==3&&std::find(baselineOwners.begin(),baselineOwners.end(),low)!=baselineOwners.end()&&std::find(baselineOwners.begin(),baselineOwners.end(),streams)!=baselineOwners.end(),"exact initial CRT and two I/O owner identities");
 const std::array<unsigned,2> ioLockSlots{{11,19}};std::array<void*,2> ioLockOwners{};
 for(auto slot:ioLockSlots)require(rd<uint32_t>(image.base,0x416af0+slot*8)==0&&rd<uint32_t>(image.base,0x416af4+slot*8)==0,"I/O locks start genuinely absent and dynamically owned");
 auto checkIoOwners=[&](bool first){
  for(size_t i=0;i<ioLockSlots.size();++i){const auto at=0x416af0+ioLockSlots[i]*8;auto* lock=reinterpret_cast<CRITICAL_SECTION*>(uintptr_t(rd<uint32_t>(image.base,at)));require(lock&&rd<uint32_t>(image.base,at+4)==0&&live(lock)&&block(lock).size==24&&sizeof(*lock)==24,"actual lazily allocated CRT I/O critical-section owner");require(lock->RecursionCount==0&&lock->OwningThread==nullptr,"genuine CRT I/O lock released after maintenance/reload");require(std::find(baselineOwners.begin(),baselineOwners.end(),lock)==baselineOwners.end(),"dynamic lock never aliases initial owners");if(first)ioLockOwners[i]=lock;else require(ioLockOwners[i]==lock,"exact I/O lock identity retained until CRT retirement");}
  require(ioLockOwners[0]!=ioLockOwners[1],"exclusive distinct dynamic I/O locks");
  for(auto* p:baselineOwners)require(live(p),"initial CRT/I/O owners remain live");
  for(const auto& b:blocks)if(b.live){auto* p=b.bytes.get()+32;require(std::find(baselineOwners.begin(),baselineOwners.end(),p)!=baselineOwners.end()||std::find(ioLockOwners.begin(),ioLockOwners.end(),p)!=ioLockOwners.end(),"no unrelated node/string/vector owner leaks hidden by I/O locks");}
  require(liveCount()==baselineOwners.size()+ioLockOwners.size(),"only exact initial and real process-lifetime I/O lock owners remain");
 };
 auto* secondaryMethods=*static_cast<uintptr_t**>(addonSecondary);require(secondaryMethods[10]==uintptr_t(filesystem.module)+0xcaa0&&filesystem.table[18]==uintptr_t(filesystem.module)+0x6890,"actual FileExists and RemoveFile identities");std::ofstream physical(std::string(argv[5])+".physical.bin",std::ios::binary);require(bool(physical),"original physical evidence wire");
#else
 require(sizeof(void*)==8&&std::string(argv[1])=="-"&&std::string(argv[2])=="-"&&std::string(argv[3])=="-","native plan independent of original runtime");AddonNativeReader reader;
#endif
 for(unsigned index=0;index<12;++index){const auto current=folder/("case"+std::to_string(index));const auto path=current/"addonlist.txt";emit(out,uint32_t(index));
#ifndef _WIN64
  addonCurrentPath=path;addonSaves=addonOpens=addonExists=addonDeletes=0;addonSaveResult=UINT32_MAX;addonIntended.reset();HANDLE held=INVALID_HANDLE_VALUE;if(index>=10){held=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);require(held!=INVALID_HANDLE_VALUE,"actual addonlist OS lock denies writes/delete");}
  {PrivateX86BoundaryObserverFixture observer{{0x10171026,uint32_t(secondaryMethods[10]),uint32_t(filesystem.table[18]),uint32_t(secondaryMethods[2])},addonObserve};observer.configure(true);const auto base=current.string()+"\\";reinterpret_cast<void(__cdecl*)(void*,const char*)>(0x101708d0)(addonFs,base.c_str());observer.configure(false);}
  if(held!=INVALID_HANDLE_VALUE)require(CloseHandle(held)!=FALSE,"retire actual addonlist file lock");require(addonIntended&&addonSaves+addonExists==1&&addonOpens==addonSaves&&addonDeletes<=addonExists,"whole maintenance selects exactly save or existing-file predicate");emit(out,uint32_t(addonSaves?0:1));addonTreeWire(out,*addonIntended);
  emit(physical,uint32_t(index));for(auto value:{addonSaves,addonOpens,addonExists,addonDeletes,addonSaveResult})emit(physical,uint32_t(value));const bool exists=std::filesystem::exists(path);emit(physical,uint32_t(exists));if(exists){text(physical,addonFileBytes(path));auto* root=reinterpret_cast<Node(__cdecl*)(const char*)>(0x10171fc0)(path.string().c_str());require(root,"genuine reload after actual persistence attempt");std::vector<const void*> allocations;addonTreeWire(physical,extract(root,allocations));dispose(root);for(auto* p:allocations)require(!live(p),"reload owners retired");}
  checkIoOwners(index==0);guards();image.verify();filesystem.verify();providers.verify();
#else
  auto listDocument=sourceGameInfoReadDocumentCandidate(reader,path.string());auto plan=sourceAddonListMaintenanceCandidate(std::move(listDocument),addonInventory(current));require(uintptr_t(&plan)>UINT32_MAX,"native owned plan retains native pointer width");emit(out,uint32_t(plan.disposition));addonTreeWire(out,plan.document);
#endif
 }
#ifndef _WIN64
 physical.close();require(bool(physical),"physical evidence closes");reinterpret_cast<void(__cdecl*)()>(0x102e2ef6)();require(!live(streams),"actual stdio table retired");reinterpret_cast<void(__cdecl*)()>(0x102f13e7)();require(!live(low),"actual lowIO owner retired");for(unsigned i=0;i<64;++i)require(rd<uint32_t>(image.base,0x6c1120+4*i)==0,"all lowIO references clear");runtime.stop();for(size_t i=0;i<ioLockSlots.size();++i)require(!live(ioLockOwners[i])&&rd<uint32_t>(image.base,0x416af0+ioLockSlots[i]*8)==0,"actual CRT cleanup deletes/frees/clears each dynamic I/O lock");require(liveCount()==0,"all selected CRT/I/O/document/string/vector owners balanced");image.verify();filesystem.verify();providers.verify();guards();
#endif
 out.close();require(bool(out),"addon plan wire closes");std::cout<<"{\"passed\":true,\"cases\":12}\n";return 0;
 }catch(const std::exception& error){std::cerr<<"ADDON_MAINTENANCE_FAILED: "<<error.what()<<'\n';return 1;}}
