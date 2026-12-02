#pragma once
// TEST ONLY genuine registry-driven addon transfer. RegOverridePredefKey confines
// actual HKCU reads to a fresh volatile registry fixture in THIS probe process.
// Only opaque owned *.vpk-named files are transferred; no VPK parser/mount claim.
#include <set>
struct AddonRegistryTransferReferenceFixture {
 NativePrivateWorldImageFixture& image;void* filesystem;uintptr_t fsBase;
 std::filesystem::path root,source,destination;std::string registryName;
 HKEY registryRoot=nullptr,steamKey=nullptr,observedKey=nullptr;bool overridden=false;
 inline static AddonRegistryTransferReferenceFixture* active=nullptr;
 unsigned caseIndex=0,opens=0,queries=0;std::vector<std::pair<unsigned,std::string>> mutations;
 std::set<std::string> admittedNames;
 static void bind(NativePrivateWorldImageFixture& image){auto module=GetModuleHandleW(L"advapi32.dll");require(module,"actual registry provider");for(const auto& entry:std::array<std::pair<uint32_t,const char*>,3>{{{0x1031a008,"RegOpenKeyExA"},{0x1031a004,"RegQueryValueExA"},{0x1031a014,"RegCloseKey"}}}){auto p=GetProcAddress(module,entry.second);require(p,"actual authenticated registry API export");wr<uint32_t>(image.base,entry.first-0x10000000,uint32_t(uintptr_t(p)));}}
 AddonRegistryTransferReferenceFixture(NativePrivateWorldImageFixture& im,void* fs,HMODULE fsModule,const std::filesystem::path& fixture):image(im),filesystem(fs),fsBase(uintptr_t(fsModule)),root(std::filesystem::canonical(fixture)){
  require(!active&&root.generic_string().rfind("D:/SFM64-development-tests/",0)==0,"exclusive dedicated addon fixture");active=this;
  registryName="Software\\SFM64DisposableAddon_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(GetTickCount64());DWORD disposition=0;
  require(RegCreateKeyExA(HKEY_CURRENT_USER,registryName.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&registryRoot,&disposition)==ERROR_SUCCESS&&disposition==REG_CREATED_NEW_KEY,"fresh exclusively owned volatile registry fixture,never overwrite existing key");
  require(RegOverridePredefKey(HKEY_CURRENT_USER,registryRoot)==ERROR_SUCCESS,"actual process-only registry root isolation");overridden=true;
  require(methods(filesystem)[18]==fsBase+0x6890&&methods(filesystem)[19]==fsBase+0x6980,"genuine filesystem RemoveFile/RenameFile identities");
  require(rd<uint32_t>(image.base,0x4c4c20)==0&&rd<uint32_t>(image.base,0x6236c4)==0,"genuine unavailable Steam app-id interfaces,not overwritten");require(reinterpret_cast<int(__cdecl*)()>(0x10184230)()==215,"actual installed app-id fallback215");
 }
 void makeSteamKey(){require(!steamKey,"one isolated Steam fixture key");DWORD disposition=0;require(RegCreateKeyExA(HKEY_CURRENT_USER,"Software\\Valve\\Steam",0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&steamKey,&disposition)==ERROR_SUCCESS&&disposition==REG_CREATED_NEW_KEY,"real isolated Steam subkey creation");}
 void setInstall(const std::filesystem::path& folder){const auto value=std::filesystem::canonical(folder).string();require(value.size()<200,"short confined test registry path");require(RegSetValueExA(steamKey,"SourceModInstallPath",0,REG_SZ,reinterpret_cast<const BYTE*>(value.c_str()),DWORD(value.size()+1))==ERROR_SUCCESS,"real fixture registry value");}
 std::string mutationName(const char* value,bool fromSource)const{
  require(value,"actual mutation path");const auto p=std::filesystem::path(value).lexically_normal();const auto expected=(fromSource?source:destination).lexically_normal();require(p.is_absolute()&&p.parent_path()==expected,"actual filesystem mutation confined to expected disposable directory");const auto name=p.filename().string();require(admittedNames.count(name)==1,"only declared owned addon filenames may be mutated");return name;
 }
 static void observe(unsigned slot,CONTEXT& c){auto& f=*active;auto* s=reinterpret_cast<void*>(c.Esp);
  if(slot==0){require(rd<uint32_t>(s,4)==uint32_t(uintptr_t(HKEY_CURRENT_USER))&&std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,8))))=="Software\\Valve\\Steam"&&rd<uint32_t>(s,12)==0&&rd<uint32_t>(s,16)==KEY_READ,"genuine exact registry key/options/access");++f.opens;}
  else if(slot==1){require(f.caseIndex>0&&std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,8))))=="SourceModInstallPath"&&rd<uint32_t>(s,12)==0&&rd<uint32_t>(s,16)==0&&rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(rd<uint32_t>(s,24))),0)==260,"genuine value query and bounded260byte buffer");f.observedKey=reinterpret_cast<HKEY>(uintptr_t(rd<uint32_t>(s,4)));++f.queries;}
  else{require(c.Ecx==uintptr_t(f.filesystem)&&rd<uint32_t>(s,slot==2?8:12)==0,"actual filesystem owner and null path-id");std::string name;if(slot==2)name=f.mutationName(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,4))),false);else{name=f.mutationName(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,4))),true);require(name==f.mutationName(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(s,8))),false),"actual rename preserves filename");}f.mutations.push_back({slot,std::move(name)});}
  c.EFlags|=0x10000;
 }
 static std::string readFile(const std::filesystem::path& p){std::ifstream file(p,std::ios::binary);require(bool(file),"fixture file opens for observation");std::string bytes((std::istreambuf_iterator<char>(file)),{});require(!file.bad(),"fixture file read");return bytes;}
 void snapshot(std::ostream& out,const std::filesystem::path& folder){std::vector<std::filesystem::path> files;for(const auto& entry:std::filesystem::recursive_directory_iterator(folder)){require(!(GetFileAttributesW(entry.path().c_str())&FILE_ATTRIBUTE_REPARSE_POINT),"fixture contains no redirecting reparse points");if(entry.is_regular_file())files.push_back(entry.path());}std::sort(files.begin(),files.end());emit(out,uint32_t(files.size()));for(const auto& p:files){text(out,p.lexically_relative(folder).generic_string());text(out,readFile(p));}}
 void run(const std::string& wire){std::ofstream registryRecord(wire+".registry-name.local.txt");registryRecord<<registryName;registryRecord.close();require(bool(registryRecord),"record exclusively owned registry cleanup identity");std::ofstream out(wire,std::ios::binary);require(bool(out),"addon transfer wire opens");
  for(caseIndex=0;caseIndex<7;++caseIndex){if(caseIndex==1)makeSteamKey();const auto folder=root/("case"+std::to_string(caseIndex==4?3:caseIndex));source=std::filesystem::canonical(folder/"staging"/"addons"/"215");destination=std::filesystem::canonical(folder/"mod"/"addons");if(caseIndex>=2)setInstall(folder/"staging");
   admittedNames=caseIndex==3?std::set<std::string>{"a.vpk","b.vpk"}:caseIndex>=5?std::set<std::string>{"locked.vpk"}:std::set<std::string>{};
   HANDLE held=INVALID_HANDLE_VALUE;if(caseIndex>=5){const auto locked=(caseIndex==5?source:destination)/"locked.vpk";held=CreateFileW(locked.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);require(held!=INVALID_HANDLE_VALUE,"actual OS lock denies deletion of designated disposable file");}
   opens=queries=0;observedKey=nullptr;mutations.clear();const auto before=liveCount();
   {PrivateX86BoundaryObserverFixture observer{{rd<uint32_t>(image.base,0x31a008),rd<uint32_t>(image.base,0x31a004),uint32_t(methods(filesystem)[18]),uint32_t(methods(filesystem)[19])},observe};observer.configure(true);const auto mod=(folder/"mod").string()+"\\";reinterpret_cast<void(__cdecl*)(void*,const char*)>(0x101705f0)(filesystem,mod.c_str());observer.configure(false);}
   if(held!=INVALID_HANDLE_VALUE)require(CloseHandle(held)!=FALSE,"release actual disposable file lock");
   require(opens==1&&queries==(caseIndex?1u:0u),"actual missing/open/query registry branches");if(observedKey){DWORD size=0;require(RegQueryValueExA(observedKey,"SourceModInstallPath",nullptr,nullptr,nullptr,&size)==ERROR_INVALID_HANDLE,"genuine helper closes its queried registry handle");}
   const unsigned pairs=caseIndex==3?2u:caseIndex>=5?1u:0u;require(mutations.size()==pairs*2,"exact original delete-before-rename count");std::vector<std::string> names;
   for(size_t i=0;i<mutations.size();i+=2){require(mutations[i].first==2&&mutations[i+1].first==3&&mutations[i].second==mutations[i+1].second,"actual deletion immediately precedes each same-name move");names.push_back(mutations[i].second);}std::sort(names.begin(),names.end());require(std::adjacent_find(names.begin(),names.end())==names.end(),"each actual transfer attempted once");
   require(liveCount()==before,"all selected temporary strings/vector storage genuinely retired");guards();image.verify();emit(out,uint32_t(caseIndex));emit(out,uint32_t(opens));emit(out,uint32_t(queries));emit(out,uint32_t(pairs));for(const auto& name:names)text(out,name);snapshot(out,folder);
  }
  out.close();require(bool(out),"addon wire closes");
 }
 void close(){require(overridden&&registryRoot,"live isolated registry mapping");if(steamKey){require(RegCloseKey(steamKey)==ERROR_SUCCESS,"close fixture Steam owner");steamKey=nullptr;}require(RegOverridePredefKey(HKEY_CURRENT_USER,nullptr)==ERROR_SUCCESS,"restore actual HKCU mapping in this process");overridden=false;
  // This fresh branch is the sole cleanup target; no existing registry branch
  // can be adopted because creation requires REG_CREATED_NEW_KEY above.
  require(registryName.rfind("Software\\SFM64DisposableAddon_",0)==0,"owned registry cleanup prefix");require(RegCloseKey(registryRoot)==ERROR_SUCCESS,"close fixture root owner");registryRoot=nullptr;require(RegDeleteTreeA(HKEY_CURRENT_USER,registryName.c_str())==ERROR_SUCCESS,"retire only fresh owned registry branch");HKEY check=nullptr;require(RegOpenKeyExA(HKEY_CURRENT_USER,registryName.c_str(),0,KEY_READ,&check)==ERROR_FILE_NOT_FOUND,"registry fixture fully retired");
 }
 ~AddonRegistryTransferReferenceFixture(){if(overridden)RegOverridePredefKey(HKEY_CURRENT_USER,nullptr);if(steamKey)RegCloseKey(steamKey);if(registryRoot)RegCloseKey(registryRoot);active=nullptr;}
};
