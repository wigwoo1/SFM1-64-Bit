#pragma once
#include "source_voice_keyvalues_file_candidate.h"
std::ostringstream voiceFileEvidence(std::ios::binary),voiceParserStates(std::ios::binary);
std::string voiceFixtureRoot;
const std::array<const char*,8> voiceFilenames{"voice-fixtures/missing.kv","voice-fixtures/empty.kv","voice-fixtures/zero.kv","voice-fixtures/bare.kv","voice-fixtures/quoted.kv","voice-fixtures/long.kv","voice-fixtures/peers.kv","voice-fixtures/nul.kv"};
#ifndef _WIN64
extern void* fsObject;
std::array<uint32_t,4> voiceEntries{};
void observeVoiceFile(unsigned slot,CONTEXT& c){require(slot<voiceEntries.size(),"voice observation slot");++voiceEntries[slot];c.EFlags|=0x10000;}
uintptr_t voiceLastFilename=0;
std::array<uint8_t,0x910> serverQuote(RelocatedPrivateServerTestFixture& s){std::array<uint8_t,0x910>a{};wr<uint32_t>(a.data(),0,uint32_t(uintptr_t(s.at(0x1052953c))));a[4]=a[0x18]=0x7f;wr<uint32_t>(a.data(),8,uint32_t(uintptr_t(s.at(0x104b3900))));wr<uint32_t>(a.data(),12,1);wr<uint32_t>(a.data(),16,1);wr<uint32_t>(a.data(),0x514,uint32_t(uintptr_t(s.at(0x1043f620))));return a;}
void writeServerParserState(RelocatedPrivateServerTestFixture&s,unsigned index){emit(voiceParserStates,index);voiceParserStates.write(static_cast<const char*>(s.at(0x106f2250)),32768);emit(voiceParserStates,rd<uint32_t>(s.at(0x105f71e8),0));for(unsigned j=0;j<64;++j){auto value=rd<uint32_t>(s.at(0x105f70e0),j*4);emit(voiceParserStates,uint32_t(value==UINT32_MAX?0:value==0?1:2));if(value&&value!=UINT32_MAX){auto* n=csName(&kvProxy,nullptr,value);require(n,"actual diagnostic symbol");text(voiceParserStates,n);}}emit(voiceParserStates,rd<uint32_t>(timeCRT->thread,8));}
void applyVoiceFileFinal(std::vector<uint8_t>& expected,RelocatedPrivateServerTestFixture&s){
 wr<uint32_t>(expected.data(),0x43c298,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(expected.data(),0x635cb0,uint32_t(uintptr_t(fsObject)));auto quote=serverQuote(s);std::memcpy(expected.data()+0x702ea0,quote.data(),quote.size());
 std::memcpy(expected.data()+0x6f2250,s.at(0x106f2250),32768);std::memcpy(expected.data()+0x5f70e0,s.at(0x105f70e0),256);wr<uint32_t>(expected.data(),0x5f71e0,uint32_t(uintptr_t(s.at(0x1043f620))));wr<uint32_t>(expected.data(),0x5f71e8,0u);wr<uint32_t>(expected.data(),0x5f70c8,uint32_t(voiceLastFilename));
}
void exerciseVoiceFiles(RelocatedPrivateServerTestFixture&s){
 voiceLastFilename=uintptr_t(s.at(0x10446c38));require(rd<uint32_t>(s.at(0x105f70c8),0)==voiceLastFilename,"original initial diagnostic filename");
 timeCRT->bind(0x1043c298,uint32_t(uintptr_t(&keyValuesSystem)));wr<uint32_t>(s.at(0x10635cb0),0,uint32_t(uintptr_t(fsObject)));
 reinterpret_cast<void(__cdecl*)()>(s.at(0x10430210))();auto quote=serverQuote(s);require(std::memcmp(s.at(0x10702ea0),quote.data(),quote.size())==0,"genuine complete no-escape converter initialization");
 PrivateX86BoundaryObserverFixture voiceObserver{{uint32_t(uintptr_t(s.at(0x103854f0))),uint32_t(uintptr_t(s.at(0x103857f0))),uint32_t(uintptr_t(s.at(0x10384ec0))),uint32_t(uintptr_t(s.at(0x103842c0)))},observeVoiceFile};voiceObserver.configure(true);
 for(unsigned i=0;i<voiceFilenames.size();++i){auto before=liveCount();auto* root=reinterpret_cast<void*(__cdecl*)(uint32_t)>(s.at(0x103831d0))(36);require(root&&live(root),"actual retained server node allocation");require(reinterpret_cast<void*(__thiscall*)(void*,const char*)>(s.at(0x103831f0))(root,"VoiceCommands")==root,"actual whole server node constructor");auto loaded=reinterpret_cast<bool(__thiscall*)(void*,void*,const char*,const char*,void*)>(s.at(0x103854f0))(root,static_cast<uint8_t*>(fsObject)+4,voiceFilenames[i],"GAME",nullptr);
  emit(voiceFileEvidence,i);emit(voiceFileEvidence,uint32_t(loaded));std::vector<SourceMaterialPatchNodeCandidate> roots;std::vector<const void*> allocations;for(auto p=root;p;p=peer(p))roots.push_back(extract(p,allocations));emit(voiceFileEvidence,uint32_t(roots.size()));for(const auto& n:roots)writeNode(voiceFileEvidence,n);require(liveCount()==before+allocations.size(),"only reachable server nodes/payloads retained after file parse");reinterpret_cast<void(__thiscall*)(void*)>(s.at(0x103842c0))(root);require(liveCount()==before,"whole server deleteThis returns all owned tree allocations");for(auto p:allocations)require(!live(p),"every server node/string retired");guards();timeCRT->checkThread();require(rd<uint32_t>(s.at(0x106fa260),0)==0&&rd<uint32_t>(s.at(0x106fa264),0)==0,"actual parser unlocked");if(i)voiceLastFilename=uintptr_t(voiceFilenames[i]);require(rd<uint32_t>(s.at(0x105f70c8),0)==voiceLastFilename,"actual file diagnostic name lifetime");writeServerParserState(s,i);
 }
 voiceObserver.configure(false);require(voiceEntries[0]==8&&voiceEntries[1]==6&&voiceEntries[2]>0&&voiceEntries[3]==8,"actual whole file/parser/block/delete entries");s.verify();
}
#else
void exerciseVoiceFiles(){struct VoiceFiles{bool read(const std::string& path,std::string& bytes){std::ifstream f(std::filesystem::path(voiceFixtureRoot)/path,std::ios::binary);if(!f)return false;bytes.assign(std::istreambuf_iterator<char>(f),{});return !f.bad();}} files;for(unsigned i=0;i<voiceFilenames.size();++i){SourceVoiceKeyValuesFileCandidate state;state.load(files,voiceFilenames[i]);emit(voiceFileEvidence,i);emit(voiceFileEvidence,uint32_t(state.loaded));emit(voiceFileEvidence,uint32_t(state.document.roots.size()));for(const auto& n:state.document.roots)writeNode(voiceFileEvidence,n);}}
#endif
