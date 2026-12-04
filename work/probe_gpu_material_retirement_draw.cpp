#define main precedingCopyProbeMain
#include "probe_viewport_copy_vulkan_x64.cpp"
#undef main
#include "retained_scene_material_gpu_cache_candidate.h"
#include "vulkan_material_images_candidate.h"
struct RetirementDrawFixtureCandidate {
 static void run(const std::filesystem::path&shaders){
  CopyFixture c;c.initialize(1,shaders);
  struct Images {
   HMODULE library;VkDevice device;std::unique_ptr<VulkanMaterialImagesCandidate>backend;VkDescriptorPool secondary=VK_NULL_HANDLE;
   struct Entry{VkDescriptorSet set;};std::vector<Entry>entries;
   ~Images(){if(secondary)load<PFN_vkDestroyDescriptorPool>(library,"vkDestroyDescriptorPool")(device,secondary,nullptr);}
   void upload(VkCommandBuffer command){backend->upload(command);}
  };
  // Backend material descriptors are distinct from the dependent draw descriptors.
  VkDescriptorSetLayout materialLayout=VK_NULL_HANDLE;VkDescriptorSetLayoutBinding bindings[3]{{0,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},{1,VK_DESCRIPTOR_TYPE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},{3,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}};
  VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};li.bindingCount=3;li.pBindings=bindings;check(load<PFN_vkCreateDescriptorSetLayout>(c.library_,"vkCreateDescriptorSetLayout")(c.device_,&li,nullptr,&materialLayout));
  struct LayoutGuard{CopyFixture&c;VkDescriptorSetLayout layout;~LayoutGuard(){load<PFN_vkDestroyDescriptorSetLayout>(c.library_,"vkDestroyDescriptorSetLayout")(c.device_,layout,nullptr);}}layoutGuard{c,materialLayout};
  auto&output=c.image(VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT);auto drawing=c.pipeline(VK_FORMAT_R8G8B8A8_UNORM);auto target=c.framebuffer(drawing.first,output.views[0]);auto&readback=c.buffer(4,VK_BUFFER_USAGE_TRANSFER_DST_BIT);unsigned created=0,retired=0;
  RetainedSceneMaterialGpuCacheCandidate<Images>cache([&](const auto&input){auto p=std::make_unique<Images>();p->library=c.library_;p->device=c.device_;p->backend=std::make_unique<VulkanMaterialImagesCandidate>(c.library_,c.device_,c.physical_);p->backend->createFrom(input.materials.size(),[&](size_t n)->const auto&{return input.materials.at(n);},materialLayout,false,false,false);
   VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,1};VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pi.maxSets=1;pi.poolSizeCount=1;pi.pPoolSizes=&size;check(load<PFN_vkCreateDescriptorPool>(c.library_,"vkCreateDescriptorPool")(c.device_,&pi,nullptr,&p->secondary));VkDescriptorSet set;VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};ai.descriptorPool=p->secondary;ai.descriptorSetCount=1;ai.pSetLayouts=&c.setLayout_;check(load<PFN_vkAllocateDescriptorSets>(c.library_,"vkAllocateDescriptorSets")(c.device_,&ai,&set));VkDescriptorImageInfo image{VK_NULL_HANDLE,p->backend->entries[0].view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};write.dstSet=set;write.dstBinding=0;write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;write.pImageInfo=&image;load<PFN_vkUpdateDescriptorSets>(c.library_,"vkUpdateDescriptorSets")(c.device_,1,&write,0,nullptr);p->entries.push_back({set});++created;return p;});
  struct Drain{CopyFixture&c;~Drain(){if(c.pending_)load<PFN_vkDeviceWaitIdle>(c.library_,"vkDeviceWaitIdle")(c.device_);}}drain{c};
  ModelRenderInputsCandidate persistent;persistent.materials.resize(1);persistent.materials[0].image={1,1,{1,2,3,255}};auto persistentSet=cache.get(persistent).entries[0].set;
  std::shared_ptr<ModelRenderInputsCandidate>previous;
  for(unsigned frame=0;frame<12;++frame){auto current=std::make_shared<ModelRenderInputsCandidate>();current->materials.resize(1);std::array<uint8_t,3>expected{uint8_t(frame*17),uint8_t(240-frame*11),uint8_t(30+frame*7)};current->materials[0].image={1,1,{expected[0],expected[1],expected[2],255}};auto&images=cache.get(*current,current);
   c.begin();cache.recordUploads(c.command_);cache.submitted();c.submit();cache.completed();
   Image source;source.handle=images.backend->entries[0].image;source.layout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;auto pixels=c.drawCopy(source,images.entries[0].set,output,target,drawing,readback,false);if(pixels.size()!=1||pixels[0]!=expected)throw std::runtime_error("rendered generation mismatch");
   check(load<PFN_vkResetCommandBuffer>(c.library_,"vkResetCommandBuffer")(c.command_,0));auto retire=[&](const Images&)noexcept{++retired;};if(cache.retireUnusedOwned(retire))throw std::runtime_error("live CPU owner retired");previous.reset();cache.retireUnusedOwned(retire);if(cache.size()!=2||cache.get(persistent).entries[0].set!=persistentSet)throw std::runtime_error("cache bound/persistent descriptor mismatch");previous=std::move(current);
  }
  previous.reset();cache.retireUnusedOwned([&](const Images&)noexcept{++retired;});if(retired!=12||c.validationErrors_)throw std::runtime_error("retirement count or validation errors");std::cout<<"PASS rendered_triangle_generations=12 exact_RGB_readbacks=12 created="<<created<<" retired_owned="<<retired<<" bounded_entries=2 dependent_descriptor_pool_destroyed_before_image=1 persistent_descriptor_stable=1 validation_enabled="<<c.validationEnabled_<<" validation_errors="<<c.validationErrors_<<" filter_sampling=TextureLoad full_editor_lighting=UNVERIFIED\n";
 }
};
int main(int argc,char**argv){try{if(argc!=2)throw std::runtime_error("shader directory required");RetirementDrawFixtureCandidate::run(argv[1]);return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
