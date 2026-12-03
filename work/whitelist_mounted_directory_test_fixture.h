#pragma once
// TEST ONLY owned ordinary-directory mount plan for checksum/enumeration probes.
// Not the application's complete filesystem. Prepared ASCII roots,stable files,
// no VPK/reparse/concurrent modification or generic duplicate precedence claim.
#include <filesystem>
struct WhitelistMountedDirectoryTestContext {
 struct Entry {std::string name;bool directory;std::filesystem::path physical;};
 std::filesystem::path root;std::map<std::string,std::vector<std::filesystem::path>> paths;
 std::vector<std::string> pathIds()const{std::vector<std::string> result;for(const auto& row:paths)if(!row.second.empty())result.push_back(row.first);return result;}
 std::vector<Entry> find(const std::string& pattern,const std::string& id)const{
  std::vector<Entry> result;std::vector<std::string> seen;
  for(const auto& path:paths.at(id)){WIN32_FIND_DATAW found{};const auto full=(path/std::filesystem::path(pattern)).wstring();auto handle=FindFirstFileW(full.c_str(),&found);if(handle==INVALID_HANDLE_VALUE){require(GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND,"admitted missing find path");continue;}
   do{auto name=std::filesystem::path(found.cFileName).string();require(std::all_of(name.begin(),name.end(),[](unsigned char c){return c<128;}),"ASCII directory fixture");auto key=name;for(auto& c:key)if(c>='A'&&c<='Z')c=char(c+32);if(std::find(seen.begin(),seen.end(),key)!=seen.end())continue;seen.push_back(key);auto parent=std::filesystem::path(pattern).parent_path();result.push_back({name,(found.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0,path/parent/name});}while(FindNextFileW(handle,&found));const auto last=GetLastError();require(FindClose(handle)&&last==ERROR_NO_MORE_FILES,"complete real directory find lifetime");
  }return result;
 }
 bool read(const std::string& name,const char* id,std::string& bytes){require(!id||std::string(id)=="game","prepared relative file reader profile");std::ifstream in(root/std::filesystem::path(name),std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});require(!in.bad(),"complete owned rule-file read");return !bytes.empty();}
};
