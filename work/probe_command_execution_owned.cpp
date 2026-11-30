#include "source_command_execution_candidate.h"
#include <fstream>
#include <iostream>
template<class T>void put(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
int main(int argc,char** argv){try{
 if(sizeof(void*)!=8||argc!=4||std::string(argv[1])!="-"||std::string(argv[2])!="-")throw std::runtime_error("native64/no original runtime required");
 auto owner=std::make_unique<SourceCommandExecutionCandidate>();auto command=std::make_unique<SourceCommandExecutionCandidate::Command>();auto& e=*owner;
 if(uintptr_t(owner.get())<=UINT32_MAX||uintptr_t(command.get())<=UINT32_MAX)throw std::runtime_error("native owner pointers above4GiB");
 std::vector<std::vector<std::string>> history;
 command->name="owned_observe";command->owner=e.registry.allocateModule();command->flags=0x20000;command->callback=[&](const auto& args){history.push_back(args);};e.registry.add(*command);
 e.enqueue("owned_observe alpha \"two words\";OWNED_OBSERVE tail\n");e.enqueue("owned_observe delayed\n",2);
 std::ofstream out(argv[3],std::ios::binary);
 for(unsigned pass=0;pass<3;++pass){e.execute();if(e.processing||e.tick!=int32_t(pass+1))throw std::runtime_error("tick/processing state");
  for(unsigned i=0;i<5;++i){put(out,uint32_t(e.tick));put(out,uint32_t(i==4?e.pending():0));}
  put(out,uint32_t(history.size()));for(const auto& row:history){put(out,uint32_t(row.size()));for(const auto& arg:row){put(out,uint32_t(arg.size()));out.write(arg.data(),arg.size());}}
 }
 if(history.size()!=3||e.pending()||!e.queue.records.empty()||e.queue.textBytes)throw std::runtime_error("queue retirement");e.registry.unregisterModule(command->owner);if(e.registry.find(command->name)||command->registered)throw std::runtime_error("module retirement");
 out.close();if(!out)throw std::runtime_error("output");std::cout<<"{\"passed\":true,\"executor_calls\":3,\"commands_dispatched\":3}\n";
 }catch(const std::exception& x){std::cerr<<x.what()<<'\n';return 1;}}
