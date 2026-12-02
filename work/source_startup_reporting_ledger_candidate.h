#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// Owned reporting metadata,not a registry of callable shutdown functions.
// Each phase retains records until clear/destruction;close marks counts and
// ordering errors without deleting records. Native logging integration pending.
class SourceStartupReportingLedgerCandidate {
public:
 struct Record {std::string beginLabel,endLabel;int32_t outstanding=1;uint32_t ordinal=0;bool outOfOrder=false;};
private:
 std::array<std::vector<std::unique_ptr<Record>>,4> phases_;
 static bool equal(const std::string& a,const std::string& b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();++i){auto x=static_cast<unsigned char>(a[i]),y=static_cast<unsigned char>(b[i]);if(x>='A'&&x<='Z')x=static_cast<unsigned char>(x+32);if(y>='A'&&y<='Z')y=static_cast<unsigned char>(y+32);if(x!=y)return false;}return true;}
 static void label(const std::string& text){if(text.empty()||text.size()>255)throw std::runtime_error("startup reporting label extent");for(unsigned char c:text)if(c<32||c>126)throw std::runtime_error("startup reporting ASCII profile");}
public:
 Record& begin(std::string beginLabel,std::string endLabel,unsigned phase){if(phase>=phases_.size()||phases_[phase].size()>=4096)throw std::runtime_error("startup reporting phase/record extent");label(beginLabel);label(endLabel);auto record=std::make_unique<Record>();record->beginLabel=std::move(beginLabel);record->endLabel=std::move(endLabel);record->ordinal=uint32_t(phases_[phase].size());auto& result=*record;phases_[phase].insert(phases_[phase].begin(),std::move(record));return result;}
 // The bool is an owned-policy result,NOT an invented original ABI return.
 bool close(const std::string& endLabel,unsigned phase){if(phase>=phases_.size())throw std::runtime_error("startup reporting phase");label(endLabel);auto& list=phases_[phase];if(list.empty())return false;for(auto& p:list)if(p->outstanding!=0){if(!equal(p->endLabel,endLabel))p->outOfOrder=true;break;}for(auto& p:list)if(equal(p->endLabel,endLabel)){if(p->outstanding==INT32_MIN)throw std::runtime_error("startup reporting counter underflow");--p->outstanding;return true;}return false;}
 const auto& phases()const{return phases_;}
 void clear(){for(auto& phase:phases_)std::vector<std::unique_ptr<Record>>{}.swap(phase);}
};
