// Exploratory queue admission only; never invokes command execution.
#define main acceptedLifecycleMain
#include "probe_engine_command_buffer_lifecycle.cpp"
#undef main
int main(int argc,char** argv){try{
 require(argc==2,"read-only engine image");SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 AddVectoredExceptionHandler(1,detailFault);AddVectoredExceptionHandler(0,diagnostic);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();EngineCRTReferenceFixture runtime(image);
 {PrivateX86BoundaryObserverFixture observer{{0x102de494,0,0,0},captureCleanup};observer.configure(true);reinterpret_cast<void(__cdecl*)()>(0x1030c900)();observer.configure(false);}
 reinterpret_cast<void(__cdecl*)()>(0x1030c930)();
 auto* object=reinterpret_cast<void*>(0x10402a1c);auto* vt=*reinterpret_cast<uintptr_t**>(object);
 require(vt[0x94/4]==0x1012a980,"actual VEngineServer enqueue target");

 const std::vector<uint8_t> initial(image.base,image.base+image.size);
 std::vector<std::string> expectedCommands;std::vector<int32_t> expectedTimes;std::vector<uint8_t> predictedLatest;
 unsigned checks=0;
 auto check=[&](){
  auto predicted=initial;const unsigned n=unsigned(expectedCommands.size());
  const size_t off=0x6297b0u+4u*0x2554u;auto* buffer=image.base+off;
  std::vector<uint32_t> slabs;auto slab=rd<uint32_t>(buffer,0x2008);
  while(slab){require(slabs.size()<3,"bounded slab chain");slabs.push_back(slab);slab=rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(slab)),0);}
  require(slabs.size()==std::max(1u,(n+31)/32),"independent slab count");
  auto node=[&](unsigned i){return slabs[i/32]+8+(i%32)*20;};
  std::vector<unsigned> order;for(unsigned i=0;i<n;++i)order.push_back(i);
  std::stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return expectedTimes[a]<expectedTimes[b];});
  std::vector<uint32_t> previous(n),next(n);for(unsigned k=0;k<n;++k){previous[order[k]]=k?node(order[k-1]):0;next[order[k]]=k+1<n?node(order[k+1]):0;}
  uint32_t textSize=0;
  for(const auto& command:expectedCommands){std::memcpy(predicted.data()+off+textSize,command.c_str(),command.size()+1);textSize+=uint32_t(command.size()+1);}
  for(const auto& f:std::vector<std::pair<size_t,uint32_t>>{{0x2004,textSize},{0x200c,unsigned(slabs.size())*32},{0x2014,n?node(order.front()):0},{0x2018,n?node(order.back()):0},{0x2020,n},{0x2024,n},{0x2028,n?slabs[(n-1)/32]:0},{0x202c,n?(n-1)%32:UINT32_MAX}})wr<uint32_t>(predicted.data(),off+f.first,f.second);
  predictedLatest=predicted;require(std::memcmp(image.base,predicted.data(),image.size)==0,"whole queue image matches independently predicted text/control fields");
  uint32_t start=0;
  for(unsigned b=0;b<slabs.size();++b){
   std::array<uint8_t,648> bytes;bytes.fill(0xa5);wr<uint32_t>(bytes.data(),0,b+1<slabs.size()?slabs[b+1]:0);wr<uint32_t>(bytes.data(),4,32);
   for(unsigned j=0;j<32&&b*32+j<n;++j){unsigned i=b*32+j;size_t at=8+j*20;
    for(const auto& f:std::array<std::pair<size_t,uint32_t>,5>{{{0,uint32_t(expectedTimes[i])},{4,start},{8,uint32_t(expectedCommands[i].size()+1)},{12,previous[i]},{16,next[i]}}})wr<uint32_t>(bytes.data(),at+f.first,f.second);
    start+=uint32_t(expectedCommands[i].size()+1);
   }
   auto* p=reinterpret_cast<void*>(uintptr_t(slabs[b]));require(live(p)&&block(p).size==648,"backing owner/extent");require(std::memcmp(p,bytes.data(),bytes.size())==0,"complete slab header/records/unused bytes");
  }
  require(liveCount()==5+slabs.size(),"exact retained owner count");guards();image.verify();++checks;
 };
 auto add=[&](const std::string& input,const std::vector<std::string>& parsed,int32_t delay=0){
  const auto original=input;
  if(delay)reinterpret_cast<void(__cdecl*)(int,const char*,int)>(0x10144440)(4,input.c_str(),delay);
  else reinterpret_cast<void(__thiscall*)(void*,const char*)>(vt[0x94/4])(object,input.c_str());require(input==original,"borrowed input unchanged");expectedCommands.insert(expectedCommands.end(),parsed.begin(),parsed.end());expectedTimes.insert(expectedTimes.end(),parsed.size(),delay);check();
 };
 check();
 add("exec authored_queue_probe.cfg\n",{"exec authored_queue_probe.cfg"});
 add("alpha; beta\n",{"alpha"," beta"});
 add("say \"a;b\";next // ignored\n",{"say \"a;b\"","next "});
 add("\n;\n",{});
 for(unsigned i=0;i<30;++i){auto name="owned"+std::to_string(i);add(name+"\n",{name});}
 add("wait;afterwait\n",{"wait","afterwait"});
 add("later\n",{"later"},5);add("earlier\n",{"earlier"},-2);
 const size_t off=0x6297b0u+4u*0x2554u;const unsigned n=unsigned(expectedCommands.size());
 auto* buffer=image.base+off;std::vector<uint32_t> slabs;for(auto p=rd<uint32_t>(buffer,0x2008);p;p=rd<uint32_t>(reinterpret_cast<void*>(uintptr_t(p)),0))slabs.push_back(p);
 auto node=[&](unsigned i){return slabs[i/32]+8+(i%32)*20;};
 auto retired=predictedLatest;
 for(unsigned i=0;i<5;++i){wr<uint32_t>(retired.data(),0x6297b0+i*0x2554+0x2008,0);wr<uint32_t>(retired.data(),0x6297b0+i*0x2554+0x200c,0);}
 for(size_t at:{0x2014u,0x2018u,0x2020u})wr<uint32_t>(retired.data(),off+at,0);
 wr<uint32_t>(retired.data(),off+0x201c,node(n-1));
 reinterpret_cast<void(__cdecl*)()>(uintptr_t(capturedCleanup))();require(liveCount()==1,"actual cleanup releases all queue backing owners");
 unsigned diffs=0;for(size_t i=0;i<image.size;++i)if(image.base[i]!=retired[i]){if(diffs++<24)std::cerr<<std::hex<<i<<":"<<unsigned(retired[i])<<"/"<<unsigned(image.base[i])<<"\n";}
 require(diffs==0,"whole populated cleanup image prediction");
 auto finalExpected=runtime.stop();
 for(unsigned i=0;i<5;++i)for(const auto& f:std::array<std::pair<size_t,uint32_t>,5>{{{0x2010,32},{0x202c,UINT32_MAX},{0x2038,UINT32_MAX},{0x203c,1},{0x2044,0x2000}}})wr<uint32_t>(finalExpected.data(),0x6297b0+i*0x2554+f.first,f.second);
 wr<uint8_t>(finalExpected.data(),0x6a763d,1);for(unsigned char c:std::string("{}()':"))wr<uint8_t>(finalExpected.data(),0x6a7530+c,1);
 for(size_t i=0;i<image.size;++i)if(retired[i]!=initial[i])finalExpected[i]=retired[i];
 require(std::memcmp(image.base,finalExpected.data(),image.size)==0,"whole final image after actual CRT retirement");image.verify();guards();
 std::cout<<"{\"passed\":true,\"whole_image_checks\":"<<checks<<",\"commands\":"<<expectedCommands.size()<<",\"executed\":false}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
