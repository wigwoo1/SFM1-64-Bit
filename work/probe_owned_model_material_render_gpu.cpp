// Reuse the existing real device, image owner, normal material pipeline and
// prepared-scene bridge fixture. No original executable or new renderer.
#define SFM64_HDR2_INDEXED_NO_MAIN
#include "probe_vulkan_hdr2_indexed_draw_x64.cpp"
#include "owned_model_material_render_inputs_candidate.h"

static PreparedSessionSceneCandidate controlledOwnedFrameCandidate(const OwnedModelMaterialRenderInputsCandidate&owned){
 PreparedSessionSceneCandidate scene;scene.camera.rows={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};scene.outputWidth=32;scene.outputHeight=16;
 scene.preparationIdentity=owned.packet->instance->sample();scene.modelInstances={owned.packet->instance};scene.modelSourceSnapshots={owned.packet->instance->source()};scene.materialInputs.appendOwned(owned.inputs);
 SceneGeometryModelCandidate geometry;geometry.model.visible=true;
 for(const auto&p:std::array<std::array<float,3>,6>{{{-1,-1,.5f},{-1,1,.5f},{0,-1,.5f},{0,1,.5f},{1,-1,.5f},{1,1,.5f}}}){GeometryDeformedVertexCandidate v;v.position=p;v.normal={0,0,1};v.uv={0,0};geometry.vertices.push_back(v);}
 auto draws=prepareSceneMaterialDrawInputsCandidate(scene.materialInputs,{});scene.upload=prepareSceneGpuUploadCandidate(std::vector<SceneGeometryModelCandidate>{geometry},draws,[](const auto&){return 0.;});
 for(const auto&a:scene.upload.materials)scene.materialAlpha.push_back(draws[a.model].alpha.at(a.material));validatePreparedSessionModelInstancesCandidate(scene);return scene;
}
static std::vector<uint8_t>renderOwnedFrameCandidate(DrawEngine&engine,PreparedSessionSceneCandidate&scene){
 auto&ctx=engine.ctx;validatePreparedSessionModelInstancesCandidate(scene);
 auto vertices=engine.buffer(scene.upload.vertices.size()*sizeof(SceneGpuVertexCandidate),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,scene.upload.vertices.data());auto indices=engine.buffer(scene.upload.indices.size()*4,VK_BUFFER_USAGE_INDEX_BUFFER_BIT,scene.upload.indices.data());auto capture=engine.buffer(32*16*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
 auto resources=engine.bridge->resources(scene,vertices.buffer,indices.buffer,scene.upload.vertices.size()*sizeof(SceneGpuVertexCandidate),scene.upload.indices.size()*4,engine.legacy,engine.legacy,engine.layout);
 need(resources.materials.size()==2&&resources.materials[0]!=resources.materials[1],"distinct evaluated visit descriptors");
 check(raw<PFN_vkResetCommandBuffer>(ctx.library,"vkResetCommandBuffer")(engine.command,0));VkCommandBufferBeginInfo bi{};bi.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;check(raw<PFN_vkBeginCommandBuffer>(ctx.library,"vkBeginCommandBuffer")(engine.command,&bi));engine.bridge->recordMaterialUploads(engine.command);
 VkClearValue clears[2]{};clears[0].color.float32[3]=1;clears[1].depthStencil.depth=1;VkRenderPassBeginInfo rp{};rp.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;rp.renderPass=engine.pass;rp.framebuffer=engine.target->framebuffer;rp.renderArea={{0,0},{32,16}};rp.clearValueCount=2;rp.pClearValues=clears;raw<PFN_vkCmdBeginRenderPass>(ctx.library,"vkCmdBeginRenderPass")(engine.command,&rp,VK_SUBPASS_CONTENTS_INLINE);
 drawCount=0;drawPipelines.clear();VulkanSceneCommandFunctionsCandidate fn{tracePipeline,load<PFN_vkCmdBindDescriptorSets>(ctx.library,"vkCmdBindDescriptorSets"),load<PFN_vkCmdBindVertexBuffers>(ctx.library,"vkCmdBindVertexBuffers"),load<PFN_vkCmdBindIndexBuffer>(ctx.library,"vkCmdBindIndexBuffer"),traceDraw};
 engine.bridge->record(scene,fn,load<PFN_vkCmdPushConstants>(ctx.library,"vkCmdPushConstants"),engine.command,resources);need(drawCount==3,"three actual prepared indexed draws");raw<PFN_vkCmdEndRenderPass>(ctx.library,"vkCmdEndRenderPass")(engine.command);
 VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={32,16,1};raw<PFN_vkCmdCopyImageToBuffer>(ctx.library,"vkCmdCopyImageToBuffer")(engine.command,engine.target->color,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,capture.buffer,1,&copy);VkMemoryBarrier host{};host.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER;host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;raw<PFN_vkCmdPipelineBarrier>(ctx.library,"vkCmdPipelineBarrier")(engine.command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,0,nullptr);check(raw<PFN_vkEndCommandBuffer>(ctx.library,"vkEndCommandBuffer")(engine.command));
 check(raw<PFN_vkResetFences>(ctx.library,"vkResetFences")(ctx.device,1,&engine.fence));VkSubmitInfo submit{};submit.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO;submit.commandBufferCount=1;submit.pCommandBuffers=&engine.command;check(raw<PFN_vkQueueSubmit>(ctx.library,"vkQueueSubmit")(ctx.queue,1,&submit,engine.fence));descs.pending=true;engine.bridge->submitted();check(raw<PFN_vkWaitForFences>(ctx.library,"vkWaitForFences")(ctx.device,1,&engine.fence,VK_TRUE,30000000000ull));descs.pending=false;engine.cache->completed();
 std::vector<uint8_t>pixels(32*16*4);void*m=nullptr;check(load<PFN_vkMapMemory>(ctx.library,"vkMapMemory")(ctx.device,capture.memory,0,pixels.size(),0,&m));std::memcpy(pixels.data(),m,pixels.size());load<PFN_vkUnmapMemory>(ctx.library,"vkUnmapMemory")(ctx.device,capture.memory);return pixels;
}
void ownedRenderGpuCheckCandidate(const OwnedModelMaterialRenderInputsCandidate&owned,const PreparedSessionSceneCandidate&original,const char*shaders,const char*out){
 const std::filesystem::path destination=out;need(std::filesystem::create_directory(destination),"fresh dedicated GPU output directory");auto scene=controlledOwnedFrameCandidate(owned);need(scene.preparationIdentity==original.preparationIdentity,"controlled frame keeps actual captured sample owner");
 Context ctx;materialDescriptorHook=descriptorHook;const auto before=live();const auto descriptors=descriptorLive();
 {DrawEngine engine(ctx,shaders);auto first=renderOwnedFrameCandidate(engine,scene);putFile(destination/"before.rgba",first);
  auto pixel=[&](const auto&pixels,size_t x,size_t y,std::array<uint8_t,4>expected){for(size_t c=0;c<4;++c)need(std::abs(int(pixels[(y*32+x)*4+c])-int(expected[c]))<=1,"independent raster pixel prediction");};
  pixel(first,4,4,{99,88,77,128});pixel(first,12,12,{11,22,33,128});pixel(first,20,4,{99,88,77,128});pixel(first,28,12,{0,0,0,255});
  auto bad=*owned.packet;bad.draw.steps[0].parameters.material.parameters.values[0].value.numeric.integer|=0x80;const auto previous=scene.materialInputs.ownerAt(0);auto refused=prepareOwnedModelMaterialRenderInputsCandidate(bad);need(!refused&&scene.materialInputs.ownerAt(0)==previous,"unsupported material cannot replace preceding frame");auto repeated=renderOwnedFrameCandidate(engine,scene);need(first==repeated,"prior full frame identical after conversion refusal");putFile(destination/"after-refusal.rgba",repeated);
  // Independent matrix projection exercise on the captured typed packet: only
  // translate U changes; owned topology, frame choices and shader stay fixed.
  auto translated=*owned.packet;for(auto&step:translated.draw.steps)(*step.parameters.material.parameters.values[8].matrix)[3]=0x3f400000;auto next=prepareOwnedModelMaterialRenderInputsCandidate(translated);need(bool(next),"translated typed packet converts");auto shifted=controlledOwnedFrameCandidate(*next);auto third=renderOwnedFrameCandidate(engine,shifted);putFile(destination/"translated.rgba",third);pixel(third,4,4,{150,140,130,128});pixel(third,12,12,{44,55,66,128});pixel(third,20,4,{150,140,130,128});pixel(third,28,12,{0,0,0,255});
  check(raw<PFN_vkResetCommandBuffer>(ctx.library,"vkResetCommandBuffer")(engine.command,0));need(!descs.violations&&!tracked.violations,"no tracked resource violations");
 }
 need(live()==before&&descriptorLive()==descriptors&&!descs.violations&&!tracked.violations,"completed GPU resources released");materialDescriptorHook=nullptr;
 std::cout<<"PASS owned_material_prepared_gpu draws=9 readback_frames=3 alias_descriptors=distinct frame_selection_pixels=PASS matrix_translation_pixels=PASS alpha_output=PASS full_frame_after_refusal=identical controlled_geometry=AUTHORED point_sampling=1 blend=DISABLED validation_layer=NOT_ENABLED original_pixel_parity=UNVERIFIED\n";
}
