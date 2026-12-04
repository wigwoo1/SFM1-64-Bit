#include "scene_tick_sequence_candidate.h"
#include "retained_preparation_worker_candidate.h"
#include "vulkan_offscreen_target_candidate.h"
#include "vulkan_render_sample_accumulator_candidate.h"
#include "vulkan_viewport_output_copy_candidate.h"
#include "vulkan_ambient_occlusion_front_candidate.h"
#include "vulkan_ambient_occlusion_mask_candidate.h"
#include "source_ambient_occlusion_noise_candidate.h"
#include "prepared_scene_gpu_bridge_candidate.h"
#include "scene_editor_draw_identity_candidate.h"
#include "editor_hdr2_profile_candidate.h"
#include "vulkan_editor_hdr2_frame_candidate.h"
#include "live_session_frame_provider_candidate.h"
#include "retained_session_scene_candidate.h"
#include "retained_static_flex_provider_candidate.h"
#include "retained_fur_scene_candidate.h"
#include "fur_launch_configuration_candidate.h"
#include "obj_launch_configuration_candidate.h"
#include "studio_png_texture_candidate.h"
#include "studio_obj_snapshot_candidate.h"
#include "studio_obj_session_snapshot_candidate.h"
#include "render_settings_session_candidate.h"
#include "scene_frame_source_candidate.h"
#include "session_timeline_document_candidate.h"
#include "session_bookmark_action_candidate.h"
#include "win32_scalar_property_dialog.h"
#include "win32_track_group_visibility_dialog.h"
#include "win32_element_rename_dialog.h"
#include "session_render_root_candidate.h"
#include "session_movie_dimensions_candidate.h"
#include "retained_scene_material_gpu_cache_candidate.h"
#include "win32_sfm_editor_shell_candidate.h"
#include "session_graph_curve_projection_candidate.h"
#include "session_camera_frustum_guide_candidate.h"
#include <iomanip>
#pragma once
#include "session_timeline_lane_candidate.h"
#include "model_render_inputs_candidate.h"
#include "model_body_selection_candidate.h"
#include "gameinfo_mounts_candidate.h"
#include "model_eye_world_candidate.h"
#include "eye_iris_projection_candidate.h"
#include "translucent_range_order_candidate.h"
#include "render_camera_candidate.h"
#include "render_camera_file_candidate.h"
#include "camera_rigid_inverse_candidate.h"
#include "geometry_pose_file_candidate.h"
#include "vulkan_material_images_candidate.h"
#include "vulkan_prepared_model_images_candidate.h"
#include "model_warp_draw_inputs_candidate.h"
#include "vulkan_gobo_upload_readback_candidate.h"
#include "scene_projected_light_inputs_candidate.h"
#include <charconv>
#include <future>
#include <functional>
#include <chrono>
#include "geometry_deformation_worker_pool.h"
#include "render_frame_provider_candidate.h"
#include "bounded_frame_writer_candidate.h"
#include "single_model_sequence_manifest_candidate.h"
inline void testVulkanModelDrawCandidate(HMODULE library,Handle physical,Handle device,Handle queue,uint32_t family,VkRenderPass pass,VkPipeline pipeline,VkPipeline translucentPipeline,VkPipelineLayout layout,VkDescriptorSetLayout materialLayout,const std::string&base,const std::function<void(VkImage,uint32_t,uint32_t,uint32_t)>&presentImage={},const std::function<size_t(size_t)>&selectNextFrame={},const RenderFrameProviderCandidate&frameProvider={},VkPipeline eyePipeline=VK_NULL_HANDLE,VkPipelineLayout eyeLayout=VK_NULL_HANDLE,uint32_t outputWidth=512,uint32_t outputHeight=512,VkPipeline lightPipeline=VK_NULL_HANDLE,VkPipelineLayout lightLayout=VK_NULL_HANDLE,VkPipeline twoTexturePipeline=VK_NULL_HANDLE,bool compressionBcEnabled=false,const VulkanTextureSamplerFeaturesCandidate&samplingFeatures={},VkPipeline hdrPipeline=VK_NULL_HANDLE,VkDescriptorSetLayout hdrLightLayout=VK_NULL_HANDLE,VkPipeline warpPipeline=VK_NULL_HANDLE,VkPipeline normalWarpPipeline=VK_NULL_HANDLE,VkPipeline exponentPipeline=VK_NULL_HANDLE,VkPipeline bumpPipeline=VK_NULL_HANDLE,const std::array<VkPipeline,3>&aoPipelines={}){
 const bool hdr2Enabled=bool(editorHdr2ProfileCandidate);if(hdr2Enabled&&(!hdrPipeline||!hdrLightLayout))throw std::runtime_error("HDR2 compatible editor pipelines missing");
 const bool twoTextureTest=twoTexturePipeline!=VK_NULL_HANDLE;char twoBaselineOption[8]{};auto twoBaselineLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_TWO_TEXTURE_BASELINE",twoBaselineOption,sizeof(twoBaselineOption));if(twoBaselineLength&&(twoBaselineLength!=1||twoBaselineOption[0]!='1'||!twoTextureTest))throw std::runtime_error("two-texture baseline requires diagnostic");const bool twoTextureActive=twoTextureTest&&!twoBaselineLength;
 auto dev=reinterpret_cast<VkDevice>(device);auto gpu=reinterpret_cast<VkPhysicalDevice>(physical);auto graphics=reinterpret_cast<VkQueue>(queue);
 auto createBuffer=load<PFN_vkCreateBuffer>(library,"vkCreateBuffer");auto destroyBuffer=load<PFN_vkDestroyBuffer>(library,"vkDestroyBuffer");auto bufferRequirements=load<PFN_vkGetBufferMemoryRequirements>(library,"vkGetBufferMemoryRequirements");auto createImage=load<PFN_vkCreateImage>(library,"vkCreateImage");auto destroyImage=load<PFN_vkDestroyImage>(library,"vkDestroyImage");auto imageRequirements=load<PFN_vkGetImageMemoryRequirements>(library,"vkGetImageMemoryRequirements");auto allocateMemory=load<PFN_vkAllocateMemory>(library,"vkAllocateMemory");auto freeMemory=load<PFN_vkFreeMemory>(library,"vkFreeMemory");auto bindBuffer=load<PFN_vkBindBufferMemory>(library,"vkBindBufferMemory");auto bindImage=load<PFN_vkBindImageMemory>(library,"vkBindImageMemory");auto map=load<PFN_vkMapMemory>(library,"vkMapMemory");auto unmap=load<PFN_vkUnmapMemory>(library,"vkUnmapMemory");auto getProperties=load<PFN_vkGetPhysicalDeviceMemoryProperties>(library,"vkGetPhysicalDeviceMemoryProperties");auto createView=load<PFN_vkCreateImageView>(library,"vkCreateImageView");auto destroyView=load<PFN_vkDestroyImageView>(library,"vkDestroyImageView");auto createFramebuffer=load<PFN_vkCreateFramebuffer>(library,"vkCreateFramebuffer");auto destroyFramebuffer=load<PFN_vkDestroyFramebuffer>(library,"vkDestroyFramebuffer");auto createPool=load<PFN_vkCreateCommandPool>(library,"vkCreateCommandPool");auto destroyPool=load<PFN_vkDestroyCommandPool>(library,"vkDestroyCommandPool");auto allocateCommand=load<PFN_vkAllocateCommandBuffers>(library,"vkAllocateCommandBuffers");auto begin=load<PFN_vkBeginCommandBuffer>(library,"vkBeginCommandBuffer");auto end=load<PFN_vkEndCommandBuffer>(library,"vkEndCommandBuffer");auto beginPass=load<PFN_vkCmdBeginRenderPass>(library,"vkCmdBeginRenderPass");auto endPass=load<PFN_vkCmdEndRenderPass>(library,"vkCmdEndRenderPass");auto bindPipeline=load<PFN_vkCmdBindPipeline>(library,"vkCmdBindPipeline");auto bindDescriptors=load<PFN_vkCmdBindDescriptorSets>(library,"vkCmdBindDescriptorSets");auto bindVertices=load<PFN_vkCmdBindVertexBuffers>(library,"vkCmdBindVertexBuffers");auto bindIndices=load<PFN_vkCmdBindIndexBuffer>(library,"vkCmdBindIndexBuffer");auto draw=load<PFN_vkCmdDrawIndexed>(library,"vkCmdDrawIndexed");auto barrier=load<PFN_vkCmdPipelineBarrier>(library,"vkCmdPipelineBarrier");auto copy=load<PFN_vkCmdCopyImageToBuffer>(library,"vkCmdCopyImageToBuffer");auto submit=load<PFN_vkQueueSubmit>(library,"vkQueueSubmit");auto idle=load<PFN_vkQueueWaitIdle>(library,"vkQueueWaitIdle");auto createFence=load<PFN_vkCreateFence>(library,"vkCreateFence");auto destroyFence=load<PFN_vkDestroyFence>(library,"vkDestroyFence");auto resetFences=load<PFN_vkResetFences>(library,"vkResetFences");auto waitFences=load<PFN_vkWaitForFences>(library,"vkWaitForFences");
 auto check=[](VkResult result){if(result!=VK_SUCCESS)throw std::runtime_error("Vulkan draw result "+std::to_string(result));};auto read=[](const std::string&path){std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("draw model missing");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});};bool sceneRequested=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FROZEN_SCENE_TICK",nullptr,0)!=0;SfmModelGeometryCandidate model;if(!sceneRequested)model=readSfmModelGeometryCandidate(read(base+".mdl"),read(base+".vvd"),read(base+".dx90.vtx"));else std::cout<<"scene_bootstrap_model_loaded=0\n";std::vector<GeometryMatrixCandidate>locals;for(auto&b:model.bones)locals.push_back(b.local);char posePath[32768]{};auto posePathSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_BONE_POSE",posePath,sizeof(posePath));if(posePathSize){if(posePathSize>=sizeof(posePath))throw std::runtime_error("pose path length");locals=readGeometryPoseFileCandidate(posePath,model.bones.size());std::cout<<"external_bone_pose_loaded=1 bones="<<locals.size()<<"\n";}std::vector<GeometryMatrixCandidate>initialGlobals;auto palette=evaluateGeometryPosePaletteCandidate(model.bones,locals,&initialGlobals);GeometryMatrixCandidate initialPlacement{1,0,0,0,0,1,0,0,0,0,1,0};size_t geometryWorkers=4;char workerText[32]{};auto workerSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_GEOMETRY_WORKERS",workerText,sizeof(workerText));if(workerSize){if(workerSize>=sizeof(workerText))throw std::runtime_error("geometry worker option length");auto parsed=std::from_chars(workerText,workerText+workerSize,geometryWorkers);if(parsed.ec!=std::errc{}||parsed.ptr!=workerText+workerSize||!geometryWorkers||geometryWorkers>64)throw std::runtime_error("geometry workers must be 1..64");}std::unique_ptr<GeometryDeformationWorkerPoolCandidate>deformationPool;if(!sceneRequested)deformationPool=std::make_unique<GeometryDeformationWorkerPoolCandidate>(geometryWorkers);else std::cout<<"scene_bootstrap_geometry_workers=0\n";std::cout<<"geometry_worker_count="<<geometryWorkers<<" range_policy=contiguous\n";auto deformed=sceneRequested?std::vector<GeometryDeformedVertexCandidate>{}:deformationPool->deform(model.geometry,palette);struct Vertex{std::array<float,3>position,normal;std::array<float,2>uv;float displacementAlpha=0.f;};std::vector<Vertex>vertices;for(auto&v:deformed)vertices.push_back({v.position,v.normal,v.uv});char contentDirectory[32768]{};auto contentSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_CONTENT_DIRECTORY",contentDirectory,sizeof(contentDirectory));if(contentSize>=sizeof(contentDirectory))throw std::runtime_error("content directory length");if(contentSize&&!sceneRequested)throw std::runtime_error("content directory option requires scene");auto mount=contentSize?std::filesystem::path(contentDirectory)/"models":std::filesystem::path(base).parent_path();while(!mount.empty()&&vmtAsciiLowerCandidate(mount.filename().string())!="models"){auto parent=mount.parent_path();if(parent==mount)break;mount=parent;}if(vmtAsciiLowerCandidate(mount.filename().string())!="models")throw std::runtime_error("loose model mount unavailable");uint32_t selectedSkin=frameProvider.initialSkin,selectedBody=frameProvider.initialBody;auto selectionOption=[&](const char*name,uint32_t&value){char text[32]{};auto size=GetEnvironmentVariableA(name,text,sizeof(text));if(!size)return;if(size>=sizeof(text)||frameProvider.sample)throw std::runtime_error("invalid or conflicting diagnostic model selection");auto parsed=std::from_chars(text,text+size,value);if(parsed.ec!=std::errc{}||parsed.ptr!=text+size)throw std::runtime_error("diagnostic model selection value");};selectionOption("SFM64_DIAGNOSTIC_MODEL_SKIN",selectedSkin);selectionOption("SFM64_DIAGNOSTIC_MODEL_BODY",selectedBody);std::vector<std::filesystem::path>materialMounts{mount.parent_path()};auto gameinfo=mount.parent_path()/"gameinfo.txt";if(std::filesystem::is_regular_file(gameinfo)){std::ifstream input(gameinfo,std::ios::binary);if(!input)throw std::runtime_error("GameInfo read failed");std::string source((std::istreambuf_iterator<char>(input)),{});materialMounts=gameinfoMountsCandidate(source,mount.parent_path(),mount.parent_path().parent_path());std::cout<<"material_mount_source=gameinfo declared_paths="<<materialMounts.size()<<" native_mount_parity=unverified\n";}ModelRenderInputsCandidate renderInputs;if(!sceneRequested)renderInputs=prepareModelRenderInputsCandidate(model,selectedSkin,materialMounts,2,modelBodySelectionCandidate(selectedBody,model.bodyModelCounts,model.bodyBases),frameProvider.applyMaterialOverrides);std::cout<<"model_selection skin="<<selectedSkin<<" body="<<selectedBody<<" triangles="<<renderInputs.indices.size()/3<<"\n";char modelMatrixPath[32768]{};auto modelMatrixSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_MODEL_MATRIX",modelMatrixPath,sizeof(modelMatrixPath));if(modelMatrixSize){if(modelMatrixSize>=sizeof(modelMatrixPath))throw std::runtime_error("model matrix path length");auto matrix=readRenderCameraFileCandidate(modelMatrixPath);if(matrix.rows[12]!=0||matrix.rows[13]!=0||matrix.rows[14]!=0||matrix.rows[15]!=1)throw std::runtime_error("model placement affine row");std::array<std::array<float,4>,3>rigid;for(size_t r=0;r<3;++r)for(size_t c=0;c<4;++c)rigid[r][c]=matrix.rows[r*4+c];cameraRigidInverseCandidate(rigid);for(size_t r=0;r<3;++r)for(size_t c=0;c<4;++c)initialPlacement[r*4+c]=rigid[r][c];for(auto&v:vertices){auto position=matrix.clip(v.position);v.position={position[0],position[1],position[2]};auto normal=v.normal;for(size_t r=0;r<3;++r)v.normal[r]=matrix.rows[r*4]*normal[0]+matrix.rows[r*4+1]*normal[1]+matrix.rows[r*4+2]*normal[2];}std::cout<<"external_model_matrix_loaded=1 vertices="<<vertices.size()<<"\n";}
 char blendModeText[8]{};auto blendModeSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_BLEND_TEST",blendModeText,8);unsigned blendMode=0;if(blendModeSize){if(blendModeSize!=1||blendModeText[0]<'1'||blendModeText[0]>'6')throw std::runtime_error("invalid blend test mode");blendMode=unsigned(blendModeText[0]-'0');
 vertices.clear();for(float y:{30.0f,blendMode==4?60.0f:0.0f}){vertices.push_back({{-25,y,15},{0,1,0},{.5f,.5f}});vertices.push_back({{25,y,15},{0,1,0},{.5f,.5f}});vertices.push_back({{0,y,65},{0,1,0},{.5f,.5f}});}
 renderInputs.indices={0,1,2,3,4,5};renderInputs.ranges={{3,3,1,0,0,0},{0,3,0,0,0,1}};renderInputs.materials.clear();ModelRenderMaterialCandidate opaque,transparent;opaque.image={1,1,{0,0,255,255}};transparent.image={1,1,{255,0,0,uint8_t(blendMode==1?0:blendMode==3?255:128)}};transparent.translucent=true;renderInputs.materials.push_back(std::move(opaque));renderInputs.materials.push_back(std::move(transparent));if(blendMode==5||blendMode==6){vertices.push_back({{-25,10,15},{0,1,0},{.5f,.5f}});vertices.push_back({{25,10,15},{0,1,0},{.5f,.5f}});vertices.push_back({{0,10,65},{0,1,0},{.5f,.5f}});renderInputs.indices.insert(renderInputs.indices.end(),{6,7,8});renderInputs.ranges.push_back({6,3,2,0,0,2});ModelRenderMaterialCandidate second;second.image={1,1,{0,255,0,128}};second.translucent=true;renderInputs.materials.push_back(std::move(second));}
 }
 char aoFrontFlag[8]{},aoMaskFlag[8]{};
 const auto aoFrontLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_AO_FRONT_READBACK",aoFrontFlag,sizeof(aoFrontFlag));
 const auto aoMaskLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_AO_MASK_READBACK",aoMaskFlag,sizeof(aoMaskFlag));
 const bool aoShade=vulkanAmbientOcclusionShadingRequestedCandidate();
 const bool aoCameraControls=aoShade||(aoMaskLength==6&&std::strcmp(aoMaskFlag,"camera")==0);
 char aoSourceNoiseFlag[8]{};
 const auto aoSourceNoiseLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_AO_SOURCE_NOISE",
                                                       aoSourceNoiseFlag,sizeof(aoSourceNoiseFlag));
 if(aoSourceNoiseLength&&(aoSourceNoiseLength!=1||aoSourceNoiseFlag[0]!='1'||!aoCameraControls))
  throw std::runtime_error("Source AO noise requires value 1 with camera or shade mask readback");
 const auto aoNoiseExtent=aoSourceNoiseLength?sourceAmbientOcclusionNoiseExtentCandidate:
                                             ambientOcclusionNoiseExtentCandidate;
 char aoKernelSeedText[16]{};
 const auto aoKernelSeedLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_AO_SOURCE_KERNEL_SEED",
                                                       aoKernelSeedText,sizeof(aoKernelSeedText));
 std::optional<SourceAmbientOcclusionKernelCandidate> aoSourceKernel;
 if(aoKernelSeedLength){
  if(!aoSourceNoiseLength||aoKernelSeedLength>=sizeof(aoKernelSeedText))
   throw std::runtime_error("Source AO kernel seed requires the Source noise diagnostic and a uint32 value");
  uint32_t state=0;
  const auto seedEnd=aoKernelSeedText+aoKernelSeedLength;
  const auto parsed=std::from_chars(aoKernelSeedText,seedEnd,state);
  if(parsed.ec!=std::errc{}||parsed.ptr!=seedEnd)throw std::runtime_error("Invalid Source AO kernel seed");
  aoSourceKernel=makeSourceAmbientOcclusionKernelCandidate(state);
  for(const auto& direction:*aoSourceKernel)
   if(!std::all_of(direction.begin(),direction.end(),[](float value){return std::isfinite(value);}))
    throw std::runtime_error("Source AO kernel seed generated nonfinite directions");
 }
 char aoJitterText[24]{};
 const auto aoJitterLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_AO_SOURCE_JITTER",
                                                   aoJitterText,sizeof(aoJitterText));
 const auto renderSampling=vulkanRenderSamplingOptionsCandidate();
 const auto renderSampleCount=renderSampling.explicitCount;
 const auto enabledDiagnostic=[](const char* name){
  char value[8]{};
  const auto count=GetEnvironmentVariableA(name,value,sizeof(value));
  if(!count)return false;
  if(count!=1||value[0]!='1')throw std::runtime_error(std::string("expected 1 for ")+name);
  return true;
 };
 const bool sessionRefinement=renderSampling.sessionRefinement;
 const bool animatedShutter=enabledDiagnostic("SFM64_DIAGNOSTIC_ANIMATED_SHUTTER")||sessionRefinement;
 const bool hasRenderSamples=renderSampling.enabled();
 const bool shutterReadback=enabledDiagnostic("SFM64_DIAGNOSTIC_SHUTTER_SAMPLE_READBACK");
 const bool particleTiming=enabledDiagnostic("SFM64_DIAGNOSTIC_PARTICLE_TIMING");
 const bool particleBirths=enabledDiagnostic("SFM64_DIAGNOSTIC_PARTICLE_BIRTHS");
 const bool particleWorldCollision=particleBirths&&enabledDiagnostic("SFM64_DIAGNOSTIC_PARTICLE_WORLD_COLLISION");
 const bool particleStaticProps=particleWorldCollision&&enabledDiagnostic("SFM64_DIAGNOSTIC_PARTICLE_STATIC_PROPS");
 const bool particleDefinitions=enabledDiagnostic("SFM64_DIAGNOSTIC_PARTICLE_DEFINITIONS")||particleBirths;
 if(shutterReadback&&!animatedShutter)throw std::runtime_error("shutter readback requires animated shutter capture");
 std::vector<SessionCameraSamplePointsCandidate> cameraSamples;
 wchar_t cameraSamplesPath[32768]{};
 const auto cameraSamplesPathLength=GetEnvironmentVariableW(L"SFM64_DIAGNOSTIC_CAMERA_SAMPLE_POINTS",
                                                           cameraSamplesPath,32768);
 if(cameraSamplesPathLength){
  if(!animatedShutter||!hasRenderSamples||cameraSamplesPathLength>=32768)
   throw std::runtime_error("Camera points require animated shutter capture with refinement or an explicit sample count");
  std::ifstream points{std::filesystem::path(cameraSamplesPath)};
  if(!points)throw std::runtime_error("Could not open camera sample points");
  const auto limit=sessionRefinement?sourceRenderRefinementSampleLimitCandidate:renderSampleCount;
  while(points>>std::ws && !points.eof()){
   if(cameraSamples.size()==limit)throw std::runtime_error("Unexpected extra camera sample data");
   auto& sample=cameraSamples.emplace_back();
   for(auto* pair:{&sample.lens,&sample.raster}){
    for(auto& value:*pair){
     if(!(points>>value)||!std::isfinite(value)||std::abs(value)>1.f)
      throw std::runtime_error("Expected four normalized camera sample coordinates per sample");
    }
   }
  }
  if(points.bad()||cameraSamples.empty()||(!sessionRefinement&&cameraSamples.size()!=renderSampleCount))
   throw std::runtime_error("Camera file does not supply the required sample points");
 }
 uint32_t aoSampleOrdinal=0,aoInitialPhaseState=0;
 std::array<float,2> aoPhase{};
 if(aoJitterLength){
  if(!aoSourceNoiseLength||aoJitterLength>=sizeof(aoJitterText))
   throw std::runtime_error("Source AO jitter requires the Source noise diagnostic and state:sample");
  const auto jitterEnd=aoJitterText+aoJitterLength;
  const auto separator=std::find(aoJitterText,jitterEnd,':');
  uint32_t state=0;
  const auto parsedState=std::from_chars(aoJitterText,separator,state);
  if(separator==jitterEnd||parsedState.ec!=std::errc{}||parsedState.ptr!=separator)
   throw std::runtime_error("Invalid Source AO jitter state:sample");
  const auto parsedOrdinal=std::from_chars(separator+1,jitterEnd,aoSampleOrdinal);
  if(parsedOrdinal.ec!=std::errc{}||parsedOrdinal.ptr!=jitterEnd)
   throw std::runtime_error("Invalid Source AO jitter state:sample");
  validateSourceAmbientOcclusionPhaseTextureCandidate(materialMounts);
  aoInitialPhaseState=state;
  aoPhase=sourceAmbientOcclusionPhaseCandidate(aoSampleOrdinal,state);
 }
 if(aoShade&&std::any_of(aoPipelines.begin(),aoPipelines.end(),[](VkPipeline p){return !p;}))
  throw std::runtime_error("AO shading graphics pipelines missing");
 if((aoFrontLength&&(aoFrontLength!=1||aoFrontFlag[0]!='1'))||
    (aoMaskLength&&!aoCameraControls&&(aoMaskLength!=1||aoMaskFlag[0]!='1')))
  throw std::runtime_error("AO readback option must be 1, or camera or shade for mask readback");
 std::optional<uint32_t>explicitSceneRoot;char rootText[32]{};auto rootSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_ROOT",rootText,sizeof(rootText));if(rootSize){if(!sceneRequested||rootSize>=sizeof(rootText))throw std::runtime_error("scene root option conflict or length");uint32_t root=0;auto parsed=std::from_chars(rootText,rootText+rootSize,root);if(parsed.ec!=std::errc{}||parsed.ptr!=rootText+rootSize)throw std::runtime_error("scene root invalid");explicitSceneRoot=root;}char blankPolicy[8]{};auto blankSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_TIMELINE_BLANKS",blankPolicy,sizeof(blankPolicy));if(blankSize&&(blankSize!=1||(blankPolicy[0]!='0'&&blankPolicy[0]!='1')))throw std::runtime_error("timeline blank policy invalid");const bool timelineBlanks=blankSize&&blankPolicy[0]=='1';if(timelineBlanks&&!sceneRequested)throw std::runtime_error("timeline blank policy requires scene");char staticFlexText[8]{};auto staticFlexSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_STATIC_FLEX",staticFlexText,sizeof(staticFlexText));if(staticFlexSize&&(staticFlexSize!=1||(staticFlexText[0]!='0'&&staticFlexText[0]!='1')))throw std::runtime_error("static flex option must be 0 or 1");const bool staticFlex=staticFlexSize&&staticFlexText[0]=='1';char softwareFlexText[8]{};auto softwareFlexSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SOFTWARE_FLEX",softwareFlexText,sizeof(softwareFlexText));if(softwareFlexSize&&(softwareFlexSize!=1||(softwareFlexText[0]!='0'&&softwareFlexText[0]!='1')))throw std::runtime_error("software flex option must be 0 or 1");const bool softwareFlex=softwareFlexSize&&softwareFlexText[0]=='1';if(softwareFlex&&!staticFlex)throw std::runtime_error("software flex requires static flex");if(staticFlex&&!sceneRequested)throw std::runtime_error("static flex requires scene");std::unique_ptr<SessionTimelineDocumentCandidate>editorDocument;std::unique_ptr<RetainedSessionSceneCandidate>frozenSceneOwner;std::unique_ptr<PreparedSessionSceneCandidate>frozenScene;char frozenTickText[32]{};auto frozenTickSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FROZEN_SCENE_TICK",frozenTickText,sizeof(frozenTickText));if(frozenTickSize){if(frozenTickSize>=sizeof(frozenTickText)||frameProvider.sample||blendMode)throw std::runtime_error("frozen scene conflicts with frame provider or controlled blend");int32_t tick=0;auto parsed=std::from_chars(frozenTickText,frozenTickText+frozenTickSize,tick);if(parsed.ec!=std::errc{}||parsed.ptr!=frozenTickText+frozenTickSize)throw std::runtime_error("frozen scene tick");char sessionPath[32768]{};auto pathSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FROZEN_SCENE_SESSION",sessionPath,sizeof(sessionPath));if(!pathSize||pathSize>=sizeof(sessionPath))throw std::runtime_error("frozen scene session path");auto sceneGraph=loadGraph(sessionPath);auto sceneRoot=sessionRenderRootCandidate(sceneGraph,explicitSceneRoot);std::cout<<"scene_root_source="<<(explicitSceneRoot?"explicit":"activeClip")<<" root="<<sceneRoot<<"\n";if(selectNextFrame&&timelineBlanks&&!explicitSceneRoot&&GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SESSION_TIMELINE",nullptr,0)){editorDocument=std::make_unique<SessionTimelineDocumentCandidate>(Graph(sceneGraph));playbackSessionPathCandidate=sessionPath;}frozenSceneOwner=std::make_unique<RetainedSessionSceneCandidate>(std::move(sceneGraph),sceneRoot,materialMounts,geometryWorkers,true,true,editorHdr2ProfileCandidate);char expressionWorkerText[32]{};auto expressionWorkerSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_EXPRESSION_WORKERS",expressionWorkerText,sizeof(expressionWorkerText));size_t expressionWorkers=0;if(expressionWorkerSize){if(expressionWorkerSize>=sizeof(expressionWorkerText))throw std::runtime_error("expression worker option length");auto parsedWorkers=std::from_chars(expressionWorkerText,expressionWorkerText+expressionWorkerSize,expressionWorkers);if(parsedWorkers.ec!=std::errc{}||parsedWorkers.ptr!=expressionWorkerText+expressionWorkerSize)throw std::runtime_error("expression worker option invalid");}frozenSceneOwner->setTimelineWorkersCandidate(2,2,expressionWorkers);frozenSceneOwner->addSceneDecorationCandidate([](const Graph&graph,const SessionRenderSceneCandidate&scene,const auto&,const auto&,PreparedSessionSceneCandidate&prepared){char overrideValue[8]{};const auto overrideSize=GetEnvironmentVariableA("SFM64_SHOW_CAMERA_FRUSTUM",overrideValue,sizeof(overrideValue));const bool enabled=sessionCameraFrustumGuidesEnabledCandidate(sfmEditorShellCandidate.showCameraFrustum,overrideValue,overrideSize);const auto count=appendSessionCameraFrustumGuidesCandidate(graph,scene,prepared,enabled);if(count)std::cout<<"scene_camera_frustum_guides="<<count<<" setting=enabled\n";});std::cout<<"scene_expression_workers="<<expressionWorkers<<"\n";if(staticFlex){auto provider=std::make_shared<RetainedStaticFlexProviderCandidate>(materialMounts,softwareFlex,softwareFlex);frozenSceneOwner->setBorrowedDeformationCandidate([provider](const Graph&graph,const SessionRenderModelCandidate&instance,const SfmModelGeometryCandidate&value)->const VvdGeometryCandidate&{return provider->sampleBorrowed(graph,instance,value);});std::cout<<"scene_static_flex=1 temporal_policy=identical_descriptor_arrays native_parity=unverified\n";}if(furLaunchConfigurationCandidate||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FUR_TEST",nullptr,0)){char furWorkerText[32]{};auto furWorkerSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FUR_WORKERS",furWorkerText,sizeof(furWorkerText));size_t furWorkers=0;if(furWorkerSize){if(furWorkerSize>=sizeof(furWorkerText))throw std::runtime_error("fur worker option length");auto parsedFurWorkers=std::from_chars(furWorkerText,furWorkerText+furWorkerSize,furWorkers);if(parsedFurWorkers.ec!=std::errc{}||parsedFurWorkers.ptr!=furWorkerText+furWorkerSize||furWorkers>64)throw std::runtime_error("fur worker option must be 0..64");}auto configuration=furLaunchConfigurationCandidate.value_or(FurLaunchConfigurationCandidate{2552,1000,2.f,0.05f});if(!furLaunchConfigurationCandidate)configuration.workers=furWorkers;auto furProvider=std::make_shared<RetainedFurSceneCandidate>(configuration.model,configuration.count,configuration.length,configuration.width,0.1f,configuration.seed,configuration.color,configuration.workers,configuration.coverage);std::cout<<"scene_fur_workers="<<configuration.workers<<"\n";frozenSceneOwner->setSceneDecorationCandidate([furProvider](const auto&graph,const auto&scene,const auto&geometry,const auto&asset,auto&prepared){furProvider->prepare(graph,scene,geometry,asset,prepared);});std::cout<<"scene_fur_attached=1 model="<<configuration.model<<" strands="<<configuration.count<<" material=solid_fur\n";}frozenSceneOwner->addSceneDecorationCandidate([](const auto&,const auto&,const auto&,const auto&,auto& prepared){auto current=std::atomic_load(&objLaunchSceneCandidate);if(current)current->append(prepared);});if(auto imported=std::atomic_load(&objLaunchSceneCandidate)){std::cout<<"scene_obj_attached=1 vertices="<<imported->mesh().vertices.size()<<" materials="<<imported->mesh().materials.size()<<" material_assignments=preview_or_png\n";}
 if(particleDefinitions){
  std::filesystem::path randomReference;
  if(particleBirths){
   wchar_t path[32768]{};
   const auto length=GetEnvironmentVariableW(L"SFM64_DIAGNOSTIC_PARTICLE_RANDOM_REFERENCE",path,32768);
   if(length&&length<32768)randomReference=path;
  }
  frozenSceneOwner->loadParticleDefinitions(particleBirths,randomReference,particleWorldCollision,particleStaticProps);
 }
 if(aoCameraControls)frozenSceneOwner->addSceneDecorationCandidate(
  [aoShade,explicitSceneRoot](const Graph&graph,const SessionRenderSceneCandidate&scene,const auto&,const auto&,PreparedSessionSceneCandidate&prepared){
   auto values=readSessionCameraAmbientOcclusionCandidate(graph,scene.camera);
   if(aoShade){
    const auto root=sessionRenderRootCandidate(graph,explicitSceneRoot);
    values.shadingTint=readSessionCameraOcclusionTintCandidate(graph,scene.camera,sessionRenderSettingsElementCandidate(graph,root));
   }
   prepared.cameraAmbientOcclusion=values;
  });
 frozenScene=std::make_unique<PreparedSessionSceneCandidate>(timelineBlanks?frozenSceneOwner->sampleTimelineOutput(tick,outputWidth,outputHeight):frozenSceneOwner->sample(tick,outputWidth,outputHeight));vertices.clear();for(const auto&v:frozenScene->upload.vertices)vertices.push_back({v.position,v.normal,v.uv});renderInputs={};renderInputs.indices=frozenScene->upload.indices;for(const auto&address:frozenScene->upload.materials){const auto&source=frozenScene->materialInputs.at(address.model).materials.at(address.material);ModelRenderMaterialCandidate metadata;metadata.source=source.source;metadata.translucent=source.translucent||(twoTextureActive&&source.unlitTwoTexture&&source.additive);metadata.alphaCutoff=source.alphaCutoff;metadata.selfIllum=source.selfIllum;metadata.colorSpace=source.colorSpace;renderInputs.materials.push_back(std::move(metadata));}auto append=[&](const auto&draws){for(const auto&draw:draws)renderInputs.ranges.push_back({draw.firstIndex,draw.indexCount,draw.materialSlot,0,0,0,-1});};append(frozenScene->upload.opaque);append(frozenScene->upload.translucent);for(size_t n=0;n<renderInputs.materials.size();++n)if(frozenScene->materialAlpha[n]<1)renderInputs.materials[n].translucent=true;std::cout<<"frozen_scene_models="<<frozenScene->materialInputs.size()<<" vertices="<<vertices.size()<<" indices="<<renderInputs.indices.size()<<" native_pose_parity=unverified\n";}auto camera=frozenScene?frozenScene->camera:diagnosticRenderCameraCandidate();char cameraPath[32768]{};auto cameraPathSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_CAMERA_MATRIX",cameraPath,sizeof(cameraPath));if(cameraPathSize){if(cameraPathSize>=sizeof(cameraPath))throw std::runtime_error("camera matrix path length");camera=readRenderCameraFileCandidate(cameraPath);std::cout<<"external_camera_matrix_loaded=1 bytes=64\n";}auto transparentOrder=translucentRangeOrderCandidate(renderInputs,vertices,[&](const Vertex&v){return renderCameraSortDistanceCandidate(camera,v.position);});if(blendMode==5){transparentOrder.clear();for(size_t n=0;n<renderInputs.ranges.size();++n)if(renderInputs.materials.at(renderInputs.ranges[n].materialIndex).translucent)transparentOrder.push_back(n);}const auto&indices=renderInputs.indices;
 char sequencePath[32768]{},sequenceCountText[32]{};auto sequencePathSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FRAME_SEQUENCE",sequencePath,sizeof(sequencePath));size_t frameCount=1;bool hasFrameInputs=sequencePathSize||bool(frameProvider.sample);if(frameProvider.sample&&sequencePathSize)throw std::runtime_error("conflicting live and file frame providers");
 if(hasFrameInputs){if(sequencePathSize>=sizeof(sequencePath)||blendMode||posePathSize||modelMatrixSize||cameraPathSize)throw std::runtime_error("sequence path or conflicting diagnostic inputs");auto countSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FRAME_COUNT",sequenceCountText,sizeof(sequenceCountText));if(!countSize||countSize>=sizeof(sequenceCountText))throw std::runtime_error("sequence count missing");auto parsed=std::from_chars(sequenceCountText,sequenceCountText+countSize,frameCount);if(parsed.ec!=std::errc{}||parsed.ptr!=sequenceCountText+countSize||!frameCount||frameCount>10000)throw std::runtime_error("sequence count invalid");}


 using FrameClock=std::chrono::steady_clock;auto frameMs=[](auto start,auto end){return std::chrono::duration<double,std::milli>(end-start).count();};
 SceneFrameSourceCandidate sceneTicks;char sceneTickPath[32768]{};auto sceneTickPathSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_TICKS",sceneTickPath,sizeof(sceneTickPath));if(sceneTickPathSize){if(sceneTickPathSize>=sizeof(sceneTickPath)||!frozenScene||hasFrameInputs||cameraPathSize||posePathSize||modelMatrixSize)throw std::runtime_error("scene tick sequence conflict");sceneTicks=readSceneTickSequenceCandidate(sceneTickPath);int32_t initialTick=0;std::from_chars(frozenTickText,frozenTickText+frozenTickSize,initialTick);if(sceneTicks.front()!=initialTick)throw std::runtime_error("scene first tick mismatch");frameCount=sceneTicks.size();hasFrameInputs=true;}
 char automaticText[8]{};auto automaticSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SESSION_TIMELINE",automaticText,sizeof(automaticText));if(automaticSize){if(automaticSize!=1||automaticText[0]!='1'||sceneTickPathSize||!frozenScene||hasFrameInputs||cameraPathSize||posePathSize||modelMatrixSize||!timelineBlanks)throw std::runtime_error("automatic session timeline conflict");char path[32768]{};auto length=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FROZEN_SCENE_SESSION",path,sizeof(path));if(!length||length>=sizeof(path))throw std::runtime_error("automatic timeline session path");auto graph=loadGraph(path);sceneTicks.setTimeline(sessionTimelineFramesCandidate(graph,sessionRenderRootCandidate(graph,explicitSceneRoot)));size_t timelineStartIndex=0;char timelineStartText[32]{};auto timelineStartLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_START_FRAME",timelineStartText,sizeof(timelineStartText));if(timelineStartLength){if(timelineStartLength>=sizeof(timelineStartText))throw std::runtime_error("automatic timeline start frame length");auto parsed=std::from_chars(timelineStartText,timelineStartText+timelineStartLength,timelineStartIndex);if(parsed.ec!=std::errc{}||parsed.ptr!=timelineStartText+timelineStartLength)throw std::runtime_error("automatic timeline start frame");}int32_t expectedTick=0;auto parsedTick=std::from_chars(frozenTickText,frozenTickText+frozenTickSize,expectedTick);if(parsedTick.ec!=std::errc{}||parsedTick.ptr!=frozenTickText+frozenTickSize||!sceneFrameSourceMatchesInitialTickCandidate(sceneTicks,timelineStartIndex,expectedTick))throw std::runtime_error("automatic timeline start tick mismatch");frameCount=sceneTicks.size();hasFrameInputs=true;std::cout<<"scene_frame_source=saved_timeline count="<<frameCount<<" tick_array_bytes=0\n";}
 std::vector<std::string>sceneSessionFiles;char sessionSequencePath[32768]{};auto sessionSequenceSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_SESSION_SEQUENCE",sessionSequencePath,sizeof(sessionSequencePath));if(sessionSequenceSize){if(sessionSequenceSize>=sizeof(sessionSequencePath)||sceneTicks.empty())throw std::runtime_error("scene session sequence conflict");std::ifstream input(sessionSequencePath);std::string path;while(input>>path)sceneSessionFiles.push_back(path);if(sceneSessionFiles.size()!=sceneTicks.size())throw std::runtime_error("scene session sequence count");char initialPath[32768]{};auto size=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FROZEN_SCENE_SESSION",initialPath,sizeof(initialPath));if(!size||size>=sizeof(initialPath)||std::filesystem::path(initialPath).lexically_normal()!=std::filesystem::path(sceneSessionFiles.front()).lexically_normal())throw std::runtime_error("scene initial session mismatch");}
 if(frameProvider.sample&&frameProvider.count!=frameCount)throw std::runtime_error("live frame count mismatch");
 struct PreparedDrawFrameCandidate {std::vector<bool>translucentMaterials;std::vector<float>materialAlpha;std::vector<ModelEyeWorldCandidate>eyes;bool visible=true;double preparationMilliseconds=0;std::vector<Vertex>vertices;RenderCameraCandidate camera;std::vector<size_t>transparentOrder;};
 const size_t expectedVertexCount=vertices.size();
 auto prepareFrame=[&](size_t frame){auto preparationStart=FrameClock::now();PreparedDrawFrameCandidate result;auto directory=std::filesystem::path(sequencePath)/("frame-"+std::to_string(frame));RenderFrameStateCandidate state;if(frameProvider.sample)state=frameProvider.sample(frame,model.bones);else{checkSingleModelSequenceManifestCandidate(directory,mount.parent_path(),base);state.locals=readGeometryPoseFileCandidate((directory/"model-0-pose.bin").string(),model.bones.size());state.placement=readRenderCameraFileCandidate((directory/"model-0-placement.bin").string());state.camera=readRenderCameraFileCandidate((directory/"camera.bin").string());}result.visible=state.visible;result.materialAlpha.assign(renderInputs.materials.size(),1.0f);for(size_t n=0;n<renderInputs.materials.size();++n){auto values=vmtValuesCandidate(renderInputs.materials[n].source.syntax,"$alpha");if(values.size()>1)throw std::runtime_error("duplicate material alpha");if(!values.empty()){size_t consumed=0;float value=std::stof(values[0],&consumed);if(consumed!=values[0].size()||!std::isfinite(value)||value<0||value>1)throw std::runtime_error("material alpha value");result.materialAlpha[n]=value;}for(const auto&alpha:state.materialAlpha){const auto&source=renderInputs.materials[n].source;if(!source.resourceKey.empty()){if(source.resourceKey==alpha.first)result.materialAlpha[n]=alpha.second;continue;}for(const auto&materialMount:materialMounts){auto relative=source.vmt.lexically_normal().lexically_relative((materialMount/"materials").lexically_normal());if(relative.empty()||relative.is_absolute())continue;bool outside=false;for(const auto&part:relative)if(part=="..")outside=true;if(outside)continue;relative.replace_extension();auto name=relative.generic_string();for(char&c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');if(name==alpha.first)result.materialAlpha[n]=alpha.second;}}result.translucentMaterials.push_back(renderInputs.materials[n].translucent||result.materialAlpha[n]<1);}auto pose=std::move(state.locals);std::vector<GeometryMatrixCandidate>poseGlobals;auto framePalette=evaluateGeometryPosePaletteCandidate(model.bones,pose,&poseGlobals);auto frameVertices=deformationPool->deform(model.geometry,framePalette);auto placement=state.placement;if(placement.rows[12]!=0||placement.rows[13]!=0||placement.rows[14]!=0||placement.rows[15]!=1)throw std::runtime_error("sequence model affine row");std::array<std::array<float,4>,3>rigid;for(size_t r=0;r<3;++r)for(size_t c=0;c<4;++c)rigid[r][c]=placement.rows[r*4+c];cameraRigidInverseCandidate(rigid);GeometryMatrixCandidate eyePlacement{};for(size_t r=0;r<3;++r)for(size_t c=0;c<4;++c)eyePlacement[r*4+c]=placement.rows[r*4+c];for(auto&eye:model.eyeballs)result.eyes.push_back(modelEyeWorldCandidate(eye,poseGlobals,eyePlacement));if(frameVertices.size()!=expectedVertexCount)throw std::runtime_error("sequence vertex count changed");result.vertices.resize(expectedVertexCount);for(size_t n=0;n<expectedVertexCount;++n){auto position=placement.clip(frameVertices[n].position);result.vertices[n].position={position[0],position[1],position[2]};result.vertices[n].uv=frameVertices[n].uv;auto normal=frameVertices[n].normal;for(size_t r=0;r<3;++r)result.vertices[n].normal[r]=placement.rows[r*4]*normal[0]+placement.rows[r*4+1]*normal[1]+placement.rows[r*4+2]*normal[2];}result.camera=state.camera;struct SortMaterial{bool translucent;};struct SortInputs{const std::vector<uint32_t>&indices;const std::vector<ModelRenderRangeCandidate>&ranges;std::vector<SortMaterial>materials;}sortInputs{renderInputs.indices,renderInputs.ranges,{}};for(bool value:result.translucentMaterials)sortInputs.materials.push_back({value});result.transparentOrder=translucentRangeOrderCandidate(sortInputs,result.vertices,[&](const Vertex&v){return renderCameraSortDistanceCandidate(result.camera,v.position);});result.preparationMilliseconds=frameMs(preparationStart,FrameClock::now());return result;};
 PlaybackEditorBindingScopeCandidate editorBindingScope;if(editorDocument){sfmEditorShellCandidate.graphKeyQueue=[](uint32_t layer,size_t index,int32_t tick,float value,uint8_t component){return queuePlaybackFloatKeyEditCandidate({layer,index,value,tick,component});};sfmEditorShellCandidate.graphKeyDialog=[&](uint32_t layer,size_t index,uint8_t component){showFloatKeyDialogCandidate(vulkanPlaybackState.window,editorDocument->graph(),std::make_pair(layer,index),component);};}if(editorDocument)sfmEditorShellCandidate.graphKeyDeleteQueue=[](uint32_t layer,const std::vector<size_t>&indices){return queuePlaybackAnimationKeyDeleteCandidate({layer,indices});};if(editorDocument){playbackImportedDirtyCandidate=[](){return std::atomic_load(&objLaunchSceneCandidate)!=objSavedSessionOwnerCandidate;};playbackFloatKeyEditorHandler=[&](const PlaybackFloatKeyEditCandidate&edit,size_t){try{const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){return edit.vectorComponent==0xff?staged.setFloatKey(edit.layer,edit.index,edit.tick,edit.value):staged.setVectorKeyComponent(edit.layer,edit.index,edit.vectorComponent,edit.tick,edit.value);},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();if(changed)setSfmEditorGraphCurvesCandidate(buildSfmEditorGraphCurvesCandidate(editorDocument->graph()));std::cout<<"float_key_editor_action_applied="<<edit.layer<<":"<<edit.index<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"float_key_editor_action_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Animation key edit failed",MB_OK|MB_ICONERROR);return false;}};playbackKeyDeleteHandler=[&](const PlaybackAnimationKeyDeleteCandidate&edit,size_t){try{const size_t selectedCurve=sfmEditorShellCandidate.selectedGraphCurve;const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){return staged.deleteAnimationKeys(edit.layer,edit.indices);},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();if(changed){setSfmEditorGraphCurvesCandidate(buildSfmEditorGraphCurvesCandidate(editorDocument->graph()));if(selectedCurve<sfmEditorShellCandidate.graphCurveList.size())selectSfmEditorGraphCurveCandidate(selectedCurve);}std::cout<<"animation_key_delete_applied="<<edit.layer<<":count="<<edit.indices.size()<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"animation_key_delete_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Animation key delete failed",MB_OK|MB_ICONERROR);return false;}};playbackScalarEditorHandler=[&](const PlaybackScalarEditCandidate&edit,size_t){try{const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){return staged.setScalarFloat(edit.element,edit.attribute,edit.value);},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();std::cout<<"scalar_editor_action_applied="<<edit.element<<":"<<edit.attribute<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"scalar_editor_action_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Scalar edit failed",MB_OK|MB_ICONERROR);return false;}};playbackElementRenameDialog=[&](HWND parent,uint32_t element){showElementRenameDialogCandidate(parent,editorDocument->graph(),element,[](uint32_t id,std::string name){return queuePlaybackElementRenameCandidate({id,std::move(name)});});};playbackElementRenameHandler=[&](const PlaybackElementRenameCandidate&edit,size_t){try{const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){return staged.renameElement(edit.element,edit.name);},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();if(changed){auto&shell=sfmEditorShellCandidate;for(auto&row:shell.rows)if(row.index==edit.element){row.name=editorDocument->graph().strings.at(editorDocument->graph().elements.at(edit.element).name);break;}refreshSfmEditorRowsCandidate();selectSfmEditorElementCandidate();}std::cout<<"element_rename_applied="<<edit.element<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"element_rename_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Element rename failed",MB_OK|MB_ICONERROR);return false;}};playbackTrackGroupEditHandler=[&](const PlaybackTrackGroupEditCandidate&edit,size_t){try{const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){bool applied=staged.setBooleanAttribute(edit.element,"visible",edit.visible);return staged.renameElement(edit.element,edit.name)||applied;},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();if(changed)setSfmEditorElementRowsCandidate(buildSfmEditorElementRowsCandidate(editorDocument->graph(),true),editorDocument->graph().elements.size());std::cout<<"track_group_edit_applied="<<edit.element<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"track_group_edit_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Track group edit failed",MB_OK|MB_ICONERROR);return false;}};playbackDeleteEmptyDagHandler=[&](uint32_t element,size_t){try{uint32_t parent=0xffffffffu;const auto&beforeGraph=editorDocument->graph();for(uint32_t i=0;i<beforeGraph.elements.size()&&parent==0xffffffffu;++i)for(const auto&attribute:beforeGraph.elements[i].attributes)if(beforeGraph.strings.at(attribute.name)=="children"&&attribute.type==15)for(const auto&value:attribute.values)if(value.reference==element){parent=i;break;}const bool changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){return staged.deleteEmptyDag(element);},[&](const Graph&graph){frozenSceneOwner->replaceSession(Graph(graph),sessionRenderRootCandidate(graph));});playbackDocumentDirty=editorDocument->dirty();if(changed){auto&shell=sfmEditorShellCandidate;if(parent!=0xffffffffu&&parent>element)--parent;setSfmEditorElementRowsCandidate(buildSfmEditorElementRowsCandidate(editorDocument->graph(),true),editorDocument->graph().elements.size());if(parent!=0xffffffffu){shell.selectedElement=parent;selectSfmEditorElementCandidate();}}std::cout<<"empty_dag_delete_applied="<<element<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<"\n";return changed;}catch(const std::exception&e){std::cout<<"empty_dag_delete_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Delete Empty Dag failed",MB_OK|MB_ICONERROR);return false;}};enablePlaybackEditorMenuCandidate(true);if(!sceneSessionFiles.empty())throw std::runtime_error("live editing conflicts with session sequence replacement");playbackEditorHandler=[&](PlaybackEditorActionCandidate action,size_t selected){try{if(action==PlaybackEditorActionCandidate::CancelExport){if(playbackNativeExportCandidate)playbackNativeExportCandidate->cancel();return false;}
if(action==PlaybackEditorActionCandidate::ExportShotFirstFrame){if(exportImageWindowCandidate)DestroyWindow(exportImageWindowCandidate);KillTimer(vulkanPlaybackState.window,2);if(vulkanPlaybackState.test&&GetEnvironmentVariableA("SFM64_DIAGNOSTIC_EXPORT_COMPLETE_TEST",nullptr,0)){playbackRenderSettingsCandidate.renderer=2;playbackRenderSettingsCandidate.samples=8;}if(vulkanPlaybackState.test&&GetEnvironmentVariableA("SFM64_DIAGNOSTIC_EXPORT_MENU_TEST",nullptr,0))playbackRenderSettingsCandidate.renderer=2;
 if(playbackNativeExportCandidate&&!playbackNativeExportCandidate->poll())throw std::runtime_error("An export is already running");
 RetainedFilmTrackCandidate track(editorDocument->graph(),sessionRenderRootCandidate(editorDocument->graph()));auto shot=track.select(sceneTicks.at(selected));if(!shot)throw std::runtime_error("No shot at the selected frame");
 ExportConfigurationCandidate configuration;configuration.python=L"C:\\Users\\wigwo\\.cache\\codex-runtimes\\codex-primary-runtime\\dependencies\\python\\python.exe";configuration.backend="work/sfm_export_backend_candidate.py";configuration.blender=L"C:\\Program Files\\Blender Foundation\\Blender 5.2\\blender.exe";configuration.sfm=L"F:\\SteamLibrary\\steamapps\\common\\SourceFilmmaker\\game";configuration.converterSnapshot="work/cv/65e1f239";configuration.cyclesSchema="outputs/cycles-worker/dynamic-enum-result.json";configuration.requestRoot="work/ne";
 auto owner=std::atomic_load(&objLaunchSceneCandidate);auto name=editorDocument->graph().strings.at(editorDocument->graph().elements.at(shot->clip).name);
 auto request=std::make_unique<NativeExportRequestCandidate>(configuration,playbackRenderSettingsCandidate,[&](const std::filesystem::path&path){editorDocument->captureExportSnapshot(path.string().c_str(),[&](Graph&copy){studioEmbedObjSessionCandidate(copy,owner);if(readRenderSettingsCandidate(copy)||!sameRenderSettingsCandidate(playbackRenderSettingsCandidate,PlaybackRenderSettingsCandidate{}))embedRenderSettingsCandidate(copy,playbackRenderSettingsCandidate);});},name,playbackDocumentRevisionCandidate);
 std::cout<<"native_export_started="<<request->folder().string()<<" selected_shot="<<name<<" first_frame=1 dirty="<<editorDocument->dirty()<<" embedded_obj="<<bool(owner)<<"\n";playbackNativeExportCandidate=std::move(request);return false;
}if(action==PlaybackEditorActionCandidate::ObjSaveSnapshot||action==PlaybackEditorActionCandidate::ObjLoadSnapshot){bool saving=action==PlaybackEditorActionCandidate::ObjSaveSnapshot;auto imported=std::atomic_load(&objLaunchSceneCandidate);if(saving&&!imported)throw std::runtime_error("No imported OBJ model to save");char path[32768]{};if(vulkanPlaybackState.test){auto n=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_SNAPSHOT_PATH",path,sizeof(path));if(!n||n>=sizeof(path))throw std::runtime_error("OBJ snapshot test path missing");}else{OPENFILENAMEA dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=vulkanPlaybackState.window;dialog.lpstrFilter="SFM64 imported model (*.sfmobj)\0*.sfmobj\0\0";dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);dialog.lpstrDefExt="sfmobj";dialog.lpstrTitle=saving?"Save imported model snapshot":"Load imported model snapshot";dialog.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(saving?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);auto selectedPath=saving?GetSaveFileNameA(&dialog):GetOpenFileNameA(&dialog);if(!selectedPath){if(CommDlgExtendedError())throw std::runtime_error("OBJ snapshot dialog failed");return false;}}if(saving){studioSaveObjSnapshotCandidate(*imported,std::filesystem::path(path));std::cout<<"obj_snapshot_saved=1 embedded_geometry_and_textures=1\n";return false;}auto replacement=studioLoadObjSnapshotCandidate(std::filesystem::path(path));commitObjEditorCandidate(std::move(replacement));std::cout<<"obj_snapshot_loaded=1\n";return true;}if(action==PlaybackEditorActionCandidate::ObjUndo||action==PlaybackEditorActionCandidate::ObjRedo){bool changed=action==PlaybackEditorActionCandidate::ObjUndo?undoObjEditorCandidate():redoObjEditorCandidate();std::cout<<"obj_history_editor_action_applied changed="<<changed<<" undo="<<objUndoHistoryCandidate.size()<<" redo="<<objRedoHistoryCandidate.size()<<"\n";return changed;}if(action==PlaybackEditorActionCandidate::ObjTexture){auto imported=std::atomic_load(&objLaunchSceneCandidate);if(!imported)throw std::runtime_error("No imported OBJ model for PNG assignment");size_t slot=0;char path[32768]{};if(vulkanPlaybackState.test){auto suffix=std::to_string(vulkanPlaybackState.testStep-1);char name[32768]{};auto nameLength=GetEnvironmentVariableA(("SFM64_DIAGNOSTIC_OBJ_TEXTURE_MATERIAL_"+suffix).c_str(),name,sizeof(name));if(!nameLength||nameLength>=sizeof(name))throw std::runtime_error("OBJ texture test material missing");const auto& names=imported->mesh().materials;auto found=std::find(names.begin(),names.end(),name);if(found==names.end())throw std::runtime_error("OBJ texture material does not exist");slot=size_t(found-names.begin());auto length=GetEnvironmentVariableA(("SFM64_DIAGNOSTIC_OBJ_TEXTURE_PATH_"+suffix).c_str(),path,sizeof(path));if(!length){std::cout<<"obj_texture_editor_cancelled=1\n";return false;}if(length>=sizeof(path))throw std::runtime_error("OBJ texture test path too long");}else{const auto& names=imported->mesh().materials;if(names.empty()||names.size()>32000)throw std::runtime_error("OBJ material count outside picker limit");auto menu=CreatePopupMenu();if(!menu)throw std::runtime_error("OBJ material picker creation failed");struct MenuOwner{HMENU menu;~MenuOwner(){DestroyMenu(menu);}} menuOwner{menu};for(size_t i=0;i<names.size();++i){std::string label=names[i].empty()?"(unnamed material)":names[i];for(size_t at=0;(at=label.find('&',at))!=std::string::npos;at+=2)label.insert(at,1,'&');if(!AppendMenuA(menu,MF_STRING,UINT_PTR(i+1),label.c_str()))throw std::runtime_error("OBJ material picker entry failed");}POINT point{};GetCursorPos(&point);auto selectedSlot=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,point.x,point.y,0,vulkanPlaybackState.window,nullptr);if(!selectedSlot)return false;slot=size_t(selectedSlot-1);OPENFILENAMEA dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=vulkanPlaybackState.window;dialog.lpstrFilter="PNG textures (*.png)\0*.png\0\0";dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);dialog.lpstrTitle="Assign or replace imported material PNG";dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameA(&dialog)){if(CommDlgExtendedError())throw std::runtime_error("PNG texture dialog failed");std::cout<<"obj_texture_editor_cancelled=1\n";return false;}}auto replacement=imported->withTexture(slot,studioReadPngCandidate(std::filesystem::path(path)));commitObjEditorCandidate(std::move(replacement));std::cout<<"obj_texture_editor_action_applied slot="<<slot<<" persistence=unfinished\n";return true;}if(action==PlaybackEditorActionCandidate::ObjImport){char path[32768]{};if(vulkanPlaybackState.test){auto length=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_IMPORT_PATH",path,sizeof(path));if(!length){std::cout<<"obj_import_editor_cancelled=1\n";return false;}if(length>=sizeof(path))throw std::runtime_error("OBJ import test path too long");}else{OPENFILENAMEA dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=vulkanPlaybackState.window;dialog.lpstrFilter="OBJ models (*.obj)\0*.obj\0\0";dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);dialog.lpstrTitle="Import OBJ model (replaces current import)";dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameA(&dialog)){if(CommDlgExtendedError())throw std::runtime_error("OBJ import dialog failed");std::cout<<"obj_import_editor_cancelled=1\n";return false;}}std::ifstream stream(std::filesystem::path(path),std::ios::binary);if(!stream)throw std::runtime_error("Cannot open OBJ model");auto model=studioReadObjCandidate(stream);std::shared_ptr<const RetainedObjSceneCandidate>replacement=std::make_shared<RetainedObjSceneCandidate>(model);if(replacement->mesh().indices.empty())throw std::runtime_error("OBJ model has no renderable faces");auto vertices=replacement->mesh().vertices.size();commitObjEditorCandidate(std::move(replacement));std::cout<<"obj_import_editor_action_applied vertices="<<vertices<<" persistence=unfinished\n";return true;}if(action==PlaybackEditorActionCandidate::ObjHalfScale||action==PlaybackEditorActionCandidate::ObjDoubleScale||action==PlaybackEditorActionCandidate::ObjResetScale){auto imported=std::atomic_load(&objLaunchSceneCandidate);if(!imported)throw std::runtime_error("No imported OBJ model to scale");float factor=action==PlaybackEditorActionCandidate::ObjResetScale?1:imported->scale()*(action==PlaybackEditorActionCandidate::ObjHalfScale?.5f:2.0f);auto replacement=imported->withScale(factor);commitObjEditorCandidate(std::move(replacement));std::cout<<"obj_scale_editor_action_applied factor="<<factor<<" persistence=unfinished\n";return true;}if(action==PlaybackEditorActionCandidate::AddBookmarkAtPlayhead){if(selected>=sceneTicks.size())throw std::runtime_error("bookmark playhead outside session timeline");const bool changed=addBookmarkAtPlayheadCandidate(*editorDocument,sceneTicks.at(selected),[&](const Graph&graph,uint32_t root){frozenSceneOwner->replaceSession(Graph(graph),root);});playbackDocumentDirty=editorDocument->dirty();if(changed)setSfmEditorElementRowsCandidate(buildSfmEditorElementRowsCandidate(editorDocument->graph(),true),editorDocument->graph().elements.size());std::cout<<"bookmark_editor_action_applied changed="<<changed<<" dirty="<<playbackDocumentDirty<<" frame="<<selected<<"\n";return changed;}if(action==PlaybackEditorActionCandidate::TrackGroupVisibility){auto edits=showTrackGroupVisibilityDialogCandidate(vulkanPlaybackState.window,editorDocument->graph());for(const auto&edit:edits)if(!queuePlaybackTrackGroupEditCandidate({edit.element,edit.visible,edit.name}))throw std::runtime_error("track group edit queue is full or unavailable");return false;}if(action==PlaybackEditorActionCandidate::FloatKeys){showFloatKeyDialogCandidate(vulkanPlaybackState.window,editorDocument->graph());return false;}if(action==PlaybackEditorActionCandidate::ScalarProperties){const auto selectedElements=sfmEditorShellCandidate.selectedElements;showScalarPropertyDialogCandidate(vulkanPlaybackState.window,editorDocument->graph(),selectedElements);return false;}bool changed=false;const auto priorElementCount=editorDocument->graph().elements.size();if(action==PlaybackEditorActionCandidate::SaveAs||action==PlaybackEditorActionCandidate::Save){char path[32768]{};bool selected=false;const bool saveAs=action==PlaybackEditorActionCandidate::SaveAs;if(vulkanPlaybackState.test){auto length=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_EDITOR_SAVE_PATH",path,sizeof(path));if(length>=sizeof(path))throw std::runtime_error("editor save test path too long");if(length)selected=true;else throw std::runtime_error("editor save copy test path missing");}else{OPENFILENAMEA dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=vulkanPlaybackState.window;dialog.lpstrFilter="SFM sessions (*.dmx)\0*.dmx\0\0";dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);dialog.lpstrDefExt="dmx";dialog.lpstrTitle=saveAs?"Save Session Copy As (choose a new filename; existing files are never replaced)":"Save Session Copy (choose a new filename; existing files are never replaced)";dialog.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;selected=GetSaveFileNameA(&dialog)!=FALSE;if(!selected&&CommDlgExtendedError())throw std::runtime_error("editor save dialog failed");}if(!selected)return false;auto savedOwner=std::atomic_load(&objLaunchSceneCandidate);if(!editorDocument->saveCopy(path,[&](Graph&output){studioEmbedObjSessionCandidate(output,savedOwner);if(readRenderSettingsCandidate(output)||!sameRenderSettingsCandidate(playbackRenderSettingsCandidate,PlaybackRenderSettingsCandidate{}))embedRenderSettingsCandidate(output,playbackRenderSettingsCandidate);}))return false;playbackSessionPathCandidate=path;objSavedSessionOwnerCandidate=std::move(savedOwner);playbackSavedRenderSettingsCandidate=playbackRenderSettingsCandidate;playbackDocumentDirty=editorDocument->dirty();std::cout<<"editor_session_saved="<<path<<"\n";}else changed=editorDocument->transact([&](SessionTimelineDocumentCandidate&staged){if(action==PlaybackEditorActionCandidate::TrimStart){const auto selectedClip=sfmEditorShellCandidate.selectedTimelineClip;if(selectedClip!=UINT32_MAX){auto root=sessionRenderRootCandidate(staged.graph());auto frameRefs=hierarchyRefs(staged.graph(),staged.graph().elements.at(root),"timeFrame",1);if(frameRefs.size()!=1)throw std::runtime_error("session root time frame missing");AnimationTimeFrame rootFrame(staged.graph(),staged.graph().elements.at(frameRefs.front()));staged.trimClipStart(selectedClip,rootFrame.childTime(sceneTicks.at(selected),false));return true;}RetainedFilmTrackCandidate track(staged.graph(),sessionRenderRootCandidate(staged.graph()));auto shot=track.select(sceneTicks.at(selected));if(!shot)throw std::runtime_error("no film clip at playhead");staged.trimClipStart(shot->clip,shot->parentTick);return true;}if(action==PlaybackEditorActionCandidate::TrimEnd){const auto selectedClip=sfmEditorShellCandidate.selectedTimelineClip;if(selectedClip!=UINT32_MAX){auto root=sessionRenderRootCandidate(staged.graph());auto frameRefs=hierarchyRefs(staged.graph(),staged.graph().elements.at(root),"timeFrame",1);if(frameRefs.size()!=1)throw std::runtime_error("session root time frame missing");AnimationTimeFrame rootFrame(staged.graph(),staged.graph().elements.at(frameRefs.front()));const int32_t tick=rootFrame.childTime(sceneTicks.at(selected),false);if(tick==INT32_MAX)throw std::runtime_error("trim end overflow");return staged.trimClipEnd(selectedClip,tick+1);}RetainedFilmTrackCandidate track(staged.graph(),sessionRenderRootCandidate(staged.graph()));auto shot=track.select(sceneTicks.at(selected));if(!shot)throw std::runtime_error("no film clip at playhead");if(shot->parentTick==INT32_MAX)throw std::runtime_error("trim end overflow");return staged.trimClipEnd(shot->clip,shot->parentTick+1);}if(action==PlaybackEditorActionCandidate::MoveTrackClip){const auto clip=sfmEditorShellCandidate.selectedTimelineClip;const auto moveFrame=sfmEditorShellCandidate.pendingTimelineClipMoveStartFrame;if(clip==UINT32_MAX||moveFrame==SIZE_MAX||moveFrame>=sceneTicks.size())throw std::runtime_error("no valid timeline clip move is pending");auto root=sessionRenderRootCandidate(staged.graph());auto frameRefs=hierarchyRefs(staged.graph(),staged.graph().elements.at(root),"timeFrame",1);if(frameRefs.size()!=1)throw std::runtime_error("session root time frame missing");AnimationTimeFrame rootFrame(staged.graph(),staged.graph().elements.at(frameRefs.front()));return staged.moveTrackClip(clip,rootFrame.childTime(sceneTicks.at(moveFrame),false));}if(action==PlaybackEditorActionCandidate::DuplicateTrackClip){const auto clip=sfmEditorShellCandidate.selectedTimelineClip;if(clip==UINT32_MAX||selected>=sceneTicks.size())throw std::runtime_error("no selected timeline clip or playhead for duplication");auto root=sessionRenderRootCandidate(staged.graph());auto frameRefs=hierarchyRefs(staged.graph(),staged.graph().elements.at(root),"timeFrame",1);if(frameRefs.size()!=1)throw std::runtime_error("session root time frame missing");AnimationTimeFrame rootFrame(staged.graph(),staged.graph().elements.at(frameRefs.front()));return staged.duplicateTrackClipAt(clip,rootFrame.childTime(sceneTicks.at(selected),false));}if(action==PlaybackEditorActionCandidate::DeleteTrackClip){const auto clip=sfmEditorShellCandidate.selectedTimelineClip;if(clip==UINT32_MAX)throw std::runtime_error("no timeline clip selected for deletion");return staged.removeTrackClip(clip);}if(action==PlaybackEditorActionCandidate::Undo)return staged.undo()!=0;return staged.redo()!=0;},[&](const Graph&graph){auto root=sessionRenderRootCandidate(graph);std::vector<SfmEditorTimelineSegmentCandidate>segments;std::vector<SfmEditorTimelineLaneCandidate>lanes;if(action==PlaybackEditorActionCandidate::TrimStart||action==PlaybackEditorActionCandidate::TrimEnd||action==PlaybackEditorActionCandidate::DeleteTrackClip||action==PlaybackEditorActionCandidate::MoveTrackClip||action==PlaybackEditorActionCandidate::DuplicateTrackClip||action==PlaybackEditorActionCandidate::Undo||action==PlaybackEditorActionCandidate::Redo){auto frames=sessionTimelineFramesCandidate(graph,root);segments=sessionTimelineLaneCandidate(graph,root,frames);lanes=sessionTimelineTrackLanesCandidate(graph,root,frames);}frozenSceneOwner->replaceSession(Graph(graph),root);if(action==PlaybackEditorActionCandidate::TrimStart||action==PlaybackEditorActionCandidate::TrimEnd||action==PlaybackEditorActionCandidate::DeleteTrackClip||action==PlaybackEditorActionCandidate::MoveTrackClip||action==PlaybackEditorActionCandidate::DuplicateTrackClip||action==PlaybackEditorActionCandidate::Undo||action==PlaybackEditorActionCandidate::Redo){setSfmEditorTimelineSegmentsCandidate(std::move(segments));setSfmEditorTimelineLanesCandidate(std::move(lanes));}});playbackDocumentDirty=editorDocument->dirty();if(changed&&editorDocument->graph().elements.size()!=priorElementCount)setSfmEditorElementRowsCandidate(buildSfmEditorElementRowsCandidate(editorDocument->graph(),true),editorDocument->graph().elements.size());std::cout<<"editor_action_applied="<<int(action)<<" changed="<<changed<<" dirty="<<playbackDocumentDirty<<" frame="<<selected<<" GPU_preceding_frame=completed\n";return changed;}catch(const std::exception&e){std::cout<<"editor_action_rejected="<<e.what()<<"\n";if(vulkanPlaybackState.interactive)MessageBoxA(vulkanPlaybackState.window,e.what(),"Session edit failed",MB_OK|MB_ICONERROR);return false;}};}
 const bool movieOutput=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_OUTPUT",nullptr,0)!=0;const uint32_t initialOutputWidth=outputWidth,initialOutputHeight=outputHeight;std::future<PreparedDrawFrameCandidate>nextPreparedFrame;std::future<std::pair<PreparedSessionSceneCandidate,double>>nextPreparedScene;std::string preparedSessionFile=sceneSessionFiles.empty()?std::string{}:sceneSessionFiles.front();auto selectSceneSession=[&](size_t frame){if(!sceneSessionFiles.empty()&&sceneSessionFiles.at(frame)!=preparedSessionFile){auto graph=loadGraph(sceneSessionFiles.at(frame).c_str());auto root=sessionRenderRootCandidate(graph,explicitSceneRoot);frozenSceneOwner->replaceSession(std::move(graph),root);preparedSessionFile=sceneSessionFiles.at(frame);}};
 auto prepareScene=[&](size_t frame,std::optional<int32_t> sampleTick={},const SessionCameraSamplePointsCandidate* points=nullptr) {
  auto start=FrameClock::now();
  selectSceneSession(frame);
  auto scene=sampleTick?frozenSceneOwner->sampleShutter(sceneTicks.at(frame),*sampleTick,initialOutputWidth,initialOutputHeight,movieOutput,points):timelineBlanks?frozenSceneOwner->sampleTimelineOutput(sceneTicks.at(frame),initialOutputWidth,initialOutputHeight,movieOutput):movieOutput?frozenSceneOwner->sampleMovie(sceneTicks.at(frame)):selectNextFrame?frozenSceneOwner->samplePlayback(sceneTicks.at(frame),initialOutputWidth,initialOutputHeight):frozenSceneOwner->sample(sceneTicks.at(frame),initialOutputWidth,initialOutputHeight);double elapsed=frameMs(start,FrameClock::now());return std::make_pair(std::move(scene),elapsed);};size_t preparationTasks=0,materialUploadBatches=0,geometryAllocations=1,renderTargetAllocations=1;
 bool prefetchFrames=true;char prefetchText[8]{};auto prefetchSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_FRAME_PREFETCH",prefetchText,sizeof(prefetchText));if(prefetchSize){if(prefetchSize!=1||(prefetchText[0]!='0'&&prefetchText[0]!='1'))throw std::runtime_error("invalid frame prefetch mode");prefetchFrames=prefetchText[0]=='1';}
 bool captureFrames=true;char captureText[8]{};auto captureSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_CAPTURE_FRAMES",captureText,sizeof(captureText));if(captureSize){if(captureSize!=1||(captureText[0]!='0'&&captureText[0]!='1'))throw std::runtime_error("invalid frame capture mode");captureFrames=captureText[0]=='1';}if(!captureFrames&&(!presentImage||blendMode))throw std::runtime_error("GPU-only mode requires presentation and no pixel diagnostic");size_t readbackCopies=0;
 bool asyncOutput=true;char outputModeText[8]{};auto outputModeSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_ASYNC_OUTPUT",outputModeText,sizeof(outputModeText));if(outputModeSize){if(outputModeSize!=1||(outputModeText[0]!='0'&&outputModeText[0]!='1'))throw std::runtime_error("invalid async output mode");asyncOutput=outputModeText[0]=='1';}std::unique_ptr<BoundedFrameWriterCandidate>frameWriter;if(captureFrames&&hasFrameInputs&&asyncOutput)frameWriter=std::make_unique<BoundedFrameWriterCandidate>();size_t asyncWrites=0;
 char outputDirectoryText[32768]{};auto outputDirectorySize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OUTPUT_DIRECTORY",outputDirectoryText,sizeof(outputDirectoryText));if(outputDirectorySize>=sizeof(outputDirectoryText))throw std::runtime_error("output directory length");std::filesystem::path outputDirectory=outputDirectorySize?outputDirectoryText:"outputs";if(captureFrames&&!std::filesystem::is_directory(outputDirectory))throw std::runtime_error("output directory must exist");
 VkPhysicalDeviceMemoryProperties properties{};getProperties(gpu,&properties);std::vector<VkBuffer>buffers;std::vector<VkDeviceMemory>memories;std::unique_ptr<VulkanOffscreenTargetCandidate>offscreenTarget;std::unique_ptr<VulkanViewportOutputCopyCandidate>viewportOutput;VkImage image=VK_NULL_HANDLE,depthImage=VK_NULL_HANDLE;VkImageView view=VK_NULL_HANDLE,depthView=VK_NULL_HANDLE;VkFramebuffer framebuffer=VK_NULL_HANDLE;VkCommandPool pool=VK_NULL_HANDLE;bool pending=false;VkFence frameFence=VK_NULL_HANDLE;size_t submissionFenceWaits=0;
 char maskOption[8]{};auto maskLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_MASK_UPLOAD_TEST",maskOption,sizeof(maskOption));if(maskLength&&(maskLength!=1||maskOption[0]!='1'))throw std::runtime_error("mask upload test option");bool maskUploadTest=maskLength!=0;char selfIllumOption[8]{};auto selfIllumLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SELFILLUM_TEST",selfIllumOption,sizeof(selfIllumOption));if(selfIllumLength&&(selfIllumLength!=1||selfIllumOption[0]!='1'))throw std::runtime_error("selfillum test option");bool selfIllumTest=selfIllumLength!=0;char outputOption[8]{};auto outputLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OUTPUT_SRGB_TEST",outputOption,sizeof(outputOption));if(outputLength&&(outputLength!=1||outputOption[0]!='1'))throw std::runtime_error("output sRGB test option");bool outputSrgbTest=outputLength!=0||twoTextureTest;if(outputSrgbTest&&!selfIllumTest&&!twoTextureTest)throw std::runtime_error("output sRGB diagnostic requires candidate shader");if(outputSrgbTest)std::cout<<"output_attachment_encoding=srgb alpha_encoding=linear\n";char srgbOption[8]{};auto srgbLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_BASE_SRGB_TEST",srgbOption,sizeof(srgbOption));if(srgbLength&&(srgbLength!=1||srgbOption[0]!='1'))throw std::runtime_error("base sRGB test option");bool baseSrgbTest=srgbLength!=0;char materialColorOption[8]{};auto materialColorLength=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_MATERIAL_COLOR_TEST",materialColorOption,sizeof(materialColorOption));if(materialColorLength&&(materialColorLength!=1||materialColorOption[0]!='1'))throw std::runtime_error("material color test option");bool materialColorTest=materialColorLength!=0;if(materialColorTest&&(!selfIllumTest||baseSrgbTest))throw std::runtime_error("material color diagnostic requires candidate shader and no global base override");if(materialColorTest)std::cout<<"base_texture_sampling=material_metadata mask_sampling=unorm output_policy=explicit_diagnostic\n";if(baseSrgbTest&&!selfIllumTest)throw std::runtime_error("base sRGB diagnostic requires candidate shader");if(baseSrgbTest)std::cout<<"base_texture_sampling=srgb mask_sampling=unorm output_encoding=unorm_candidate\n";if(selfIllumTest&&(!maskUploadTest||blendMode==6))throw std::runtime_error("selfillum test requires mask resources and prepared material draw path");if(selfIllumTest)std::cout<<"selfillum_shader_candidate=active rounding=explicit_nearest source_lighting_parity=unverified color_space_parity=unverified\n";
 char shadowDrawText[8]{};auto shadowDrawSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_DRAW_TEST",shadowDrawText,sizeof(shadowDrawText));if(shadowDrawSize&&(shadowDrawSize!=1||shadowDrawText[0]!='1'))throw std::runtime_error("shadow draw option");bool shadowDrawTest=shadowDrawSize!=0;
 if(shadowDrawTest&&(!lightPipeline||!frozenScene||!GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_SHADOW_TEST",nullptr,0)))throw std::runtime_error("shadow draw requires scene light depth pass");
 SourceShadowSettingsCandidate shadowSettings;char shadowResolutionText[32]{};auto shadowResolutionSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_RESOLUTION",shadowResolutionText,sizeof(shadowResolutionText));if(shadowResolutionSize){if(shadowResolutionSize>=sizeof(shadowResolutionText))throw std::runtime_error("shadow resolution option length");shadowSettings.setResolution(parseSourceShadowResolutionCandidate(std::string_view(shadowResolutionText,shadowResolutionSize)));}const uint32_t initialShadowResolution=shadowSettings.resolution;
 std::vector<uint32_t>frameShadowEnabled;
 std::unique_ptr<VulkanShadowMapsCandidate>frameShadowMaps;
 std::unique_ptr<VulkanShadowComparisonSamplerCandidate>frameShadowSampler;if(shadowDrawTest)frameShadowSampler=std::make_unique<VulkanShadowComparisonSamplerCandidate>(library,dev);
 struct LightOwners{
  std::vector<uint32_t>records;std::vector<std::tuple<std::filesystem::path,uint32_t,uint32_t>>textureKeys;
  std::vector<VkImageView>baseViews;std::vector<VkDescriptorSet>baseSets;VkSampler sampler{};
  std::unique_ptr<VulkanProjectedLightBufferCandidate>buffer;
  std::unique_ptr<VulkanMaterialImagesCandidate>gobo;
  std::unique_ptr<VulkanProjectedLightDescriptorsCandidate>descriptors;
 };
 std::vector<std::unique_ptr<LightOwners>>lightOwners;
 std::map<VkDescriptorSet,std::vector<VkDescriptorSet>>lightSets;
 ProjectedLightTextureInputsCandidate frameLightTextures;
 auto rebuildLightResources=[&](LightOwners&owner,const std::vector<SceneProjectedLightInputCandidate>&lights){
  if(pending)throw std::runtime_error("light resource rebuild while submission pending");
  // Build replacements before retiring the previous set. Both generations are idle here.
  auto replacement=std::make_unique<LightOwners>();replacement->baseViews=owner.baseViews;replacement->baseSets=owner.baseSets;replacement->sampler=owner.sampler;
  if(!lights.empty()){
   if(lights.size()>UINT32_MAX||lights.size()>SIZE_MAX/28)throw std::runtime_error("light record count overflow");
   replacement->records.resize(lights.size()*28);
   for(size_t l=0;l<lights.size();++l){
    if(!lights[l].texture.image)throw std::runtime_error("light gobo image missing");

    std::memcpy(replacement->records.data()+28*l,&lights[l].constants,112);
   }
   replacement->buffer=std::make_unique<VulkanProjectedLightBufferCandidate>(library,dev);
   replacement->buffer->create(gpu,replacement->records.data(),replacement->records.size()*4);
   if(lights.size()==256)testVulkanLightShaderRecordsCandidate(library,dev,gpu,family,replacement->records);
   std::vector<ModelRenderMaterialCandidate>goboMaterials;std::vector<size_t>goboIndices;
   std::map<std::tuple<std::filesystem::path,uint32_t,uint32_t>,size_t>uniqueGobos;
   for(const auto&light:lights){auto key=std::make_tuple(light.texture.path,light.texture.frame,light.texture.mip);replacement->textureKeys.push_back(key);auto found=uniqueGobos.find(key);if(found==uniqueGobos.end()){size_t index=goboMaterials.size();ModelRenderMaterialCandidate material;material.image=*light.texture.image;goboMaterials.push_back(std::move(material));found=uniqueGobos.emplace(key,index).first;}goboIndices.push_back(found->second);}
   replacement->gobo=std::make_unique<VulkanMaterialImagesCandidate>(library,dev,gpu);
   replacement->gobo->createFrom(goboMaterials.size(),[&](size_t n)->const ModelRenderMaterialCandidate&{return goboMaterials.at(n);},materialLayout,false,false,false,VK_IMAGE_USAGE_TRANSFER_SRC_BIT,true,hdr2Enabled);
   for(size_t n=0;n<goboMaterials.size();++n)testVulkanGoboUploadReadbackCandidate(library,dev,gpu,family,*replacement->gobo,goboMaterials[n].image,n,n==0);
   std::vector<VkImageView>gobos;for(auto index:goboIndices)gobos.push_back(replacement->gobo->entries.at(index).view);
   std::cout<<"projected_light_gobo_resources="<<goboMaterials.size()<<" lights="<<lights.size()<<" distinct_views="<<uniqueGobos.size()<<"\n";
   replacement->descriptors=std::make_unique<VulkanProjectedLightDescriptorsCandidate>(library,dev);
   if(shadowDrawTest&&(!frameShadowMaps||frameShadowMaps->layers!=lights.size())){auto maps=std::make_unique<VulkanShadowMapsCandidate>(library,dev);maps->create(gpu,shadowSettings.resolution,uint32_t(lights.size()));frameShadowMaps=std::move(maps);}
   replacement->descriptors->create(replacement->baseViews,gobos,replacement->sampler,replacement->buffer->descriptor(),shadowDrawTest?frameShadowMaps->arrayView:VK_NULL_HANDLE,shadowDrawTest?frameShadowSampler->sampler:VK_NULL_HANDLE);
  }
  owner.descriptors.reset();owner.gobo.reset();owner.buffer.reset();
  owner.records=std::move(replacement->records);owner.textureKeys=std::move(replacement->textureKeys);
  owner.buffer=std::move(replacement->buffer);owner.gobo=std::move(replacement->gobo);owner.descriptors=std::move(replacement->descriptors);
 };
 auto linkLightSets=[&](const LightOwners&owner){for(size_t m=0;m<owner.baseSets.size();++m){std::vector<VkDescriptorSet>sets;if(owner.descriptors)for(size_t l=0;l<owner.descriptors->lights;++l)sets.push_back(owner.descriptors->at(m,l));lightSets[owner.baseSets[m]]=std::move(sets);}};

 RetainedSceneMaterialGpuCacheCandidate<VulkanPreparedModelImagesCandidate>materialCache([&](const ModelRenderInputsCandidate&input){auto images=std::make_unique<VulkanPreparedModelImagesCandidate>(library,dev,gpu);images->create(input.materials,materialLayout,maskUploadTest,baseSrgbTest||twoTextureTest,materialColorTest||hdr2Enabled,compressionBcEnabled,samplingFeatures,hdr2Enabled);std::cout<<"prepared_texture_material_bindings="<<images->preparedTextures<<" lightwarp_bindings="<<images->lightwarpBindingCount()<<" logical_BC_enabled="<<compressionBcEnabled<<"\n";if(GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_DESCRIPTOR_TEST",nullptr,0)){char option[8]{};auto size=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_DESCRIPTOR_TEST",option,sizeof(option));if(size!=1||option[0]!='1')throw std::runtime_error("invalid light descriptor test");std::vector<SessionRenderLightCandidate>snapshots;if(frozenScene){snapshots=frozenScene->lightSnapshots;std::cout<<"projected_light_snapshot_source=prepared_frame shot="<<frozenScene->shot<<"\n";}else{auto lightGraph=loadGraph("work/short-timeline-session.dmx");auto lightBinding=readFilmSceneRenderBindingCandidate(lightGraph,2470);GraphTransformHierarchy lightHierarchy(lightGraph);for(auto id:lightBinding.lights)snapshots.push_back(readSessionRenderLightCandidate(lightGraph,id,lightHierarchy));}ProjectedLightTextureInputsCandidate lightTextures;auto lightInputs=prepareSceneProjectedLightInputsCandidate(snapshots,lightTextures,{std::filesystem::path("F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/usermod")});auto retained=std::make_unique<LightOwners>();
 for(auto&e:images->entries){retained->baseViews.push_back(e.view);retained->baseSets.push_back(e.set);}retained->sampler=images->sampler;
 if(retained->baseViews.empty())throw std::runtime_error("light descriptor test materials empty");
 rebuildLightResources(*retained,lightInputs);
 if(lightInputs.size()==3){std::array<uint32_t,84>records{};std::copy(retained->records.begin(),retained->records.end(),records.begin());testVulkanLightShaderReadbackCandidate(library,dev,gpu,family,&records);std::cout<<"session_light_constants_gpu_readback=passed shot="<<(frozenScene?frozenScene->shot:2470)<<" lights=3 source_lighting=unverified\n";}
 std::set<VkDescriptorSet>unique;if(retained->descriptors)for(size_t m=0;m<retained->baseViews.size();++m)for(size_t l=0;l<lightInputs.size();++l)unique.insert(retained->descriptors->at(m,l));
 if(unique.size()!=retained->baseViews.size()*lightInputs.size())throw std::runtime_error("duplicate light descriptor handles");
 std::cout<<"light_descriptor_device_test=passed materials="<<retained->baseViews.size()<<" lights="<<lightInputs.size()<<" shader_draw=unverified\n";
 if(lightPipeline){linkLightSets(*retained);lightOwners.push_back(std::move(retained));}}
 if(maskUploadTest){if(images->maskEntries.size()!=input.materials.size())throw std::runtime_error("GPU mask coverage");std::cout<<"selfillum_mask_upload_resources="<<images->maskEntries.size()<<" sampled_by_shader="<<(selfIllumTest?1:0)<<"\n";}return images;});PreparedSceneGpuBridgeCandidate<VulkanPreparedModelImagesCandidate>sceneBridge(materialCache);VulkanMaterialImagesCandidate irisImages(library,dev,gpu);std::vector<size_t>irisMaterialIndices;
 std::unique_ptr<RetainedPreparationWorkerCandidate>preparationWorker;if(hasFrameInputs&&prefetchFrames&&!selectNextFrame)preparationWorker=std::make_unique<RetainedPreparationWorkerCandidate>();
 std::unique_ptr<VulkanEditorHdr2FrameCandidate>hdrFrame;
 if((aoFrontLength||aoMaskLength)&&(!hdr2Enabled||!frozenScene||!captureFrames))
  throw std::runtime_error("AO readback requires an HDR2 captured scene");
 if(hasRenderSamples&&(!hdr2Enabled||!frozenScene||!captureFrames||!aoShade||!aoSourceNoiseLength))
  throw std::runtime_error("Render sample diagnostic requires a captured HDR2 scene with Source AO shading");
 if(animatedShutter&&(!hasRenderSamples||sceneTicks.empty()))
  throw std::runtime_error("animated shutter requires retained session frames and refinement or an explicit sample count");
 if((sessionRefinement||renderSampleCount>1)&&(!aoJitterLength||aoSampleOrdinal!=0))
  throw std::runtime_error("Multiple render samples require the incoming AO state at sample zero");
 std::unique_ptr<VulkanRenderSampleAccumulatorCandidate> sampleAccumulator;
 std::array<VkBuffer,4> sampleScratch{};
 std::array<VkDeviceMemory,4> sampleMemory{};
 size_t sampleBytes=0;
 std::unique_ptr<VulkanAmbientOcclusionFrontCandidate> aoFront;
 std::unique_ptr<VulkanAmbientOcclusionMaskCandidate> aoMask;
 AmbientOcclusionViewCandidate aoView{};
 VkBuffer aoViewBuffer=VK_NULL_HANDLE,aoNoiseStaging=VK_NULL_HANDLE,aoMaskReadback=VK_NULL_HANDLE;
 VkDeviceMemory aoViewMemory=VK_NULL_HANDLE,aoNoiseMemory=VK_NULL_HANDLE,aoMaskMemory=VK_NULL_HANDLE;
 size_t aoMaskBytes=0;
 VkBuffer aoNormals=VK_NULL_HANDLE,aoFrontReadback=VK_NULL_HANDLE;
 VkDeviceMemory aoNormalMemory=VK_NULL_HANDLE,aoReadbackMemory=VK_NULL_HANDLE;
 size_t aoNormalCapacity=0,aoFrontBytes=0;
 auto cleanup=[&](){if(nextPreparedScene.valid())nextPreparedScene.wait();if(nextPreparedFrame.valid())nextPreparedFrame.wait();preparationWorker.reset();if(pending)idle(graphics);if(frameFence)destroyFence(dev,frameFence,nullptr);if(pool)destroyPool(dev,pool,nullptr);hdrFrame.reset();aoMask.reset();aoFront.reset();sampleAccumulator.reset();viewportOutput.reset();offscreenTarget.reset();for(auto b:buffers)destroyBuffer(dev,b,nullptr);for(auto m:memories)freeMemory(dev,m,nullptr);};
 auto memory=[&](const VkMemoryRequirements&req,VkMemoryPropertyFlags flags){uint32_t type=UINT32_MAX;for(uint32_t n=0;n<properties.memoryTypeCount;++n)if((req.memoryTypeBits&(uint32_t(1)<<n))&&(properties.memoryTypes[n].propertyFlags&flags)==flags){type=n;break;}if(type==UINT32_MAX)throw std::runtime_error("draw memory unavailable");VkMemoryAllocateInfo info{};info.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;info.allocationSize=req.size;info.memoryTypeIndex=type;VkDeviceMemory result=VK_NULL_HANDLE;check(allocateMemory(dev,&info,nullptr,&result));memories.push_back(result);return result;};
 auto buffer=[&](size_t size,VkBufferUsageFlags usage,const void*source,VkDeviceMemory&allocation){VkBufferCreateInfo info{};info.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;info.size=size;info.usage=usage;VkBuffer result=VK_NULL_HANDLE;check(createBuffer(dev,&info,nullptr,&result));buffers.push_back(result);VkMemoryRequirements req{};bufferRequirements(dev,result,&req);allocation=memory(req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);check(bindBuffer(dev,result,allocation,0));void*mapped=nullptr;check(map(dev,allocation,0,size,0,&mapped));if(source)std::memcpy(mapped,source,size);else std::memset(mapped,0xa5,size);unmap(dev,allocation);return result;};
 auto releaseBuffer=[&](VkBuffer oldBuffer,VkDeviceMemory oldMemory){destroyBuffer(dev,oldBuffer,nullptr);buffers.erase(std::remove(buffers.begin(),buffers.end(),oldBuffer),buffers.end());freeMemory(dev,oldMemory,nullptr);memories.erase(std::remove(memories.begin(),memories.end(),oldMemory),memories.end());};
 const auto sceneColorFormat=vulkanViewportSceneFormatCandidate(hdr2Enabled,outputSrgbTest,hasRenderSamples);
 const VkImageUsageFlags sampleTargetUsage=hasRenderSamples?VK_IMAGE_USAGE_TRANSFER_DST_BIT:0u;
 const auto attachColorConsumers=[&](){
  if(!hdr2Enabled)return;
  viewportOutput=std::make_unique<VulkanViewportOutputCopyCandidate>(library,dev,gpu,image,view,outputWidth,outputHeight);
  if(hasRenderSamples){
   sampleBytes=size_t(outputWidth)*outputHeight*16;
   for(size_t n=0;n<sampleScratch.size();++n){
    if(sampleScratch[n]) releaseBuffer(sampleScratch[n],sampleMemory[n]);
    const VkBufferUsageFlags storage=n<3?VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT:0u;
    sampleScratch[n]=buffer(sampleBytes,storage|VK_BUFFER_USAGE_TRANSFER_DST_BIT,nullptr,sampleMemory[n]);
   }
   sampleAccumulator=std::make_unique<VulkanRenderSampleAccumulatorCandidate>(
    library,dev,gpu,image,sampleScratch[0],std::array<VkBuffer,2>{sampleScratch[1],sampleScratch[2]},outputWidth,outputHeight);
  }
 };
 VkBuffer tangentBuffer=VK_NULL_HANDLE;VkDeviceMemory tangentMemory=VK_NULL_HANDLE;size_t tangentCapacity=0;
 try{VkFenceCreateInfo fenceInfo{};fenceInfo.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;check(createFence(dev,&fenceInfo,nullptr,&frameFence));struct MaterialAddress{size_t model;uint32_t material;};struct MaterialScene{std::vector<MaterialAddress>materials;}materialScene;for(size_t n=0;n<renderInputs.materials.size();++n){if(n>UINT32_MAX)throw std::runtime_error("scene material address overflow");materialScene.materials.push_back({0,uint32_t(n)});}struct SingleModelInputsView{const ModelRenderInputsCandidate&input;const ModelRenderInputsCandidate&at(size_t model)const{if(model)throw std::runtime_error("single model material address");return input;}}materialInputs{renderInputs};if(frozenScene)for(size_t n=0;n<materialScene.materials.size();++n){auto a=frozenScene->upload.materials[n];materialScene.materials[n]={a.model,a.material};}auto initialMaterialSets=frozenScene?materialCache.descriptors(materialScene,frozenScene->materialInputs):materialCache.descriptors(materialScene,materialInputs);if(initialMaterialSets.size()!=materialScene.materials.size())throw std::runtime_error("retained GPU descriptor coverage");std::cout<<"material_upload_addressing=scene slots="<<materialScene.materials.size()<<" models="<<(frozenScene?frozenScene->materialInputs.size():1)<<"\n";if(frozenScene){size_t copiedBytes=0;for(const auto&material:renderInputs.materials)copiedBytes+=material.image.rgba.size()+material.irisImage.rgba.size();if(copiedBytes)throw std::runtime_error("scene flattened texture copies remain");std::cout<<"scene_material_cache=per_model flattened_texture_bytes="<<copiedBytes<<"\n";}std::vector<ModelRenderMaterialCandidate>irisMaterials;for(size_t n=0;n<renderInputs.materials.size();++n){auto&iris=renderInputs.materials[n].irisImage;if(iris.rgba.empty())continue;ModelRenderMaterialCandidate material;material.image=iris;irisMaterialIndices.push_back(n);irisMaterials.push_back(std::move(material));}if(!irisMaterials.empty())irisImages.create(irisMaterials,materialLayout,maskUploadTest,baseSrgbTest,false,true);std::cout<<"iris_gpu_images="<<irisMaterials.size()<<" iris_shader_sampling=unfinished\n";buffers.reserve(3);memories.reserve(5);size_t vertexCapacity=std::max(sizeof(Vertex),vertices.size()*sizeof(Vertex)),indexCapacity=std::max(sizeof(uint32_t),indices.size()*sizeof(uint32_t));VkDeviceMemory vertexMemory,indexMemory,readbackMemory=VK_NULL_HANDLE;auto vertexBuffer=buffer(vertexCapacity,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices.empty()?nullptr:vertices.data(),vertexMemory);auto indexBuffer=buffer(indexCapacity,VK_BUFFER_USAGE_INDEX_BUFFER_BIT,indices.empty()?nullptr:indices.data(),indexMemory);VkBuffer readback=VK_NULL_HANDLE;if(captureFrames)readback=buffer(size_t(outputWidth)*outputHeight*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,nullptr,readbackMemory);
  offscreenTarget=std::make_unique<VulkanOffscreenTargetCandidate>(
   library,dev,gpu,pass,outputWidth,outputHeight,sceneColorFormat,sampleTargetUsage);
  image=offscreenTarget->color;depthImage=offscreenTarget->depth;view=offscreenTarget->colorView;
  depthView=offscreenTarget->depthView;framebuffer=offscreenTarget->framebuffer;
  attachColorConsumers();
  if(hdr2Enabled)std::cout<<"hdr2_output_copy=1 scene="<<(hasRenderSamples?"RGBA32_SFLOAT":"RGBA16_SFLOAT")
                          <<" capture=encoded_UNORM presentation=encoded_UNORM\n";
  VkCommandPoolCreateInfo poolInfo{};poolInfo.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;poolInfo.queueFamilyIndex=family;check(createPool(dev,&poolInfo,nullptr,&pool));VkCommandBufferAllocateInfo commandInfo{};commandInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;commandInfo.commandPool=pool;commandInfo.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;commandInfo.commandBufferCount=1;VkCommandBuffer command=VK_NULL_HANDLE;check(allocateCommand(dev,&commandInfo,&command));
 bool eyeCandidate=false;char eyeText[8]{};auto eyeSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_EYE_CANDIDATE",eyeText,sizeof(eyeText));if(eyeSize){if(eyeSize!=1||(eyeText[0]!='0'&&eyeText[0]!='1'))throw std::runtime_error("invalid eye candidate mode");eyeCandidate=eyeText[0]=='1';}if(eyeCandidate&&selfIllumTest)throw std::runtime_error("selfillum diagnostic does not support eye shader");if(eyeCandidate&&frozenScene)throw std::runtime_error("frozen multi-model eye shader integration unfinished");if(eyeCandidate&&(!eyePipeline||!eyeLayout))throw std::runtime_error("eye pipeline unavailable");std::vector<ModelEyeWorldCandidate>currentEyes;for(auto&eye:model.eyeballs)currentEyes.push_back(modelEyeWorldCandidate(eye,initialGlobals,initialPlacement));size_t eyeDraws=0;std::vector<bool>currentTranslucentMaterials;for(const auto&material:renderInputs.materials)currentTranslucentMaterials.push_back(material.translucent);std::vector<float>currentMaterialAlpha=frozenScene?frozenScene->materialAlpha:std::vector<float>(renderInputs.materials.size(),1.0f);bool modelVisible=!frozenScene||!frozenScene->upload.opaque.empty()||!frozenScene->upload.translucent.empty();size_t renderedFrameCount=0;auto advanceFrame=[&](size_t frame){auto next=selectNextFrame?selectNextFrame(frame):frame+1;if(next>frameCount)throw std::runtime_error("frame selection outside range");return next;};
 for(size_t iteration=0,frame=0;frame<frameCount;++iteration,frame=advanceFrame(frame)){
  const auto frameStart=FrameClock::now();
  RetainedShutterScheduleCandidate shutter;
  if(animatedShutter){
   selectSceneSession(frame);
   shutter=frozenSceneOwner->shutterSchedule(sceneTicks.at(frame),renderSampleCount,cameraSamples);
  }
  const bool movingThisFrame=!shutter.timing.empty();
  auto phaseState=aoInitialPhaseState;
  const auto samplesThisFrame=movingThisFrame?uint32_t(shutter.timing.size()):std::max(1u,renderSampleCount);
  const auto submissions=movingThisFrame?samplesThisFrame:1u;
  double cpuPreparationMs=0;
  auto acquireStart=FrameClock::now();
  // Each moving sample uses the existing scene uploads and owns them until its
  // fence completes. Frozen samples can still share one command buffer.
  for(uint32_t submissionSample=0;submissionSample<submissions;++submissionSample){
  const bool finalSubmission=submissionSample+1==submissions;
 if(!sceneTicks.empty()){if(pending)throw std::runtime_error("scene geometry update while GPU submission pending");bool sceneIndexChanged=false;double scenePreparationMs=0;auto prepareStart=FrameClock::now();if(animatedShutter||frame||iteration){auto prepared=movingThisFrame?prepareScene(frame,shutter.timing.at(submissionSample).tick,shutter.optics.empty()?nullptr:&shutter.optics.at(submissionSample)):nextPreparedScene.valid()?nextPreparedScene.get():prepareScene(frame);scenePreparationMs=prepared.second;auto next=std::move(prepared.first);prepareStart=FrameClock::now();sceneIndexChanged=next.upload.indices!=indices;*frozenScene=std::move(next);setSfmEditorMissingAssetSummaryCandidate(sceneMissingAssetSummaryCandidate(frozenScene->missingAssets,frozenScene->missingModels));}if(frozenScene->outputWidth!=outputWidth||frozenScene->outputHeight!=outputHeight){if(submissionSample)throw std::runtime_error("shutter sample changed output dimensions");uint32_t width=frozenScene->outputWidth,height=frozenScene->outputHeight;VkPhysicalDeviceProperties targetProperties{};load<PFN_vkGetPhysicalDeviceProperties>(library,"vkGetPhysicalDeviceProperties")(gpu,&targetProperties);if(width>targetProperties.limits.maxViewportDimensions[0]||height>targetProperties.limits.maxViewportDimensions[1])throw std::runtime_error("scene viewport exceeds device limits");auto target=std::make_unique<VulkanOffscreenTargetCandidate>(library,dev,gpu,pass,width,height,sceneColorFormat,sampleTargetUsage);VkBuffer nextReadback=VK_NULL_HANDLE;VkDeviceMemory nextReadbackMemory=VK_NULL_HANDLE;if(captureFrames)nextReadback=buffer(size_t(width)*height*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,nullptr,nextReadbackMemory);if(readback){destroyBuffer(dev,readback,nullptr);buffers.erase(std::remove(buffers.begin(),buffers.end(),readback),buffers.end());freeMemory(dev,readbackMemory,nullptr);memories.erase(std::remove(memories.begin(),memories.end(),readbackMemory),memories.end());}readback=nextReadback;readbackMemory=nextReadbackMemory;sampleAccumulator.reset();viewportOutput.reset();offscreenTarget=std::move(target);image=offscreenTarget->color;depthImage=offscreenTarget->depth;view=offscreenTarget->colorView;depthView=offscreenTarget->depthView;framebuffer=offscreenTarget->framebuffer;outputWidth=width;outputHeight=height;attachColorConsumers();++renderTargetAllocations;std::cout<<"scene_target_rebuilt="<<outputWidth<<"x"<<outputHeight<<" preceding_submission=completed\n";}vertices.resize(frozenScene->upload.vertices.size());if(sceneIndexChanged)renderInputs.indices=frozenScene->upload.indices;materialScene.materials.clear();renderInputs.materials.clear();for(const auto&a:frozenScene->upload.materials){materialScene.materials.push_back({a.model,a.material});const auto&source=frozenScene->materialInputs.at(a.model).materials.at(a.material);ModelRenderMaterialCandidate metadata;metadata.source=source.source;metadata.translucent=source.translucent||(twoTextureActive&&source.unlitTwoTexture&&source.additive);metadata.alphaCutoff=source.alphaCutoff;metadata.selfIllum=source.selfIllum;metadata.colorSpace=source.colorSpace;renderInputs.materials.push_back(std::move(metadata));}for(size_t n=0;n<vertices.size();++n){const auto&v=frozenScene->upload.vertices[n];vertices[n]={v.position,v.normal,v.uv};}camera=frozenScene->camera;modelVisible=!frozenScene->upload.opaque.empty()||!frozenScene->upload.translucent.empty();currentMaterialAlpha=frozenScene->materialAlpha;renderInputs.ranges.clear();auto append=[&](const auto&draws){for(const auto&draw:draws)renderInputs.ranges.push_back({draw.firstIndex,draw.indexCount,draw.materialSlot,0,0,0,-1});};append(frozenScene->upload.opaque);append(frozenScene->upload.translucent);currentTranslucentMaterials.clear();for(size_t n=0;n<frozenScene->upload.materials.size();++n){auto a=frozenScene->upload.materials[n];bool translucent=frozenScene->materialInputs.at(a.model).materials.at(a.material).translucent||currentMaterialAlpha.at(n)<1;currentTranslucentMaterials.push_back(translucent);renderInputs.materials[n].translucent=translucent;}transparentOrder=translucentRangeOrderCandidate(renderInputs,vertices,[&](const Vertex&v){return renderCameraSortDistanceCandidate(camera,v.position);});bool grew=false;size_t vertexBytes=vertices.size()*sizeof(Vertex),indexBytes=indices.size()*sizeof(uint32_t);if(vertexBytes>vertexCapacity){VkDeviceMemory nextMemory=VK_NULL_HANDLE;size_t nextCapacity=std::max(vertexBytes,vertexCapacity*2);auto nextBuffer=buffer(nextCapacity,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,nullptr,nextMemory);releaseBuffer(vertexBuffer,vertexMemory);vertexBuffer=nextBuffer;vertexMemory=nextMemory;vertexCapacity=nextCapacity;grew=true;}bool indexUpload=sceneIndexChanged;if(indexBytes>indexCapacity){VkDeviceMemory nextMemory=VK_NULL_HANDLE;size_t nextCapacity=std::max(indexBytes,indexCapacity*2);auto nextBuffer=buffer(nextCapacity,VK_BUFFER_USAGE_INDEX_BUFFER_BIT,nullptr,nextMemory);releaseBuffer(indexBuffer,indexMemory);indexBuffer=nextBuffer;indexMemory=nextMemory;indexCapacity=nextCapacity;indexUpload=true;grew=true;}if(grew)++geometryAllocations;if(vertexBytes){void*mapped=nullptr;check(map(dev,vertexMemory,0,vertexBytes,0,&mapped));std::memcpy(mapped,vertices.data(),vertexBytes);unmap(dev,vertexMemory);}if(indexUpload&&indexBytes){void*mapped=nullptr;check(map(dev,indexMemory,0,indexBytes,0,&mapped));std::memcpy(mapped,indices.data(),indexBytes);unmap(dev,indexMemory);}cpuPreparationMs=scenePreparationMs+frameMs(prepareStart,FrameClock::now());std::cout<<"multi_model_scene_frame="<<frame<<" tick="<<sceneTicks[frame]<<" models="<<frozenScene->materialInputs.size()<<" native_pose_parity=unverified\n";}
 else if(hasFrameInputs){auto prepared=nextPreparedFrame.valid()?nextPreparedFrame.get():prepareFrame(frame);cpuPreparationMs=prepared.preparationMilliseconds;vertices=std::move(prepared.vertices);camera=prepared.camera;currentEyes=std::move(prepared.eyes);modelVisible=prepared.visible;currentMaterialAlpha=std::move(prepared.materialAlpha);currentTranslucentMaterials=std::move(prepared.translucentMaterials);transparentOrder=std::move(prepared.transparentOrder);void*vertexMapped=nullptr;check(map(dev,vertexMemory,0,vertices.size()*sizeof(Vertex),0,&vertexMapped));std::memcpy(vertexMapped,vertices.data(),vertices.size()*sizeof(Vertex));unmap(dev,vertexMemory);}
 // All preceding submissions completed; remove only cache-exclusive owned
 // inputs. Retire dependent light descriptors before their image views.
 materialCache.retireUnusedOwned([&](const VulkanPreparedModelImagesCandidate&images)noexcept{
  for(const auto&entry:images.entries)lightSets.erase(entry.set);
  lightOwners.erase(std::remove_if(lightOwners.begin(),lightOwners.end(),[&](const auto&owner){
   for(auto set:owner->baseSets)for(const auto&entry:images.entries)if(set==entry.set)return true;return false;
  }),lightOwners.end());
 });
 if(frozenScene)validatePreparedSessionModelInstancesCandidate(*frozenScene);
 auto acquireEnd=FrameClock::now();
 if(movingThisFrame)std::cout<<"animated_shutter_sample frame="<<frame<<" ordinal="<<submissionSample
                             <<" output_tick="<<sceneTicks.at(frame)<<" sample_tick="<<shutter.timing.at(submissionSample).tick
                             <<" shot="<<frozenScene->shot<<"\n";
 if(particleTiming&&frozenScene&&!frozenScene->gameParticles.empty()){
  const float hostAdvance=movingThisFrame?shutter.timing.at(submissionSample).advanceSeconds:0.f;
  uint32_t durationBits=0;
  std::memcpy(&durationBits,&hostAdvance,sizeof durationBits);
  for(const auto& particle:frozenScene->gameParticles){
   std::cout<<"particle_controls frame="<<frame<<" ordinal="<<submissionSample
            <<" local_tick="<<frozenScene->shotLocalTick<<" host_advance_bits="<<durationBits
            <<" element="<<particle.id<<" simulating="<<particle.simulating
            <<" emitting="<<particle.emitting<<'\n';
  }
 }
 if(particleDefinitions&&frozenScene){
  static constexpr const char* states[]={"unavailable","ambiguous","embedded","loaded","invalid"};
  for(const auto& binding:frozenScene->particleDefinitions){
   std::cout<<"particle_definition frame="<<frame<<" ordinal="<<submissionSample
            <<" particle="<<binding.particle<<" state="<<states[static_cast<unsigned>(binding.state)]
            <<" name="<<std::quoted(binding.name)<<" seed="<<binding.seed<<" time_scale="<<binding.timeScale;
   if(binding.config)
    std::cout<<" file="<<std::quoted(binding.config->path.filename().u8string())
             <<" element="<<binding.definition;
   if(binding.startupAtSample)
    std::cout<<" startup_cursor="<<binding.startupAtSample->cursor
             <<" startup_skipped_ticks="<<binding.startupAtSample->skippedTicks
             <<" startup_stop_after_skip="<<binding.startupAtSample->stopAfterSkip;
   std::cout<<'\n';
   for(const auto& point:binding.controlPoints){
    const auto logPoint=[&](const SourceParticleControlPointCandidate& pose,int32_t tick,const char* phase){
     std::ostringstream line;
     line<<std::setprecision(9)<<"particle_point frame="<<frame<<" ordinal="<<submissionSample
         <<" particle="<<binding.particle<<" cp="<<point.index<<" transform="<<point.transform
         <<" model="<<point.model<<" phase="<<phase<<" tick="<<tick
         <<" bypass_parent_mask="<<*binding.controlPointBypassMask;
     for(const auto& vector:{pose.position,pose.forward,pose.right,pose.up})
      line<<' '<<vector[0]<<','<<vector[1]<<','<<vector[2];
     std::cout<<line.str()<<'\n';
    };
    logPoint(point.current,frozenScene->shotLocalTick,"current");
    if(point.startup)logPoint(*point.startup,binding.startupAtSample->cursor,"startup");
   }
   for(const auto& birth:binding.birthReplay){
    std::ostringstream line;
    line<<std::setprecision(9)<<"particle_births frame="<<frame<<" ordinal="<<submissionSample
        <<" particle="<<binding.particle<<" collection="<<std::quoted(birth.name)
        <<" requested="<<birth.requested<<" delivered="<<birth.delivered;
    if(birth.liveCount)
     line<<" scope="<<(birth.randomDraws?"seeded_lifetime":"fixed_lifetime")
         <<" live="<<*birth.liveCount<<" expired="<<birth.expired;
    else
     line<<" scope=drained_batches";
    if(birth.randomDraws)
     line<<" random_draws="<<*birth.randomDraws<<" birth_attribute_hash="<<birth.birthAttributeHash;
    if(birth.lifetimeFromSheet)
     line<<" sheet_lifetime=1";
    if(birth.delivered){
     line<<" first_seconds="<<birth.firstSeconds<<" last_seconds="<<birth.lastSeconds
         <<" control_tick="<<birth.lastControlTick;
     if(birth.emitterPosition)
      line<<" emitter_cp0="<<(*birth.emitterPosition)[0]<<','<<(*birth.emitterPosition)[1]
          <<','<<(*birth.emitterPosition)[2];
     if(birth.lastSphereBirth){
      const auto& last=*birth.lastSphereBirth;
      line<<" sphere_position="<<last.position[0]<<','<<last.position[1]<<','<<last.position[2]
          <<" sphere_previous="<<last.previousPosition[0]<<','<<last.previousPosition[1]
          <<','<<last.previousPosition[2];
     }
     if(birth.lastAppearance){
      const auto& last=*birth.lastAppearance;
      line<<" appearance_roll="<<last.roll<<" appearance_radius="<<last.radius
          <<" appearance_alpha="<<last.opacity<<" appearance_trail="<<last.trail
          <<" appearance_yaw="<<last.yaw<<" appearance_tint="<<last.tint[0]<<','<<last.tint[1]
          <<','<<last.tint[2]<<" color_gate_skipped_births="<<birth.skippedTintBirths;
     }
     if(birth.sampledLiveMotion){
      const auto& live=*birth.sampledLiveMotion;
      line<<" simulated_id="<<live.id<<" simulated_position="<<live.motion.position[0]<<','
          <<live.motion.position[1]<<','<<live.motion.position[2]
          <<" simulated_previous="<<live.motion.previousPosition[0]<<','<<live.motion.previousPosition[1]
          <<','<<live.motion.previousPosition[2];
     }
     if(birth.operatorRandomVectors)
      line<<" operator_random_vectors="<<*birth.operatorRandomVectors;
     if(birth.sampledLiveMotion && birth.sampledLiveMotion->oscillatorId)
      line<<" oscillator_id="<<*birth.sampledLiveMotion->oscillatorId;
     if(birth.collisionContacts)
      line<<" collision_scope="<<(particleStaticProps?"bsp_world_static_props":"bsp_world")
          <<" collision_contacts="<<*birth.collisionContacts;
     if(birth.sampledLiveStyle){
      const auto& live=*birth.sampledLiveStyle;
      line<<" style_id="<<live.id<<" live_radius="<<live.radius<<" live_tint="
          <<live.tint[0]<<','<<live.tint[1]<<','<<live.tint[2];
     }
    }
    std::cout<<line.str()<<'\n';
   }
  }
 }
 if(iteration||submissionSample)check(load<PFN_vkResetCommandPool>(library,"vkResetCommandPool")(dev,pool,0));
 if(lightPipeline&&frozenScene){if(pending)throw std::runtime_error("light frame update while submission pending");static const std::vector<std::filesystem::path>lightMounts{std::filesystem::path("F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/usermod")};auto currentLights=prepareSceneProjectedLightInputsCandidate(frozenScene->lightSnapshots,frameLightTextures,lightMounts);char controlText[8]{};auto controlSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_FRAME_CONTROL",controlText,sizeof(controlText));if(controlSize){if(controlSize!=1||controlText[0]!='1')throw std::runtime_error("light frame control option");if(frame==1)for(auto&light:currentLights)for(unsigned channel=0;channel<3;++channel)light.constants.colorFar[channel]=0;}
 char countText[16]{};auto countSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_COUNT_CONTROL",countText,sizeof(countText));if(countSize){std::string mode(countText,std::min<size_t>(countSize,sizeof(countText)));if(mode!="1"&&mode!="256"&&mode!="distinct")throw std::runtime_error("light count control option");if(frame==1)currentLights.clear();else if(frame==2){if(mode=="1"&&currentLights.size()>2)currentLights.resize(2);else if(mode=="256"||mode=="distinct"){if(currentLights.empty())throw std::runtime_error("light capacity fixture empty");auto seed=currentLights;currentLights.clear();for(uint32_t n=0;n<256;++n){auto light=seed[n%seed.size()];light.source.id=n;if(mode=="distinct"){light.source.world[0][3]+=float(n%16)*0.25f;light.source.world[1][3]+=float(n/16)*0.25f;light.constants.worldToTexture=sessionRenderLightProjectionCandidate(light.source).rows;for(size_t axis=0;axis<3;++axis)light.constants.originNear[axis]=light.source.world[axis][3];}currentLights.push_back(std::move(light));}}}}
 char goboText[8]{};auto goboSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_GOBO_CONTROL",goboText,sizeof(goboText));if(goboSize){if(goboSize!=1||goboText[0]!='1')throw std::runtime_error("light gobo control option");if(frame==1&&currentLights.size()>1){auto controlled=currentLights[1].source;controlled.fields.textureName="effects/gobo_circle";currentLights[1].texture=frameLightTextures.prepare(controlled,lightMounts);}}
 char toggleText[8]{};auto toggleSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_FLAG_CONTROL",toggleText,sizeof(toggleText));if(toggleSize){if(toggleSize>=sizeof(toggleText))throw std::runtime_error("shadow flag control length");std::string mode(toggleText,toggleSize);if(mode!="1"&&mode!="all")throw std::runtime_error("shadow flag control option");if(frame==1)for(size_t l=0;l<currentLights.size();++l)if(mode=="all"||l==1){currentLights[l].source.fields.booleanBytes[0]=0;currentLights[l].requiresShadows=false;}}
 frameShadowEnabled.clear();size_t shadowCount=0;for(const auto&light:currentLights){frameShadowEnabled.push_back(light.requiresShadows?1u:0u);if(light.requiresShadows)++shadowCount;}std::cout<<"scene_shadow_flags frame="<<frame<<" enabled="<<shadowCount<<" total="<<currentLights.size()<<"\n";
 char resolutionControlText[32]{};auto resolutionControlSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_RESOLUTION_CONTROL",resolutionControlText,sizeof(resolutionControlText));if(resolutionControlSize>=sizeof(resolutionControlText))throw std::runtime_error("shadow resolution control length");uint32_t frameShadowResolution=initialShadowResolution;if(resolutionControlSize){auto selectedResolution=parseSourceShadowResolutionCandidate(std::string_view(resolutionControlText,resolutionControlSize));if(frame==1)frameShadowResolution=selectedResolution;}shadowSettings.setResolution(frameShadowResolution);std::cout<<"scene_shadow_resolution frame="<<frame<<" resolution="<<shadowSettings.resolution<<" submission_pending=0\n";
 char shadowText[8]{};auto shadowSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SCENE_SHADOW_TEST",shadowText,sizeof(shadowText));if(shadowSize){if(shadowSize!=1||shadowText[0]!='1')throw std::runtime_error("scene shadow test option");if(!currentLights.empty()){
  char savedBiasText[8]{},biasCapabilityText[8]{};auto savedBiasSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SAVED_SHADOW_BIAS",savedBiasText,sizeof(savedBiasText));std::vector<std::array<float,2>>savedBias;
  if(savedBiasSize){if(savedBiasSize!=1||savedBiasText[0]!='1')throw std::runtime_error("saved shadow bias option");auto capabilitySize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_BIAS_TEST",biasCapabilityText,sizeof(biasCapabilityText));if(capabilitySize!=1||biasCapabilityText[0]!='1')throw std::runtime_error("saved shadow bias requires verified device capability");for(const auto&light:currentLights){std::array<float,2> values{};std::memcpy(&values[0],&light.source.fields.floatWords[5],4);std::memcpy(&values[1],&light.source.fields.floatWords[6],4);if(!std::isfinite(values[0])||!std::isfinite(values[1])||!std::isfinite(values[0]*16777216.0f))throw std::runtime_error("saved shadow bias nonfinite");savedBias.push_back(values);std::cout<<"scene_saved_shadow_bias frame="<<frame<<" light="<<light.source.id<<" constant="<<values[0]<<" slope="<<values[1]<<" source_parity=unverified\n";}}
  char biasControlText[8]{};auto biasControlSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_BIAS_CONTROL",biasControlText,sizeof(biasControlText));if(biasControlSize){if(biasControlSize!=1||biasControlText[0]!='1'||!savedBiasSize)throw std::runtime_error("shadow bias control requires saved bias mode");if(frame==1)for(auto&values:savedBias)values={0,0};std::cout<<"scene_shadow_bias_control frame="<<frame<<" mode="<<(frame==1?"zero":"saved")<<" submission_pending=0\n";}
  auto sceneShadowOwner=std::make_unique<VulkanShadowMapsCandidate>(library,dev);auto&sceneShadows=*sceneShadowOwner;sceneShadows.create(gpu,shadowSettings.resolution,uint32_t(currentLights.size()));
  testVulkanShadowDepthRasterCandidate(library,dev,family,sceneShadows,[&](VkCommandBuffer shadowCommand,VkPipelineLayout shadowLayout,uint32_t layer)->size_t{
   if(!currentLights.at(layer).requiresShadows)return 0;
   VkDeviceSize vertexOffset=0;load<PFN_vkCmdBindVertexBuffers>(library,"vkCmdBindVertexBuffers")(shadowCommand,0,1,&vertexBuffer,&vertexOffset);load<PFN_vkCmdBindIndexBuffer>(library,"vkCmdBindIndexBuffer")(shadowCommand,indexBuffer,0,VK_INDEX_TYPE_UINT32);
   load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(shadowCommand,shadowLayout,VK_SHADER_STAGE_VERTEX_BIT,0,64,currentLights.at(layer).constants.worldToTexture.data());size_t count=0;
   for(const auto&range:frozenScene->upload.opaque){load<PFN_vkCmdDrawIndexed>(library,"vkCmdDrawIndexed")(shadowCommand,range.indexCount,1,range.firstIndex,0,0);++count;}return count;
  },savedBiasSize?&savedBias:nullptr);
  std::vector<float>depths;testVulkanShadowDepthLayersCandidate(library,dev,gpu,family,sceneShadows,false,&depths);
  if(shadowDrawTest){for(auto&owner:lightOwners)if(owner->descriptors)owner->descriptors->replaceShadowAfterCompletedSubmission(sceneShadows.arrayView,frameShadowSampler->sampler,pending);frameShadowMaps=std::move(sceneShadowOwner);std::cout<<"scene_shadow_fragment_binding=updated layers="<<frameShadowMaps->layers<<" submission_pending=0\n";}
  char outputPath[32768]{};auto outputSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OUTPUT_DIRECTORY",outputPath,sizeof(outputPath));if(outputSize&&outputSize<sizeof(outputPath)){auto path=std::filesystem::path(std::string(outputPath,outputSize))/("vulkan-scene-shadow-frame-"+std::to_string(frame)+".depth");std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(depths.data()),depths.size()*sizeof(float));if(!file)throw std::runtime_error("scene shadow capture write");auto metadataPath=path;metadataPath+=".json";std::ofstream metadata(metadataPath);metadata<<"{\"resolution\":"<<sceneShadows.resolution<<",\"layers\":"<<sceneShadows.layers<<",\"format\":\"float32_depth\"}";if(!metadata)throw std::runtime_error("scene shadow metadata write");}
 }}
 std::vector<std::tuple<std::filesystem::path,uint32_t,uint32_t>>nextTextureKeys;
 std::vector<uint32_t>nextRecords(currentLights.size()*28);for(size_t l=0;l<currentLights.size();++l){nextTextureKeys.emplace_back(currentLights[l].texture.path,currentLights[l].texture.frame,currentLights[l].texture.mip);std::memcpy(nextRecords.data()+l*28,&currentLights[l].constants,112);}
 size_t updated=0,rebuilt=0;for(auto&owner:lightOwners){bool rebuild=owner->records.size()!=nextRecords.size()||owner->textureKeys!=nextTextureKeys;
 if(rebuild){rebuildLightResources(*owner,currentLights);linkLightSets(*owner);++rebuilt;}
 else if(owner->records!=nextRecords){owner->buffer->replaceAfterCompletedSubmission(nextRecords.data(),nextRecords.size()*4,pending);owner->records=nextRecords;++updated;}}
 std::cout<<"projected_light_frame_update="<<frame<<" buffers_updated="<<updated<<" submission_pending=0 shot="<<frozenScene->shot<<" controlled="<<(controlSize?1:0)<<" resources_rebuilt="<<rebuilt<<" light_count="<<currentLights.size()<<"\n";}
 if(hdr2Enabled){if(!frozenScene||!frozenScene->hdr2||frozenScene->hdr2->profile()!=editorHdr2ProfileCandidate)throw std::runtime_error("HDR2 prepared editor frame/profile missing");if(!hdrFrame||hdrFrame->frame()!=frozenScene->hdr2){if(pending)throw std::runtime_error("HDR2 replacement while pending");auto next=VulkanEditorHdr2FrameCandidate::prepare(library,dev,gpu,frozenScene->hdr2,hdrLightLayout);hdrFrame=std::move(next);auto status=sceneMissingAssetSummaryCandidate(frozenScene->missingAssets,frozenScene->missingModels);if(!status.empty())status+=" | ";status+=editorHdr2SummaryCandidate(*frozenScene->hdr2);setSfmEditorMissingAssetSummaryCandidate(std::move(status));std::cout<<"editor_hdr2_frame="<<frame<<" faces="<<hdrFrame->frame()->plan()->faces.size()<<" opaque_batches="<<hdrFrame->frame()->plan()->opaque.size()<<" translucent_batches="<<hdrFrame->frame()->plan()->translucent.size()<<"\n";}}const auto retainedDrawIdentities=frozenScene?sceneEditorDrawIdentitiesCandidate(frozenScene->upload,renderInputs.ranges):std::vector<SceneGpuDrawCandidate>{};if(frozenScene&&!iteration){size_t changedRanges=0;for(size_t n=0;n<retainedDrawIdentities.size();++n)if(retainedDrawIdentities[n].range!=n)++changedRanges;std::cout<<"editor_retained_draw_identity=1 draws="<<retainedDrawIdentities.size()<<" restored_local_ranges="<<changedRanges<<"\n";}VkCommandBufferBeginInfo beginInfo{};beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;beginInfo.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;check(begin(command,&beginInfo));if(hdrFrame)hdrFrame->recordUploads(command);if(frozenScene){initialMaterialSets=materialCache.descriptors(frozenScene->upload,frozenScene->materialInputs);if(materialCache.preparedCount())++materialUploadBatches;sceneBridge.recordMaterialUploads(command);}else if(!iteration){if(materialCache.preparedCount())++materialUploadBatches;sceneBridge.recordMaterialUploads(command);}if(!iteration)irisImages.upload(command);if(iteration){VkMemoryBarrier reuse{};reuse.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER;reuse.srcAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;reuse.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;barrier(command,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,0,1,&reuse,0,nullptr,0,nullptr);}
 if(aoFrontLength||aoMaskLength){
  if(!aoFront)aoFront=std::make_unique<VulkanAmbientOcclusionFrontCandidate>(library,dev,gpu,materialLayout);
  aoFront->resize(outputWidth,outputHeight);
  const size_t readbackBytes=size_t(outputWidth)*outputHeight*4*sizeof(float);
  if(aoFrontLength&&readbackBytes!=aoFrontBytes){
   if(aoFrontReadback)releaseBuffer(aoFrontReadback,aoReadbackMemory);
   aoFrontReadback=buffer(readbackBytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,nullptr,aoReadbackMemory);
   aoFrontBytes=readbackBytes;
  }
  const auto& upload=frozenScene->upload;
  if(upload.vertexShading.size()!=upload.vertices.size())
   throw std::runtime_error("AO front geometric normals absent");
  const auto normalBytes=upload.vertices.size()*sizeof(std::array<float,3>);
  if(normalBytes){
   if(normalBytes>aoNormalCapacity){
    if(aoNormals)releaseBuffer(aoNormals,aoNormalMemory);
    aoNormals=buffer(normalBytes,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,nullptr,aoNormalMemory);
    aoNormalCapacity=normalBytes;
   }
   void* mapped=nullptr;
   check(map(dev,aoNormalMemory,0,normalBytes,0,&mapped));
   auto* destination=static_cast<unsigned char*>(mapped);
   for(const auto& shading:upload.vertexShading){
    std::memcpy(destination,shading.normal.data(),sizeof(shading.normal));
    destination+=sizeof(shading.normal);
   }
   unmap(dev,aoNormalMemory);
  }
  std::vector<AmbientOcclusionFrontDrawCandidate> aoDraws;
  aoDraws.reserve(upload.opaque.size());
  size_t skippedAlpha=0,skippedNormals=0,cutouts=0;
  for(const auto& range:upload.opaque){
   const auto slot=range.materialSlot;
   if(currentTranslucentMaterials.at(slot)||currentMaterialAlpha.at(slot)!=1.f){
    ++skippedAlpha;
    continue;
   }
   const auto first=upload.indices.begin()+range.firstIndex;
   if(std::any_of(first,first+range.indexCount,[&](uint32_t vertex){return !upload.vertexShading.at(vertex).hasNormal;})){
    ++skippedNormals;
    continue;
   }
   const auto& source=frozenScene->materialInputs.at(range.model).materials.at(range.materialIndex);
   if(source.alphaCutoff>0)++cutouts;
   aoDraws.push_back({range.firstIndex,range.indexCount,initialMaterialSets.at(slot),
                      source.baseTextureTransform,source.alphaCutoff});
  }
  if(!aoDraws.empty()){
   const auto* w=camera.rows.data()+12;
   const float lengthSquared=w[0]*w[0]+w[1]*w[1]+w[2]*w[2];
   if(!std::isfinite(lengthSquared)||std::abs(lengthSquared-1.f)>1e-3f)
    throw std::runtime_error("AO front requires unit perspective camera forward");
  }
  aoFront->record(command,{bindPipeline,bindDescriptors,bindVertices,bindIndices,draw},camera,
                  vertexBuffer,aoNormals,indexBuffer,aoDraws,aoFrontReadback,aoMaskLength!=0);
  if(aoMaskLength){
   if(!aoMask){
    std::vector<AmbientOcclusionViewCandidate::Row> noise;
    if(aoSourceNoiseLength)noise=readSourceAmbientOcclusionNoiseCandidate(materialMounts);
    else{
     const auto diagnosticNoise=ambientOcclusionNoiseCandidate();
     noise.assign(diagnosticNoise.begin(),diagnosticNoise.end());
    }
    aoMask=std::make_unique<VulkanAmbientOcclusionMaskCandidate>(library,dev,gpu,family,
             aoShade?hdrLightLayout:VK_NULL_HANDLE,aoNoiseExtent);
    aoViewBuffer=buffer(sizeof(aoView),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT|(hasRenderSamples?VK_BUFFER_USAGE_TRANSFER_DST_BIT:0u),nullptr,aoViewMemory);
    const size_t noiseSize=noise.size()*sizeof(noise.front());
    aoNoiseStaging=buffer(noiseSize,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,noise.data(),aoNoiseMemory);
    std::vector<uint8_t> noiseBytes(noiseSize);
    std::memcpy(noiseBytes.data(),noise.data(),noiseBytes.size());
    BoundedFrameWriterCandidate::write(outputDirectory/"ao-mask-noise.rgba32f",noiseBytes);
   }
   const size_t maskBytes=size_t(outputWidth)*outputHeight*sizeof(float);
   if(maskBytes!=aoMaskBytes){
    if(aoMaskReadback)releaseBuffer(aoMaskReadback,aoMaskMemory);
    aoMaskReadback=buffer(maskBytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,nullptr,aoMaskMemory);
    aoMaskBytes=maskBytes;
   }
   aoView={};
   if(!aoDraws.empty()){
    if(aoCameraControls){
     if(!frozenScene->cameraAmbientOcclusion)throw std::runtime_error("AO camera controls missing from captured scene");
     const auto& controls=*frozenScene->cameraAmbientOcclusion;
     aoView=prepareAmbientOcclusionViewCandidate(camera,controls.bias,controls.radius,controls.inverseFalloff,aoNoiseExtent);
     if(aoSourceKernel)aoView.sampleDirections=*aoSourceKernel;

    }else aoView=prepareAmbientOcclusionViewCandidate(camera);
   }
   aoMask->bind(aoFront->view(),aoViewBuffer,outputWidth,outputHeight);
  }
  std::cout<<"ao_front_frame="<<frame<<" opaque_draws="<<aoDraws.size()<<" cutout_draws="<<cutouts
           <<" skipped_alpha="<<skippedAlpha<<" skipped_missing_normals="<<skippedNormals
           <<" translucent_draws_excluded="<<upload.translucent.size()
           <<" extent="<<outputWidth<<"x"<<outputHeight<<" geometric_normals=1 linear_depth=1\n";
 }
 const auto baseAoView=aoView;
 const auto firstSample=movingThisFrame?submissionSample:0u;
 const auto endSample=movingThisFrame?submissionSample+1:samplesThisFrame;
 for(uint32_t sampleOrdinal=firstSample;sampleOrdinal<endSample;++sampleOrdinal){
  const bool finalSample=sampleOrdinal+1==samplesThisFrame;
  if(aoMask){
   aoView=baseAoView;
   const auto phase=samplesThisFrame>1?sourceAmbientOcclusionPhaseCandidate(sampleOrdinal,phaseState):aoPhase;
   const auto noiseOrdinal=samplesThisFrame>1?sampleOrdinal:aoSampleOrdinal;
   if(aoCameraControls&&aoView.noiseTransform[0]!=0){
    aoView.noiseTransform[2]+=phase[0];
    aoView.noiseTransform[3]+=phase[1];
   }
   if(hasRenderSamples){
    VkMemoryBarrier uniformBarrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    if(sampleOrdinal){
     uniformBarrier.srcAccessMask=VK_ACCESS_UNIFORM_READ_BIT;
     uniformBarrier.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
     barrier(command,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,
             1,&uniformBarrier,0,nullptr,0,nullptr);
    }
    load<PFN_vkCmdUpdateBuffer>(library,"vkCmdUpdateBuffer")(command,aoViewBuffer,0,sizeof(aoView),&aoView);
    uniformBarrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
    uniformBarrier.dstAccessMask=VK_ACCESS_UNIFORM_READ_BIT;
    barrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,
            1,&uniformBarrier,0,nullptr,0,nullptr);
   }else{
    void* mapped=nullptr;
    check(map(dev,aoViewMemory,0,sizeof(aoView),0,&mapped));
    std::memcpy(mapped,&aoView,sizeof(aoView));
    unmap(dev,aoViewMemory);
   }
   aoMask->record(command,aoNoiseStaging,finalSample?aoMaskReadback:VK_NULL_HANDLE,sampleOrdinal!=0);
   std::cout<<"ao_mask_frame="<<frame<<" front_gpu_image=1 radius_profile="<<(aoCameraControls?"session_camera":"diagnostic")
            <<" extent="<<outputWidth<<"x"<<outputHeight<<" shading_requested="<<aoShade
            <<" noise_extent="<<aoNoiseExtent<<" noise_jitter="<<bool(noiseOrdinal)
            <<" noise_sample="<<noiseOrdinal<<" phase="<<phase[0]<<','<<phase[1]
            <<" source_kernel="<<bool(aoSourceKernel)<<"\n";
  }
 VkClearValue clears[2]{};clears[1].depthStencil.depth=1;auto&clear=clears[0];clear.color.float32[0]=.05f;clear.color.float32[1]=.05f;clear.color.float32[2]=.08f;clear.color.float32[3]=1;VkRenderPassBeginInfo renderInfo{};renderInfo.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;renderInfo.renderPass=pass;renderInfo.framebuffer=framebuffer;renderInfo.renderArea={{0,0},{outputWidth,outputHeight}};renderInfo.clearValueCount=2;renderInfo.pClearValues=clears;beginPass(command,&renderInfo,VK_SUBPASS_CONTENTS_INLINE);VkViewport frameViewport{0,0,float(outputWidth),float(outputHeight),0,1};VkRect2D frameScissor{{0,0},{outputWidth,outputHeight}};load<PFN_vkCmdSetViewport>(library,"vkCmdSetViewport")(command,0,1,&frameViewport);load<PFN_vkCmdSetScissor>(library,"vkCmdSetScissor")(command,0,1,&frameScissor);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(camera),&camera);bindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);VkDeviceSize offset=0;bindVertices(command,0,1,&vertexBuffer,&offset);bindIndices(command,indexBuffer,0,VK_INDEX_TYPE_UINT32);if(!eyeCandidate){auto commandMaterialAddresses=materialScene.materials;if(frozenScene)for(size_t n=0;n<commandMaterialAddresses.size();++n)commandMaterialAddresses[n]={frozenScene->upload.materials[n].model,frozenScene->upload.materials[n].material};if(blendMode==6)for(size_t n=0;n<commandMaterialAddresses.size();++n)commandMaterialAddresses[n]={n,0};struct SceneView{const std::vector<Vertex>&vertices;const std::vector<uint32_t>&indices;const std::vector<MaterialAddress>&materials;std::vector<SceneGpuDrawCandidate>opaque,translucent;}sceneView{vertices,indices,commandMaterialAddresses,{},{}};auto appendDraw=[&](size_t n,auto&target){if(frozenScene){target.push_back(retainedDrawIdentities.at(n));return;}const auto&r=renderInputs.ranges.at(n);const auto&address=commandMaterialAddresses.at(r.materialIndex);target.push_back({address.model,n,r.firstIndex,r.indexCount,address.material,r.materialIndex});};if(modelVisible){for(size_t n=0;n<renderInputs.ranges.size();++n)if(!currentTranslucentMaterials.at(renderInputs.ranges[n].materialIndex))appendDraw(n,sceneView.opaque);for(auto n:transparentOrder)appendDraw(n,sceneView.translucent);}if(hdrFrame){sceneView.opaque.clear();sceneView.translucent.clear();if(modelVisible){for(const auto&batch:hdrFrame->frame()->plan()->opaque)sceneView.opaque.push_back(batch.draw);for(const auto&batch:hdrFrame->frame()->plan()->translucent)sceneView.translucent.push_back(batch.draw);}}auto sets=initialMaterialSets;if(blendMode==6){recordVulkanPreparedSceneCandidate({bindPipeline,bindDescriptors,bindVertices,bindIndices,draw},load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants"),command,sceneView,camera,currentMaterialAlpha,{vertexBuffer,indexBuffer,vertices.size()*sizeof(Vertex),indices.size()*sizeof(uint32_t),pipeline,translucentPipeline,layout,std::move(sets)});}else{auto recordPrepared=[&](auto&inputs){struct PreparedView{const SceneView&upload;const RenderCameraCandidate&camera;const std::vector<float>&materialAlpha;decltype(inputs) materialInputs;}preparedView{sceneView,camera,currentMaterialAlpha,inputs};auto resources=sceneBridge.resources(preparedView,vertexBuffer,indexBuffer,vertices.size()*sizeof(Vertex),indices.size()*sizeof(uint32_t),pipeline,translucentPipeline,layout,selfIllumTest?std::optional<NativeGammaIndexRounding>(NativeGammaIndexRounding::nearestEven):std::nullopt,twoTextureActive?twoTexturePipeline:VK_NULL_HANDLE);if(hdrFrame)hdrFrame->configure(resources,hdrPipeline,command,bumpPipeline,[&](const SceneGpuDrawCandidate& draw){
     return materialCache.get(inputs.at(draw.model)).hasNormal(draw.materialIndex);
 });
 if(warpPipeline && hdrFrame && frozenScene && frozenScene->hdrSkyLights && frozenScene->hdrSkyLights->size()==1){
  std::set<uint32_t> normalSlots,exponentSlots;
  std::map<uint32_t,std::pair<ModelWarpDrawRouteCandidate,std::array<float,4>>> occlusion;
  const auto* aoControls=frozenScene->cameraAmbientOcclusion?&*frozenScene->cameraAmbientOcclusion:nullptr;
  std::map<uint32_t,std::array<float,10>> phong;
  std::map<uint32_t,std::array<float,24>> lighting;
  const float exposure=frozenScene->sessionExposure?frozenScene->sessionExposure->product:1.f;
  for(uint32_t slot=0;slot<sceneView.materials.size();++slot){
   const auto address=sceneView.materials[slot];
   if(address.model>=frozenScene->lightingModelIds.size())continue;
   const auto id=frozenScene->lightingModelIds[address.model];
   const auto cube=frozenScene->modelAmbientCubes.find(id);
   const auto vis=frozenScene->modelSkyVisible.find(id);
   if(cube==frozenScene->modelAmbientCubes.end() || vis==frozenScene->modelSkyVisible.end() || vis->second.size()!=1)continue;
   const auto& model=inputs.at(address.model);
   const auto& mat=model.materials.at(address.material);
   const auto& images=materialCache.get(model);
   const auto candidate=prepareModelWarpDrawInputsCandidate(mat,currentMaterialAlpha[slot],
    images.hasWarp(address.material),normalWarpPipeline && images.hasNormal(address.material),
    exponentPipeline && images.hasExponent(address.material),cube->second,
    frozenScene->hdrSkyLights->front(),vis->second.front(),frozenScene->lightingCameraPosition,exposure);
   if(!candidate)continue;
   if(candidate->route==ModelWarpDrawRouteCandidate::Normal)normalSlots.insert(slot);
   if(candidate->route==ModelWarpDrawRouteCandidate::Exponent)exponentSlots.insert(slot);
   phong.emplace(slot,candidate->phong);
   lighting.emplace(slot,candidate->light);
   if(aoShade&&aoControls&&aoControls->shadingTint){
    const float strength=modelWarpOcclusionStrengthCandidate(mat,*candidate);
    if(strength>0){
     const auto& tint=*aoControls->shadingTint;
     occlusion.emplace(slot,std::make_pair(candidate->route,std::array<float,4>{tint[0],tint[1],tint[2],strength}));
    }
   }
  }
  if(!lighting.empty()){
   if(resources.materialPipelines.empty())resources.materialPipelines.resize(sceneView.materials.size());
   for(const auto& item:lighting)resources.materialPipelines[item.first]=warpPipeline;
   if(!normalSlots.empty()){
    const auto& shading=frozenScene->upload.vertexShading;
    if(shading.size()!=vertices.size())throw std::runtime_error("warp tangent coverage");
    const size_t bytes=shading.size()*sizeof(std::array<float,4>);
    if(bytes>tangentCapacity){
     if(tangentBuffer)releaseBuffer(tangentBuffer,tangentMemory);
     tangentBuffer=buffer(bytes,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,nullptr,tangentMemory);
     tangentCapacity=bytes;
    }
    void* mapped=nullptr;check(map(dev,tangentMemory,0,bytes,0,&mapped));
    auto* out=static_cast<std::array<float,4>*>(mapped);
    for(const auto& v:shading)*out++=v.hasTangent?v.tangent:std::array<float,4>{};
    unmap(dev,tangentMemory);
    for(auto slot:normalSlots)resources.materialPipelines[slot]=normalWarpPipeline;
   }
   for(auto slot:exponentSlots)resources.materialPipelines[slot]=exponentPipeline;
   for(const auto& [slot,params]:occlusion)resources.materialPipelines[slot]=aoPipelines.at(size_t(params.first));
   if(aoShade)std::cout<<"ao_phong_slots="<<occlusion.size()<<" frame="<<frame<<" supported_mode="<<bool(aoControls&&aoControls->shadingTint)<<"\n";
   auto prior=resources.beforeDraw;
   resources.beforeDraw=[&,prior,lighting,normalSlots,phong,occlusion](const SceneGpuDrawCandidate& d){
    if(prior)prior(d);
    if(normalSlots.count(d.materialSlot)){const VkDeviceSize offset=0;bindVertices(command,1,1,&tangentBuffer,&offset);}
    if(auto shaded=occlusion.find(d.materialSlot);shaded!=occlusion.end()){
     const auto maskSet=aoMask->shadingSet();
     bindDescriptors(command,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,1,1,&maskSet,0,nullptr);
     load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,64,16,shaded->second.second.data());
    }
    if(auto it=phong.find(d.materialSlot);it!=phong.end()){
     auto push=load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants");
     push(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,96,16,it->second.data());
     // UV transforms consume xyz only; their w lanes carry the rim controls.
     push(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,124,4,it->second.data()+8);
     push(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,140,4,it->second.data()+9);
     push(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,144,16,it->second.data()+4);
    }
    auto found=lighting.find(d.materialSlot);
    if(found!=lighting.end())load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,160,96,found->second.data());
   };
  }
 }if(twoTextureTest&&!iteration){size_t count=std::count(resources.twoTextureSlots.begin(),resources.twoTextureSlots.end(),uint8_t(1));std::cout<<"two_texture_editor_materials="<<count<<" srgb=1 baseline="<<bool(twoBaselineLength)<<"\n";}sceneBridge.record(preparedView,{bindPipeline,bindDescriptors,bindVertices,bindIndices,draw},load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants"),command,resources);};if(frozenScene)recordPrepared(frozenScene->materialInputs);else recordPrepared(materialInputs);if(!iteration)std::cout<<"prepared_scene_gpu_bridge=active model_inputs="<<(frozenScene?frozenScene->materialInputs.size():1)<<"\n";}if(!iteration)std::cout<<"scene_command_recorder=active cross_model_slots="<<(blendMode==6?3:1)<<" geometry_source="<<(blendMode==6?"controlled_layers":"single_asset")<<"\n";}else{for(unsigned phase=0;modelVisible&&phase<2;++phase){bindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,phase?translucentPipeline:pipeline);std::vector<size_t>order;if(phase)order=transparentOrder;else for(size_t n=0;n<renderInputs.ranges.size();++n)if(!currentTranslucentMaterials.at(renderInputs.ranges[n].materialIndex))order.push_back(n);for(auto rangeIndex:order){const auto&range=renderInputs.ranges[rangeIndex];auto set=initialMaterialSets.at(range.materialIndex);auto iris=std::find(irisMaterialIndices.begin(),irisMaterialIndices.end(),range.materialIndex);if(eyeCandidate&&!phase&&range.eyeball>=0&&iris!=irisMaterialIndices.end()){auto projection=eyeIrisProjectionCandidate(currentEyes.at(size_t(range.eyeball)));if(!iteration){std::array<float,3>lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f};std::array<float,2>uvLo{1e30f,1e30f},uvHi{-1e30f,-1e30f};for(size_t i=range.firstIndex;i<size_t(range.firstIndex)+range.indexCount;++i){auto&position=vertices.at(indices.at(i)).position;auto clip=camera.clip(position);for(size_t k=0;k<3;++k){auto value=clip[k]/clip[3];lo[k]=std::min(lo[k],value);hi[k]=std::max(hi[k],value);}for(size_t k=0;k<2;++k){auto&row=k?projection.v:projection.u;float value=row[3];for(size_t c=0;c<3;++c)value+=row[c]*position[c];uvLo[k]=std::min(uvLo[k],value);uvHi[k]=std::max(uvHi[k],value);}}std::cout<<"eye_draw_bounds eye="<<range.eyeball<<" clip_min="<<lo[0]<<","<<lo[1]<<","<<lo[2]<<" clip_max="<<hi[0]<<","<<hi[1]<<","<<hi[2]<<" iris_min="<<uvLo[0]<<","<<uvLo[1]<<" iris_max="<<uvHi[0]<<","<<uvHi[1]<<"\n";}std::array<float,24>push{};std::copy(camera.rows.begin(),camera.rows.end(),push.begin());std::copy(projection.u.begin(),projection.u.end(),push.begin()+16);std::copy(projection.v.begin(),projection.v.end(),push.begin()+20);VkDescriptorSet sets[2]{set,irisImages.entries.at(size_t(iris-irisMaterialIndices.begin())).set};bindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,eyePipeline);bindDescriptors(command,VK_PIPELINE_BIND_POINT_GRAPHICS,eyeLayout,0,2,sets,0,nullptr);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,eyeLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(push),push.data());++eyeDraws;}else{bindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,phase?translucentPipeline:pipeline);bindDescriptors(command,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&set,0,nullptr);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(camera),&camera);}float alpha=currentMaterialAlpha.at(range.materialIndex);if(eyeCandidate&&range.eyeball>=0&&alpha!=1)throw std::runtime_error("eye material alpha shader unfinished");if(eyeCandidate&&!phase&&range.eyeball>=0&&iris!=irisMaterialIndices.end()){load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,eyeLayout,VK_SHADER_STAGE_FRAGMENT_BIT,96,4,&alpha);}else{const auto&uvTransform=renderInputs.materials.at(range.materialIndex).baseTextureTransform;float materialPush[12]{alpha,renderInputs.materials.at(range.materialIndex).alphaCutoff,renderInputs.materials.at(range.materialIndex).vertexLighting?1.f:0.f,renderInputs.materials.at(range.materialIndex).vertexTransition?1.f:0.f};std::copy(uvTransform.begin(),uvTransform.begin()+4,materialPush+4);std::copy(uvTransform.begin()+4,uvTransform.end(),materialPush+8);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,layout,VK_SHADER_STAGE_FRAGMENT_BIT,96,48,materialPush);}draw(command,range.indexCount,1,range.firstIndex,0,0);}}}if(lightPipeline&&modelVisible){if(!lightLayout||lightSets.empty())throw std::runtime_error("light draw resources missing");float gain=1.0f;char gainText[32]{};auto gainSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_LIGHT_DRAW_GAIN",gainText,sizeof(gainText));if(gainSize){if(gainSize>=sizeof(gainText))throw std::runtime_error("light gain length");size_t consumed=0;gain=std::stof(std::string(gainText,gainSize),&consumed);if(consumed!=gainSize||!std::isfinite(gain)||gain<0)throw std::runtime_error("light gain value");}bindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,lightPipeline);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,lightLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(camera),&camera);size_t lightDraws=0;auto emit=[&](uint32_t slot,uint32_t first,uint32_t count){auto found=lightSets.find(initialMaterialSets.at(slot));if(found==lightSets.end())throw std::runtime_error("light material resource mismatch");for(uint32_t l=0;l<found->second.size();++l){char bypassText[8]{};auto bypassSize=GetEnvironmentVariableA("SFM64_DIAGNOSTIC_SHADOW_BYPASS",bypassText,sizeof(bypassText));if(bypassSize&&(bypassSize!=1||bypassText[0]!='1'))throw std::runtime_error("shadow bypass option");struct Push{float alpha,cutoff;uint32_t index;float gain,bias;uint32_t enabled;}push{currentMaterialAlpha.at(slot),renderInputs.materials.at(slot).alphaCutoff,l,gain,0.0f,uint32_t(shadowDrawTest&&!bypassSize&&frameShadowEnabled.at(l))};auto set=found->second[l];load<PFN_vkCmdBindDescriptorSets>(library,"vkCmdBindDescriptorSets")(command,VK_PIPELINE_BIND_POINT_GRAPHICS,lightLayout,0,1,&set,0,nullptr);load<PFN_vkCmdPushConstants>(library,"vkCmdPushConstants")(command,lightLayout,VK_SHADER_STAGE_FRAGMENT_BIT,96,shadowDrawTest?24u:16u,&push);draw(command,count,1,first,0,0);++lightDraws;}};if(frozenScene){for(const auto&range:frozenScene->upload.opaque)emit(range.materialSlot,range.firstIndex,range.indexCount);}else for(const auto&range:renderInputs.ranges)if(!currentTranslucentMaterials.at(range.materialIndex))emit(range.materialIndex,range.firstIndex,range.indexCount);std::cout<<"projected_light_draws="<<lightDraws<<" gain="<<gain<<" shadows=unfinished source_lighting=unverified\n";}endPass(command);
  if(sampleAccumulator)sampleAccumulator->record(command,sampleOrdinal,finalSample?sampleScratch[3]:VK_NULL_HANDLE);
 }
 if(sampleAccumulator&&finalSubmission)std::cout<<"render_sample_resolve_frame="<<frame<<" samples="<<samplesThisFrame
                               <<" frozen_time="<<!movingThisFrame<<" storage=RGBA32_SFLOAT\n";
  VkImage outputImage=VK_NULL_HANDLE;
  if(finalSubmission){
  VkImageMemoryBarrier imageBarrier{};imageBarrier.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;imageBarrier.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;imageBarrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;imageBarrier.oldLayout=imageBarrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;imageBarrier.srcQueueFamilyIndex=imageBarrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;imageBarrier.image=image;imageBarrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};if(!sampleAccumulator)barrier(command,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&imageBarrier);outputImage=viewportOutput?viewportOutput->record(command,bool(sampleAccumulator)):image;if(captureFrames){VkBufferImageCopy region{};region.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};region.imageExtent={outputWidth,outputHeight,1};copy(command,outputImage,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readback,1,&region);VkMemoryBarrier hostBarrier{};hostBarrier.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER;hostBarrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;hostBarrier.dstAccessMask=VK_ACCESS_HOST_READ_BIT;barrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&hostBarrier,0,nullptr,0,nullptr);++readbackCopies;}
  }
  if(shutterReadback&&movingThisFrame){
   VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
   host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
   host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
   barrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,0,nullptr);
  }
  check(end(command));VkSubmitInfo submission{};submission.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO;submission.commandBufferCount=1;submission.pCommandBuffers=&command;check(resetFences(dev,1,&frameFence));check(submit(graphics,1,&submission,frameFence));pending=true;if(hdrFrame)hdrFrame->submitted(command);sceneBridge.submitted();if(hasFrameInputs&&prefetchFrames&&!animatedShutter&&!selectNextFrame&&frame+1<frameCount){if(sceneTicks.empty())nextPreparedFrame=preparationWorker->submit([&,next=frame+1]{return prepareFrame(next);});else nextPreparedScene=preparationWorker->submit([&,next=frame+1]{return prepareScene(next);});++preparationTasks;}auto fenceStart=FrameClock::now();check(waitFences(dev,1,&frameFence,VK_TRUE,30000000000ull));auto fenceEnd=FrameClock::now();++submissionFenceWaits;pending=false;materialCache.completed();if(hdrFrame){hdrFrame->completed();std::cout<<"editor_hdr2_draw_fence_completed="<<frame<<"\n";}
  if(shutterReadback&&movingThisFrame){
   std::vector<uint8_t> linear(sampleBytes);
   void* mapped=nullptr;
   check(map(dev,sampleMemory[0],0,linear.size(),0,&mapped));
   std::memcpy(linear.data(),mapped,linear.size());
   unmap(dev,sampleMemory[0]);
   BoundedFrameWriterCandidate::write(outputDirectory/("shutter-sample-"+std::to_string(frame)+"-"+std::to_string(submissionSample)+".rgba32f"),linear);
  }
  if(!finalSubmission)continue;
  ++renderedFrameCount;
  if(presentImage)presentImage(outputImage,outputWidth,outputHeight,frozenScene?frozenScene->packedFrameRate:0);
  auto outputStart=FrameClock::now();
  if(sampleAccumulator){
   std::vector<uint8_t> linear(sampleBytes);
   void* mapped=nullptr;
   check(map(dev,sampleMemory[3],0,linear.size(),0,&mapped));
   std::memcpy(linear.data(),mapped,linear.size());
   unmap(dev,sampleMemory[3]);
   BoundedFrameWriterCandidate::write(outputDirectory/("sample-resolved-frame-"+std::to_string(frame)+".rgba32f"),linear);
  }
  if(aoMask){
   std::vector<uint8_t> mask(aoMaskBytes),viewBytes(sizeof(aoView));
   void* mapped=nullptr;
   check(map(dev,aoMaskMemory,0,mask.size(),0,&mapped));
   std::memcpy(mask.data(),mapped,mask.size());
   unmap(dev,aoMaskMemory);
   std::memcpy(viewBytes.data(),&aoView,viewBytes.size());
   const auto label="ao-mask-frame-"+std::to_string(frame);
   BoundedFrameWriterCandidate::write(outputDirectory/(label+".r32f"),mask);
   BoundedFrameWriterCandidate::write(outputDirectory/(label+".view"),viewBytes);
  }
  if(aoFrontReadback){
   std::vector<uint8_t> front(aoFrontBytes);
   void* mapped=nullptr;
   check(map(dev,aoReadbackMemory,0,front.size(),0,&mapped));
   std::memcpy(front.data(),mapped,front.size());
   unmap(dev,aoReadbackMemory);
   BoundedFrameWriterCandidate::write(outputDirectory/("ao-front-frame-"+std::to_string(frame)+".rgba32f"),front);
  }
  if(captureFrames){std::vector<uint8_t>rgba(size_t(outputWidth)*outputHeight*4);void*mapped=nullptr;check(map(dev,readbackMemory,0,rgba.size(),0,&mapped));std::memcpy(rgba.data(),mapped,rgba.size());unmap(dev,readbackMemory);if(blendMode){size_t center=(size_t(outputHeight/2)*outputWidth+outputWidth/2)*4;unsigned red=blendMode==6?128:blendMode==5?64:blendMode==3?255:blendMode==2?128:0;unsigned green=blendMode==6?64:blendMode==5?128:0;unsigned blue=(blendMode==5||blendMode==6)?63:255-red;for(size_t component=0;component<4;++component){unsigned expected=component==0?red:component==1?green:component==2?blue:255;if(std::abs(int(rgba[center+component])-int(expected))>1)throw std::runtime_error("GPU blend/depth pixel mismatch");}std::cout<<"GPU blend mode="<<blendMode<<" center_rgba="<<unsigned(rgba[center])<<","<<unsigned(rgba[center+1])<<","<<unsigned(rgba[center+2])<<","<<unsigned(rgba[center+3])<<" expected="<<red<<","<<green<<","<<blue<<",255 tolerance=1\n";}size_t changed=0;for(size_t n=0;n<rgba.size();n+=4)if(rgba[n]!=13||rgba[n+1]!=13||rgba[n+2]!=20)++changed;if(!frozenScene&&modelVisible&&changed<1000)throw std::runtime_error("draw produced no substantial geometry");auto outputPath=outputDirectory/(hasFrameInputs?("vulkan-retained-frame-"+std::to_string(frame)+".rgba"):blendMode?("vulkan-controlled-blend-"+std::to_string(blendMode)+".rgba"):cameraPathSize?"mamagen-vulkan-session-camera-v1.rgba":"mamagen-vulkan-blended-draw-v1.rgba");if(GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_SAVE_FAILURE_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_SNAPSHOT_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_SNAPSHOT_LOAD_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_HISTORY_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_TEXTURE_HISTORY_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_IMPORT_HISTORY_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_SCALE_CONTROL_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_IMPORT_CONTROL_TEST",nullptr,0)||GetEnvironmentVariableA("SFM64_DIAGNOSTIC_OBJ_TEXTURE_CONTROL_TEST",nullptr,0))BoundedFrameWriterCandidate::write(outputDirectory/("vulkan-retained-submission-"+std::to_string(renderedFrameCount-1)+".rgba"),rgba);if(frameWriter){frameWriter->submit(outputPath,std::move(rgba));++asyncWrites;}else BoundedFrameWriterCandidate::write(outputPath,rgba);std::cout<<"Vulkan indexed model draw passed triangles="<<indices.size()/3<<" model_visible="<<modelVisible<<" changed_pixels="<<changed<<" output="<<outputWidth<<"x"<<outputHeight<<" RGBA frame="<<frame<<"\n";}else std::cout<<"Vulkan GPU-only model frame="<<frame<<" pixel_verification=disabled\n";if(hasFrameInputs){auto frameEnd=FrameClock::now();if(frozenScene){const auto&profile=frozenScene->profile;std::cout<<"scene_profile frame="<<frame<<" evaluation_ms="<<profile.evaluation<<" poses_ms="<<profile.poses<<" geometry_ms="<<profile.geometry<<" materials_ms="<<profile.materials<<" upload_preparation_ms="<<profile.upload<<" decoration_ms="<<profile.decoration<<" sample_scope="<<((frame||iteration)?"current":"bootstrap")<<"\n";}std::cout<<"frame_profile frame="<<frame<<" cpu_prepare_ms="<<cpuPreparationMs<<" acquire_upload_ms="<<frameMs(acquireStart,acquireEnd)<<" fence_wait_ms="<<frameMs(fenceStart,fenceEnd)<<" readback_output_ms="<<frameMs(outputStart,frameEnd)<<" frame_wall_ms="<<frameMs(frameStart,frameEnd)<<"\n";}
  }
 }std::cout<<"preparation_worker_threads="<<(preparationWorker?1:0)<<" lifetime=retained queue_capacity=1\n";std::cout<<"retained_gpu_material_cache_entries="<<materialCache.size()<<" upload_state=submitted_same_queue\n";std::cout<<"eye_candidate_enabled="<<eyeCandidate<<" eye_draw_calls="<<eyeDraws<<" native_eye_parity=unverified\n";if(frameWriter)frameWriter->flush();if(hasFrameInputs)std::cout<<"retained Vulkan sequence passed frames="<<renderedFrameCount<<" available_frames="<<frameCount<<" geometry_allocations="<<geometryAllocations<<" material_uploads="<<materialUploadBatches<<" render_targets="<<renderTargetAllocations<<" gpu_wait=submission_fence fence_waits="<<submissionFenceWaits<<" queue_idle_waits=0 wait_scope=draw_only preparation_tasks="<<preparationTasks<<" max_prepared_ahead=1 retained_geometry_workers="<<(sceneRequested?geometryWorkers:deformationPool->workerCount())<<" gpu_readback_copies="<<readbackCopies<<" capture_frames="<<captureFrames<<" async_output_writes="<<asyncWrites<<" pending_output_bound=1 native_full_parity=unverified\n";cleanup();
 }catch(...){cleanup();throw;}
}




