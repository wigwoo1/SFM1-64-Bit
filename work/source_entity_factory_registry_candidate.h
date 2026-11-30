#pragma once
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>
#include "source_classname_pool_candidate.h"

// Logical registry: owns copied nonempty ASCII names, BORROWS factories.
// Independent standard containers, not the original16-bit tree/ABI. Duplicate
// registration, non-ASCII, allocation failure and restart are outside this gate.
template<class Factory,class Host>
class SourceEntityFactoryRegistryCandidate {
public:
    struct Entry {const char* name;Factory* factory;};
private:
    SourceClassnamePoolCandidate<Host> names;
    std::vector<Entry> values;
    static unsigned fold(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
    static void validate(const char* name){
        if(name)for(auto* p=reinterpret_cast<const unsigned char*>(name);*p;++p)
            if(*p>=128)throw std::invalid_argument("ASCII factory name required");
    }
    static bool equal(const char* a,const char* b){
        while(*a&&*b){if(fold(static_cast<unsigned char>(*a++))!=fold(static_cast<unsigned char>(*b++)))return false;}
        return *a==*b;
    }
public:
    explicit SourceEntityFactoryRegistryCandidate(Host& host):names(host){}
    SourceEntityFactoryRegistryCandidate(const SourceEntityFactoryRegistryCandidate&)=delete;
    SourceEntityFactoryRegistryCandidate& operator=(const SourceEntityFactoryRegistryCandidate&)=delete;
    Factory* find(const char* name)const{
        validate(name);if(!name)return nullptr;
        for(const auto& e:values)if(equal(e.name,name))return e.factory;
        return nullptr;
    }
    void install(Factory& factory,const char* name){
        validate(name);
        if(!name||!*name||find(name))throw std::invalid_argument("unique nonempty factory name required");
        values.push_back({names.intern(name),&factory});
    }
    template<class Missing>
    auto create(const char* name,Missing missing)->decltype(std::declval<Factory&>().create(name)){
        auto* factory=find(name);
        if(!factory){missing(name);return nullptr;}
        return factory->create(name); // Pass original query spelling, not registry spelling.
    }
    const std::vector<Entry>& entries()const{return values;}
    void clear(){values.clear();names.clear();}
};
