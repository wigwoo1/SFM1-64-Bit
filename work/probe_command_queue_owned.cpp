#include "source_command_queue_candidate.h"
#include <fstream>
#include <iostream>
template<class T>void put(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof(v));}
int main(int argc,char** argv){try{
 if(sizeof(void*)!=8||argc!=4||std::string(argv[1])!="-"||std::string(argv[2])!="-")throw std::runtime_error("native64/no original inputs required");
 auto owner=std::make_unique<SourceCommandQueueCandidate>();auto& q=*owner;
 if(uintptr_t(owner.get())<=UINT32_MAX)throw std::runtime_error("native owner above4GiB");
 std::ofstream out(argv[3],std::ios::binary);unsigned checks=0;
 auto snapshot=[&](){put(out,uint32_t(q.records.size()));put(out,uint32_t(q.capacity()));put(out,uint32_t(q.textBytes));for(const auto& r:q.records){if(uintptr_t(r.get())<=UINT32_MAX)throw std::runtime_error("native command owner above4GiB");put(out,r->tick);put(out,uint32_t(r->text.size()));out.write(r->text.data(),r->text.size());}for(auto i:q.order())put(out,uint32_t(i));++checks;};
 auto add=[&](const std::string& s,int32_t delay=0){auto original=s;q.enqueue(s,delay,delay==0);if(s!=original)throw std::runtime_error("borrowed input unchanged");snapshot();};
 snapshot();add("exec authored_queue_probe.cfg\n");add("alpha; beta\n");add("say \"a;b\";next // ignored\n");add("\n;\n");
 for(unsigned i=0;i<30;++i)add("owned"+std::to_string(i)+"\n");
 add("wait;afterwait\n");add("later\n",5);add("earlier\n",-2);add("");add("unterminated");add(std::string(511,'q')+"\n");
 if(checks!=41||q.records.size()!=39||q.diagnostics!=3||q.warnings!=1)throw std::runtime_error("expected lifecycle domain");
 q.clear();if(!q.records.empty()||q.textBytes)throw std::runtime_error("owned retirement");out.close();if(!out)throw std::runtime_error("output");
 std::cout<<"{\"passed\":true,\"snapshots\":41,\"commands\":39}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
