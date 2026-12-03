#pragma once
// TEST ONLY query coverage over the existing original/native cache authority.
// No cache implementation,record seeding or additional filesystem ownership.
struct PathIdCrcSelectedGuard {
 std::vector<std::pair<const void*,std::vector<uint8_t>>> before;
 PathIdCrcSelectedGuard(){for(const auto& b:blocks)if(b.live){const auto* p=b.bytes.get()+32;before.push_back({p,std::vector<uint8_t>(p,p+b.size)});}}
 void check()const{require(before.size()==liveCount(),"CRC lookup preserves selected allocation count");for(const auto& b:before)require(live(b.first)&&std::memcmp(b.first,b.second.data(),b.second.size())==0,"CRC lookup preserves every selected live allocation byte");guards();}
};
inline std::vector<std::string> pathIdCrcQueryIds(const char* filename){
 std::ifstream input(filename,std::ios::binary);require(bool(input),"prepared query ID input");uint32_t count=0;input.read(reinterpret_cast<char*>(&count),4);require(input&&count==9,"nine independently prepared configured IDs");std::vector<std::string> ids;
 for(unsigned i=0;i<count;++i){uint32_t n=0;input.read(reinterpret_cast<char*>(&n),4);require(input&&n>0&&n<64,"bounded nonempty query ID");std::string id(n,'\0');input.read(id.data(),n);require(input&&id.find(char(0))==std::string::npos&&std::all_of(id.begin(),id.end(),[](unsigned char c){return c=='_'||(c>='A'&&c<='Z');}),"ordinary canonical ID fixture");ids.push_back(std::move(id));}
 require(input.peek()==std::char_traits<char>::eof()&&std::is_sorted(ids.begin(),ids.end())&&std::adjacent_find(ids.begin(),ids.end())==ids.end(),"complete sorted unique prepared query IDs");return ids;
}
inline void pathIdCrcQueryHeader(std::ostream& out,const std::vector<std::string>& ids){emit(out,uint32_t(mapWhitelistSteps.size()));emit(out,uint32_t(ids.size()));for(const auto& id:ids)text(out,id);emit(out,uint32_t(mapWhitelistQueries.size()));for(const auto* q:mapWhitelistQueries)text(out,q);}
template<class Query>void pathIdCrcQueryMatrix(std::ostream& out,unsigned step,const std::vector<std::string>& ids,Query& query){
 emit(out,uint32_t(step));for(const auto& id:ids)for(const auto* q:mapWhitelistQueries){PathIdCrcSelectedGuard memory;std::array<uint32_t,3> output{{0x11223344u,0x9e3779b9u,0xaabbccddu}};const auto found=query(id.c_str(),q,output[1]);require(output[0]==0x11223344u&&output[2]==0xaabbccddu&&(found||output[1]==0x9e3779b9u),"CRC output extent and miss sentinel");memory.check();emit(out,uint32_t(found));emit(out,output[1]);}require(bool(out),"complete path-ID query matrix state");
}
#ifndef _WIN64
struct MapWhitelistPathIdQueryReferenceFixture:MapWhitelistCompositionReferenceFixture {
 std::vector<std::string> queryIds;std::ofstream matrix;
 MapWhitelistPathIdQueryReferenceFixture(WholeOuterStartupReferenceFixture& o,const char* input):MapWhitelistCompositionReferenceFixture(o),queryIds(pathIdCrcQueryIds(input)){
  for(const auto& id:queryIds){std::array<char,4096> paths{};const auto count=reinterpret_cast<int(__thiscall*)(void*,const char*,bool,char*,int)>(methods(fs)[16])(fs,id.c_str(),false,paths.data(),int(paths.size()));require(count>0&&count<int(paths.size())&&paths[0],"each prepared query ID has actual configured search paths");}
 }
 void queryState(unsigned step){auto query=[&](const char* id,const char* name,uint32_t& result){require(methods(fs)[98]==fsBase+0x19d0,"genuine public cached-CRC adapter");return reinterpret_cast<bool(__thiscall*)(void*,const char*,const char*,uint32_t*)>(methods(fs)[98])(fs,id,name,&result);};pathIdCrcQueryMatrix(matrix,step,queryIds,query);}
 void runWithQueryIds(const char* wire);
};
#endif
