#include "source_config_execution_candidate.h"
#include <filesystem>
#include <fstream>
#include <iostream>
template<class T>void put(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
void text(std::ostream& out,const std::string& s){put(out,uint32_t(s.size()));out.write(s.data(),s.size());}
int main(int argc,char** argv){try{
 if(sizeof(void*)!=8||argc!=5||std::string(argv[1])!="-"||std::string(argv[2])!="-")throw std::runtime_error("native64 without original runtime required");
 const auto root=std::filesystem::canonical(argv[3]);if(root.generic_string().rfind("D:/SFM64-development-tests/",0)!=0)throw std::runtime_error("dedicated disposable root");
 auto owner=std::make_unique<SourceConfigExecutionCandidate>();auto observer=std::make_unique<SourceConfigExecutionCandidate::Command>();auto exec=std::make_unique<SourceConfigExecutionCandidate::Command>();auto& e=*owner;
 if(uintptr_t(owner.get())<=UINT32_MAX||uintptr_t(observer.get())<=UINT32_MAX||uintptr_t(exec.get())<=UINT32_MAX)throw std::runtime_error("fullwidth native owners");
 std::vector<std::vector<std::string>> history;std::vector<std::string> opened;
 e.readFile=[&](const std::string& name,std::string& bytes){opened.push_back(name);std::ifstream in(root/name,std::ios::binary);if(!in)return false;bytes.assign(std::istreambuf_iterator<char>(in),{});return !in.bad();};
 const auto module=e.core.registry.allocateModule();observer->name="owned_observe";observer->owner=module;observer->callback=[&](const auto& args){history.push_back(args);};exec->name="exec";exec->owner=module;exec->callback=[&](const auto& args){e.executeConfig(args);};e.core.registry.add(*exec);e.core.registry.add(*observer);
 e.enqueue("exec owned;OWNED_OBSERVE tail\n");e.enqueue("owned_observe delayed\n",2);
 std::ofstream out(argv[4],std::ios::binary);if(!out)throw std::runtime_error("wire opens");
 for(unsigned pass=0;pass<3;++pass){e.execute();if(e.core.processing||e.inConfig||e.core.tick!=int32_t(pass+1))throw std::runtime_error("processing/tick state");
  for(unsigned i=0;i<5;++i){put(out,uint32_t(e.core.tick));put(out,uint32_t(i==4?e.core.pending():0));}
  put(out,uint32_t(history.size()));for(const auto& row:history){put(out,uint32_t(row.size()));for(const auto& arg:row)text(out,arg);}
  put(out,uint32_t(e.recordingHookTexts.size()));for(const auto& s:e.recordingHookTexts)text(out,s);put(out,uint32_t(e.fileReads));
 }
 if(history.size()!=4||e.core.pending()||!e.core.queue.records.empty()||e.core.queue.textBytes||opened!=std::vector<std::string>{"cfg/owned.cfg"})throw std::runtime_error("file/queue retirement");
 e.core.registry.unregisterModule(module);if(exec->registered||observer->registered||e.core.registry.head)throw std::runtime_error("command retirement");
 out.close();if(!out)throw std::runtime_error("wire closed");std::cout<<"{\"passed\":true,\"executor_calls\":3,\"commands_dispatched\":4,\"recorder_calls\":5,\"config_opens\":1}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
