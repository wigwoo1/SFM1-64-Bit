#pragma once
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

// Stored-path profile only. No DbgHelp initialization, symbol lookup, network
// search, or successful backend callback is supplied by this component.
class SourceSymbolSearchPathOwnerCandidate {
 mutable std::recursive_mutex mutex_;
 std::unique_ptr<char[]> path_;
 bool refreshPending_=false;
public:
 struct Snapshot {std::optional<std::string> path;bool refreshPending;};
 SourceSymbolSearchPathOwnerCandidate()=default;
 SourceSymbolSearchPathOwnerCandidate(const SourceSymbolSearchPathOwnerCandidate&)=delete;
 SourceSymbolSearchPathOwnerCandidate& operator=(const SourceSymbolSearchPathOwnerCandidate&)=delete;
 void set(const char* path){
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  if(!path){path_.reset();return;}
  const auto length=std::strlen(path)+1;
  auto copy=std::make_unique<char[]>(length);
  std::memcpy(copy.get(),path,length);
  path_=std::move(copy);refreshPending_=true;
 }
 Snapshot snapshot()const{
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  return {path_?std::optional<std::string>(path_.get()):std::nullopt,refreshPending_};
 }
};
