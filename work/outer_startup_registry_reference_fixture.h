#pragma once
// TEST ONLY. The original skin helper creates NON_VOLATILE subkeys. A volatile
// parent rejects that call with ERROR_CHILD_MUST_BE_VOLATILE (1021),so use an
// exclusively owned nonvolatile parent and delete it on normal/exception exits.
// Existing volatile addon fixtures and their accepted profiles remain unchanged.
struct OuterStartupRegistryReferenceFixture {
 std::string registryName;HKEY registryRoot=nullptr,steamKey=nullptr;bool owned=false,overridden=false;
 OuterStartupRegistryReferenceFixture(){
  registryName="Software\\SFM64DisposableOuter_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(GetTickCount64());DWORD disposition=0;
  const auto result=RegCreateKeyExA(HKEY_CURRENT_USER,registryName.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_ALL_ACCESS,nullptr,&registryRoot,&disposition);
  if(result!=ERROR_SUCCESS||disposition!=REG_CREATED_NEW_KEY){if(registryRoot)RegCloseKey(registryRoot);registryRoot=nullptr;throw std::runtime_error("fresh exclusive outer registry parent required");}
  owned=true;if(RegOverridePredefKey(HKEY_CURRENT_USER,registryRoot)!=ERROR_SUCCESS){RegCloseKey(registryRoot);registryRoot=nullptr;RegDeleteTreeA(HKEY_CURRENT_USER,registryName.c_str());owned=false;throw std::runtime_error("exclusive outer registry isolation");}overridden=true;
  require(rd<uint32_t>(reinterpret_cast<void*>(0x104c4c20),0)==0&&rd<uint32_t>(reinterpret_cast<void*>(0x106236c4),0)==0&&reinterpret_cast<int(__cdecl*)()>(0x10184230)()==215,"actual unavailable app-id fallback before activation");
 }
 OuterStartupRegistryReferenceFixture(const OuterStartupRegistryReferenceFixture&)=delete;
 OuterStartupRegistryReferenceFixture& operator=(const OuterStartupRegistryReferenceFixture&)=delete;
 void makeSteamKey(){require(!steamKey,"one owned outer Steam key");DWORD disposition=0;require(RegCreateKeyExA(HKEY_CURRENT_USER,"Software\\Valve\\Steam",0,nullptr,REG_OPTION_NON_VOLATILE,KEY_ALL_ACCESS,nullptr,&steamKey,&disposition)==ERROR_SUCCESS&&disposition==REG_CREATED_NEW_KEY,"fresh synthetic outer Steam key");}
 void close(){
  require(owned&&overridden&&registryRoot&&registryName.rfind("Software\\SFM64DisposableOuter_",0)==0,"exclusive live outer registry ownership");
  if(steamKey){require(RegCloseKey(steamKey)==ERROR_SUCCESS,"close synthetic Steam handle");steamKey=nullptr;}
  require(RegOverridePredefKey(HKEY_CURRENT_USER,nullptr)==ERROR_SUCCESS,"restore process HKCU");overridden=false;
  require(RegCloseKey(registryRoot)==ERROR_SUCCESS,"close outer parent handle");registryRoot=nullptr;
  require(RegDeleteTreeA(HKEY_CURRENT_USER,registryName.c_str())==ERROR_SUCCESS,"delete only exclusively created outer registry branch");owned=false;
  HKEY check=nullptr;require(RegOpenKeyExA(HKEY_CURRENT_USER,registryName.c_str(),0,KEY_READ,&check)==ERROR_FILE_NOT_FOUND,"entire owned outer registry branch retired");
 }
 ~OuterStartupRegistryReferenceFixture(){
  if(steamKey)RegCloseKey(steamKey);
  bool restored=!overridden;if(overridden)restored=RegOverridePredefKey(HKEY_CURRENT_USER,nullptr)==ERROR_SUCCESS;
  if(registryRoot)RegCloseKey(registryRoot);
  if(owned&&restored&&registryName.rfind("Software\\SFM64DisposableOuter_",0)==0)RegDeleteTreeA(HKEY_CURRENT_USER,registryName.c_str());
 }
};
