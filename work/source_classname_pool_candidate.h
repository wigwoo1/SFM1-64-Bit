#pragma once
#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <utility>

// Owns stable NUL-terminated copies, with the global classname pool's ASCII
// case-insensitive identity and first-spelling retention. The host must outlive
// the pool, supply writable storage or throw, and release without throwing.
// Returned pointers live until clear/destruction. This is not the original
//16bit tree ABI or a complete engine/game-system lifetime implementation.
template<class Host>
class SourceClassnamePoolCandidate {
    Host& host;
    std::map<std::string,char*> values;
    static std::string key(const char* text){
        std::string result(text);for(char& c:result)if(c>='A'&&c<='Z')c=char(c+32);return result;
    }
public:
    explicit SourceClassnamePoolCandidate(Host& owner):host(owner){}
    SourceClassnamePoolCandidate(const SourceClassnamePoolCandidate&)=delete;
    SourceClassnamePoolCandidate& operator=(const SourceClassnamePoolCandidate&)=delete;
    SourceClassnamePoolCandidate(SourceClassnamePoolCandidate&&)=delete;
    SourceClassnamePoolCandidate& operator=(SourceClassnamePoolCandidate&&)=delete;
    ~SourceClassnamePoolCandidate(){clear();}
    const char* intern(const char* text){
        // Corresponds to10155830 wrapper, not direct raw-pool empty insertion.
        if(!text||!*text)return nullptr;
        auto normalized=key(text);const auto found=values.find(normalized);
        if(found!=values.end())return found->second;
        const size_t bytes=std::strlen(text)+1;
        char* copy=host.allocateString(bytes);std::memcpy(copy,text,bytes);
        try{values.emplace(std::move(normalized),copy);}catch(...){host.releaseString(copy);throw;}
        return copy;
    }
    void clear(){for(const auto& item:values)host.releaseString(item.second);values.clear();}
    size_t size()const{return values.size();}
};
