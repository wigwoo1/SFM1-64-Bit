#pragma once
#include <filesystem>
#include <stdexcept>
#include <string>

// Owned process-path branch only. The installed engine's genuine zero mode
// selects this branch. Alternate VProject-mode provenance is not established.
inline std::string sourceSearchBaseFromProcessPathCandidate(const std::string& executable){
 if(executable.empty()||executable.size()>220)throw std::runtime_error("bounded process executable path required");for(unsigned char c:executable)if(c<32||c>126)throw std::runtime_error("ASCII process executable path required");
 auto file=std::filesystem::path(executable);if(!file.is_absolute()||file.filename().empty())throw std::runtime_error("absolute process executable path required");for(const auto& part:file)if(part=="."||part=="..")throw std::runtime_error("canonical process path required");
 auto directory=file.parent_path().make_preferred().string();auto lower=directory;for(char& c:lower)if(c>='A'&&c<='Z')c=char(c+32);
 if(lower.size()>=4&&lower.substr(lower.size()-4)=="\\bin")return directory;
 return directory+"\\bin";
}

// Registry service returns an RAII key and optional successful strings. It must
// use the real API's bounded63byte query contract for this admitted profile.
// This policy never stores token values or substitutes an OS registry result.
template<class Registry>bool sourceSearchLowViolenceCandidate(bool commandLineLowViolence,Registry& registry){
 if(commandLineLowViolence)return true;auto key=registry.openSettings();if(!key)return false;
 auto second=key->readToken("User Token 2");if(second&&!second->empty())return true;
 auto third=key->readToken("User Token 3");return third&&!third->empty();
}
