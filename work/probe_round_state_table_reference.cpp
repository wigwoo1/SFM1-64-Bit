// Private reference-only gate: complete original lazy expectedDescriptors initializer/lookup.
// Callback addresses are observed as data; no callback or rules body is invoked.
#include "classname_pool_factory_test_fixture.h"
#include <filesystem>
template<class T>T readWord(const void* p,size_t at=0){T v;std::memcpy(&v,static_cast<const uint8_t*>(p)+at,sizeof(v));return v;}
int main(int argc,char** argv){try{
 require(argc==5,"server image, independent expectedDescriptors, signed query file, output required");
 require(std::filesystem::canonical(argv[2]).generic_string().rfind("D:/SFM64-development-tests/",0)==0,"dedicated test files");
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 NativePrivateWorldImageFixture image(argv[1]);image.seal();
 auto before=std::vector<uint8_t>(image.base,image.base+image.size);
 require(readWord<uint32_t>(image.base,0x666020)==0,"genuine untouched lazy initialization guard");
 std::ifstream tableFile(argv[2],std::ios::binary),queryFile(argv[3],std::ios::binary);
 std::vector<uint8_t> expectedDescriptors(std::istreambuf_iterator<char>(tableFile),{}),queries(std::istreambuf_iterator<char>(queryFile),{});
 require(expectedDescriptors.size()==504&&!queries.empty()&&queries.size()%4==0,"bounded expectedDescriptors/query extent");
 auto expected=before;std::memcpy(expected.data()+0x5dd6f8,expectedDescriptors.data(),expectedDescriptors.size());uint32_t initialized=1;std::memcpy(expected.data()+0x666020,&initialized,4);
 std::ofstream output(argv[4],std::ios::binary);require(bool(output),"output opens");
 unsigned calls=0;
 for(size_t at=0;at<queries.size();at+=4){
  auto value=readWord<int32_t>(queries.data(),at);
  auto* result=reinterpret_cast<void*(__cdecl*)(int32_t)>(0x10245c20)(value);
  uint32_t ordinal=UINT32_MAX;
  if(result){auto address=uintptr_t(result);require(address>=0x105dd6f8&&address<0x105dd8f0&&(address-0x105dd6f8)%56==0,"result is an actual static expectedDescriptors entry");ordinal=uint32_t((address-0x105dd6f8)/56);}
  require(std::memcmp(image.base,expected.data(),image.size)==0,"whole original image permits only exact expectedDescriptors and lazy flag writes");
  output.write(reinterpret_cast<const char*>(&ordinal),4);output.write(reinterpret_cast<const char*>(image.base+0x5dd6f8),504);++calls;
 }
 image.verify();require(liveCount()==0,"no fixture allocator owners");guards();output.close();require(bool(output),"output closes");
 std::cout<<"{\"passed\":true,\"calls\":"<<calls<<",\"callbacks_executed\":0,\"whole_image_checked\":true}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
