#pragma once
#include <cstdint>
#include <cstring>

struct SourceEntityDecimalIntCandidate { int32_t value=0;bool rangeError=false; };
// Decimal prefix in the reference's single-byte C locale. No hexadecimal,
// textual booleans or modern extended whitespace grammar. Range errors are
// reported to the host; a successful conversion does not clear prior errors.
inline SourceEntityDecimalIntCandidate sourceEntityDecimalIntCandidate(const char* text) {
    const auto* p=reinterpret_cast<const unsigned char*>(text);
    while(*p==' '||(*p>=9&&*p<=13))++p;
    const bool negative=*p=='-';if(*p=='-'||*p=='+')++p;
    uint32_t magnitude=0;bool range=false;
    const uint32_t limit=negative?0x80000000u:0x7fffffffu;
    for(;*p>='0'&&*p<='9';++p){
        const uint32_t digit=*p-'0';
        if(magnitude>limit/10||(magnitude==limit/10&&digit>limit%10))range=true;
        else if(!range)magnitude=magnitude*10+digit;
    }
    if(range)return {negative?INT32_MIN:INT32_MAX,true};
    if(negative&&magnitude==0x80000000u)return {INT32_MIN,false};
    return {negative?-int32_t(magnitude):int32_t(magnitude),false};
}
inline bool sourceEntityKeyEqualCandidate(const char* a,const char* b){
    for(;;++a,++b){unsigned x=static_cast<unsigned char>(*a),y=static_cast<unsigned char>(*b);
        if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;
        if(x!=y)return false;if(!x)return true;}
}
// ONLY CTFTeamSpawn's two startup fields, plus its ignored-bounds override.
// Non-null, writable, NUL-terminated key and non-null value are caller contracts.
// Other fields go to the host's base-key handler; this is not a complete parser,
// constructor, ownership provider or player-team implementation.
template<class Host>
bool sourceTeamSpawnKeyValueCandidate(Host& host,char* key,const char* value){
    if(sourceEntityKeyEqualCandidate(key,"mins")||sourceEntityKeyEqualCandidate(key,"maxs")){
        host.warnIgnoredBounds();return true;
    }
    if(char* suffix=std::strchr(key,'#'))*suffix=0;
    const bool team=sourceEntityKeyEqualCandidate(key,"TeamNum");
    if(!team&&!sourceEntityKeyEqualCandidate(key,"StartDisabled"))return host.otherBaseKeyValue(key,value);
    const auto parsed=sourceEntityDecimalIntCandidate(value);
    if(parsed.rangeError)host.integerRangeError();
    if(team)host.setInitialTeam(parsed.value);else host.setDisabled(parsed.value!=0);
    return true;
}
