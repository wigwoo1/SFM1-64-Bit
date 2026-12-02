#pragma once
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
// Owned immutable ASCII process-environment snapshot. Lookup borrows a view
// into this owner,not the live OS block or a legacy CRT table. Process updates
// after capture do not rewrite it. Unicode/code-page conversion is unverified.
class SourceProcessEnvironmentSnapshotCandidate {
 std::vector<std::string> entries;
 static unsigned char lower(unsigned char c){return c>='A'&&c<='Z'?static_cast<unsigned char>(c+32):c;}
public:
 explicit SourceProcessEnvironmentSnapshotCandidate(std::vector<std::string> source){
  if(source.size()>4096)throw std::runtime_error("environment entry extent");
  for(auto& entry:source){if(entry.empty()||entry.front()=='=')continue;if(entry.size()>32766||entry.find('=')==std::string::npos)throw std::runtime_error("environment entry grammar/extent");for(unsigned char c:entry)if(c<32||c>126)throw std::runtime_error("environment ASCII profile");entries.push_back(std::move(entry));}
 }
 std::optional<std::string_view> find(std::string_view key)const{
  if(key.size()>32766||key.find('\0')!=std::string_view::npos)throw std::runtime_error("environment query extent/NUL");
  for(const auto& entry:entries){if(entry.size()<=key.size()||entry[key.size()]!='=')continue;bool match=true;for(size_t i=0;i<key.size();++i)if(lower(static_cast<unsigned char>(entry[i]))!=lower(static_cast<unsigned char>(key[i]))){match=false;break;}if(match)return std::string_view(entry).substr(key.size()+1);}
  return std::nullopt;
 }
 size_t size()const{return entries.size();}
};
