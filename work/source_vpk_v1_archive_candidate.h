#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Owned immutable version1 inline VPK snapshot. No Valve ABI, provider DLL,
// extraction, writing or implicit external archive/file access. Checked ASCII
// profile only; external chunks/version2 need explicit support before use.
class SourceVpkV1ArchiveCandidate {
 struct Entry {std::string path;size_t preload;uint16_t preloadBytes;size_t data;uint32_t dataBytes;};
 std::vector<uint8_t> bytes_;std::vector<Entry> entries_;
 static std::string folded(std::string s){for(char& c:s){if(c=='\\')c='/';if(c>='A'&&c<='Z')c=char(c+32);}return s;}
 static void ordinary(const std::string& s,bool directory){
  if(s.empty()||s.size()>240)throw std::runtime_error("bounded VPK path required");size_t start=0;
  for(size_t i=0;i<=s.size();++i){if(i==s.size()||s[i]=='/'){auto part=s.substr(start,i-start);if(part.empty()||part=="."||part=="..")throw std::runtime_error("ordinary relative VPK path required");start=i+1;if(!directory&&i<s.size())throw std::runtime_error("single VPK name required");}else{auto c=uint8_t(s[i]);if(c<32||c>126||c=='\\'||c==':'||c=='"')throw std::runtime_error("ordinary ASCII VPK path required");}}
 }
public:
 explicit SourceVpkV1ArchiveCandidate(std::vector<uint8_t> bytes):bytes_(std::move(bytes)){
  if(bytes_.size()<13||bytes_.size()>(16u<<20))throw std::runtime_error("bounded VPK extent required");
  auto word=[&](size_t at,unsigned width){if(at>bytes_.size()||width>bytes_.size()-at)throw std::runtime_error("truncated VPK field");uint32_t v=0;for(unsigned i=0;i<width;++i)v|=uint32_t(bytes_[at+i])<<(8*i);return v;};
  if(word(0,4)!=0x55aa1234||word(4,4)!=1)throw std::runtime_error("only explicit VPK version1 supported");
  const size_t treeSize=word(8,4);if(!treeSize||treeSize>bytes_.size()-12)throw std::runtime_error("VPK tree extent");const size_t end=12+treeSize;size_t at=12;
  auto token=[&](){std::string result;while(at<end&&bytes_[at]){if(result.size()>=240)throw std::runtime_error("VPK token extent");result+=char(bytes_[at++]);}if(at==end)throw std::runtime_error("unterminated VPK token");++at;return result;};
  for(;;){auto extension=token();if(extension.empty())break;if(extension!=" ")ordinary(extension,false);
   for(;;){auto directory=token();if(directory.empty())break;if(directory!=" ")ordinary(directory,true);
    for(;;){auto base=token();if(base.empty())break;ordinary(base,false);if(end-at<18)throw std::runtime_error("truncated VPK entry");
     const auto preload=uint16_t(word(at+4,2)),archive=uint16_t(word(at+6,2));const auto offset=word(at+8,4),length=word(at+12,4);if(word(at+16,2)!=0xffff||archive!=0x7fff)throw std::runtime_error("VPK entry terminator or external chunk unsupported");at+=18;
     if(preload>end-at||offset>bytes_.size()-end||length>bytes_.size()-end-offset)throw std::runtime_error("VPK payload extent");
     auto path=folded((directory==" "?"":directory+"/")+base+(extension==" "?"":"."+extension));ordinary(path,true);
     if(entries_.size()>=65536||std::any_of(entries_.begin(),entries_.end(),[&](const auto& e){return e.path==path;}))throw std::runtime_error("VPK duplicate path or entry extent");
     entries_.push_back({std::move(path),at,preload,end+offset,length});at+=preload;
    }
   }
  }
  if(at!=end)throw std::runtime_error("VPK trailing tree bytes unsupported");
 }
 size_t entryCount()const{return entries_.size();}
 std::optional<std::string> read(std::string path)const{
  path=folded(std::move(path));ordinary(path,true);
  for(const auto& e:entries_)if(e.path==path){std::string value;value.reserve(size_t(e.preloadBytes)+e.dataBytes);value.append(reinterpret_cast<const char*>(bytes_.data()+e.preload),e.preloadBytes);value.append(reinterpret_cast<const char*>(bytes_.data()+e.data),e.dataBytes);return value;}
  return std::nullopt;
 }
};

// Actual archive owners and lookup,not a callback that merely reports mount
// success. Physical path identity/canonicalization and read-only file loading
// belong to the surrounding filesystem service. No editor integration yet.
class SourceVpkV1MountsCandidate {
 struct Mount {std::string identity;SourceVpkV1ArchiveCandidate archive;};std::vector<Mount> mounts_;
 static std::string identityPath(std::string value,bool lower){
  if(value.size()<4||value.size()>=260||value[1]!=':'||(value[2]!='/'&&value[2]!='\\')||!((value[0]>='A'&&value[0]<='Z')||(value[0]>='a'&&value[0]<='z')))throw std::runtime_error("explicit bounded Windows archive path required");
  size_t start=3;for(size_t i=0;i<value.size();++i){auto& c=value[i];if(uint8_t(c)<32||uint8_t(c)>126||c=='"')throw std::runtime_error("ASCII archive identity required");if(c=='/')c='\\';if(lower&&c>='A'&&c<='Z')c=char(c+32);if(i>=3&&c=='\\'){const auto part=value.substr(start,i-start);if(part.empty()||part=="."||part=="..")throw std::runtime_error("canonical archive path required");start=i+1;}}const auto last=value.substr(start);if(last.empty()||last=="."||last=="..")throw std::runtime_error("archive filename required");return value;
 }
public:
 void add(std::string identity,std::vector<uint8_t> bytes,int position){
  if(identity.empty()||(position!=0&&position!=1))throw std::invalid_argument("explicit archive identity and position required");
  identity=identityPath(std::move(identity),false);
  // Installed AddVPKFile compares the case-preserving prepared input against
  // lowercased stored names. Preserve the demonstrated duplicate quirk.
  if(std::any_of(mounts_.begin(),mounts_.end(),[&](const auto& m){return m.identity==identity;}))return;
  SourceVpkV1ArchiveCandidate archive(std::move(bytes));if(!archive.entryCount())return;
  Mount next{identityPath(std::move(identity),true),std::move(archive)};if(position==1)mounts_.push_back(std::move(next));else mounts_.insert(mounts_.begin(),std::move(next));
 }
 void remove(const std::string& identity){const auto prepared=identityPath(identity,true);auto found=std::find_if(mounts_.begin(),mounts_.end(),[&](const auto& m){return m.identity==prepared;});if(found!=mounts_.end())mounts_.erase(found);}
 std::vector<std::string> names()const{std::vector<std::string> result;for(const auto& m:mounts_)result.push_back(m.identity);return result;}
 std::optional<std::string> read(const std::string& path)const{for(const auto& m:mounts_)if(auto value=m.archive.read(path))return value;return std::nullopt;}
};
