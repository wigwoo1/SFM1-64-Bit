#define main precedingScopeMain
#include "test_material_store_session_scope.cpp"
#undef main
#define DMX_GRAPH_NO_MAIN
#include "dmx_graph.cpp"
#include "owned_model_material_render_inputs_candidate.h"
#include "material_equals_proxy_candidate.h"
#include "gameinfo_mounts_candidate.h"
#include "session_render_root_candidate.h"
#ifdef SFM64_OWNED_RENDER_GPU_TEST
void ownedRenderGpuCheckCandidate(const OwnedModelMaterialRenderInputsCandidate&,const PreparedSessionSceneCandidate&,const char*,const char*);
#endif
static MaterialTextureReferenceCandidate textureFixture(){
 std::vector<uint8_t>b(96);auto put=[&](size_t o,uint32_t v){std::memcpy(b.data()+o,&v,4);};auto half=[&](size_t o,uint16_t v){std::memcpy(b.data()+o,&v,2);};put(0,0x00465456);put(4,7);put(8,2);put(12,80);half(16,2);half(18,1);half(24,2);half(63,1);b[56]=1;const std::array<uint8_t,16>pixels{11,22,33,255,44,55,66,255,99,88,77,255,150,140,130,255};std::copy(pixels.begin(),pixels.end(),b.begin()+80);
 return MaterialTextureReferenceCandidate::ordinary(MaterialTextureResourceCandidate::fromVtf("fixture/animated",b));
}
static SfmModelGeometryCandidate meshFixture(){
 SfmModelGeometryCandidate g;g.materials.names={"fixture/packet","fixture/packet"};g.materials.directories={""};g.materials.skins={{0,1},{1,0}};g.bodyModelCounts={2};g.bodyBases={1};g.geometry.vertices.resize(6);
 // Reversed decoded order tests the independent prebind traversal explicitly.
 for(uint32_t model=0;model<2;++model)for(uint32_t mesh:{1u,0u,2u}){SfmModelMeshGeometryCandidate m;m.model=model;m.mesh=mesh;m.material=mesh==1?1:0;m.triangles={{{mesh,mesh+1,mesh+2}}};g.meshes.push_back(m);}return g;
}
int main(int argc,char**argv){try{static_assert(sizeof(void*)==8,"x64");
#ifdef SFM64_OWNED_RENDER_GPU_TEST
 need(argc==5,"session gameinfo shader-directory fresh-output-directory required");
#else
 need(argc==3,"read-only session and gameinfo arguments required");
#endif
 auto graph=loadGraph(argv[1]);auto root=sessionRenderRootCandidate(graph);auto bytes=readBinaryAssetCandidate(argv[2]);auto content=std::filesystem::path(argv[2]).parent_path();auto mounts=gameinfoMountsCandidate(std::string(bytes.begin(),bytes.end()),content,content.parent_path());
 RetainedSessionSceneCandidate owner(graph,root,mounts,1,true,true);auto frame=owner.sample(50000,32,24);need(!frame.modelInstances.empty(),"admitted source owner");const auto instance=frame.modelInstances[0];SessionRenderModelCandidate model{};const auto&source=instance->source();model.id=source.modelId;model.placement.asset=source.asset;model.skin=sessionModelSkinCandidate(graph,model.id);model.body=sessionModelBodyCandidate(graph,model.id);model.proxyContext=source.proxyContext;
 // Capture requires the graph skin/body; this authored geometry supports those
 // selections without claiming that it was decoded from the benchmark asset.
 auto geometry=meshFixture();auto plan=modelMaterialMeshVisitsCandidate(geometry,1,1);need(plan.visitTextures==std::vector<uint32_t>({1,0})&&plan.meshes.size()==3&&plan.meshes[0].visit==1&&plan.meshes[1].visit==0&&plan.meshes[2].visit==0,"skin/body mapping and repeated texture visit");
 Store store;Store::Id id=0;need(store.createFileMaterial("fixture/packet","fixture",id),"create file material");SourceMaterialPatchNodeCandidate definition;definition.key="UnlitGeneric";definition.children={{"$basetexture",1,"fixture/animated"},{"$frame",2,"",0},{"$gammacolorread",2,"",1},{"$linearwrite",2,"",1},{"__owned_proxy_next",2,"",1},{"__owned_proxy_last",2,"",0}};
 SourceMaterialPatchNodeCandidate proxies;proxies.key="Proxies";for(auto p:{std::pair<const char*,const char*>{"$frame","__owned_proxy_next"},{"__owned_proxy_next","__owned_proxy_last"}}){SourceMaterialPatchNodeCandidate n;n.key="Equals";n.children={{"resultVar",1,p.first},{"srcVar1",1,p.second}};proxies.children.push_back(n);}definition.children.push_back(proxies);
 MaterialObjectParameterOptionsCandidate options;options.externalSource=&definition;options.proxyFactory=std::make_shared<MaterialEqualsProxyFactoryCandidate>();need(store.initializeParameters(id,options)&&store.increment(id),"initialize actual Equals");auto token=ModelMaterialResourceBindingCandidate::checked(store,id);need(bool(token),"binding");
 auto texture=textureFixture();std::weak_ptr<const MaterialTextureResourceCandidate>weak=texture.resource();MaterialTextureResolverCandidate resolver=[texture](const auto&name)->std::optional<MaterialTextureReferenceCandidate>{return name&&*name=="fixture/animated"?std::optional<MaterialTextureReferenceCandidate>{texture}:std::nullopt;};
 MaterialSessionOverrideInputCandidate base;base.name="$basetexture";base.typeFlags=5;base.textureName="fixture/animated";
 MaterialSessionOverrideInputCandidate matrix;matrix.name="$basetexturetransform";matrix.typeFlags=14;matrix.words[0]=matrix.words[5]=matrix.words[10]=matrix.words[15]=0x3f800000;matrix.words[3]=0x3e800000;matrix.words[7]=0x3f000000;
 std::vector<Store::SessionEntry>rows{{id,{base,matrix,scalar("$alpha",3,0x3f000000)}}};
 auto captured=captureOwnedModelMaterialPrebindCandidate(store,owner,frame,instance,graph,model,geometry,{*token,*token},rows,{},0,{},resolver);need(bool(captured),"capture owned model/frame packet");
 auto converted=prepareOwnedModelMaterialRenderInputsCandidate(*captured);need(bool(converted),"convert admitted UnlitGeneric profile");const auto&input=*converted->inputs;
 need(input.materials.size()==2&&input.ranges.size()==3&&input.ranges[0].materialIndex==1&&input.ranges[1].materialIndex==0&&input.ranges[2].materialIndex==0,"alias visits split and repeated texture meshes reuse visit slot");
 need(input.materials[0].image.rgba==std::vector<uint8_t>({99,88,77,255,150,140,130,255})&&input.materials[1].image.rgba==std::vector<uint8_t>({11,22,33,255,44,55,66,255})&&input.materials[0].preparedBase.frame==1&&input.materials[1].preparedBase.frame==0,"evaluated frame selects exact authored pixels");
 need(input.materials[0].baseTextureTransform==MaterialUvTransformCandidate({1,0,.25f,0,0,1,.5f,0})&&input.materials[0].translucent,"typed matrix and alpha carried");
 SceneMaterialInputsCandidate groups;groups.appendOwned(converted->inputs);auto draws=prepareSceneMaterialDrawInputsCandidate(groups,{});need(draws[0].alpha==std::vector<float>({.5f,.5f}),"existing draw preparation reads evaluated alpha");
 need(converted->packet->instance==instance&&captured->draw.steps[0].parameters.material.parameters.values[7].value.numeric.integer==1,"source packet unmodified and owner retained");
#ifdef SFM64_OWNED_RENDER_GPU_TEST
 ownedRenderGpuCheckCandidate(*converted,frame,argv[3],argv[4]);
#endif
 // Refusal cannot replace the caller's preceding successful publication.
 const auto previous=converted->inputs;unsigned rejected=0;
 auto refuse=[&](auto bad){need(!prepareOwnedModelMaterialRenderInputsCandidate(bad),"unsupported/malformed packet refused");need(converted->inputs==previous&&previous->materials[0].image.rgba[0]==99,"previous input preserved on refusal");++rejected;};
 for(unsigned mode=0;mode<12;++mode){auto bad=*captured;auto&state=bad.draw.steps[0].parameters;auto&v=state.material.parameters.values;
  switch(mode){case 0:state.material.shader="VertexLitGeneric";break;case 1:v[14].texture=texture;break;case 2:v[0].value.numeric.integer|=0x80;break;case 3:v[7].value.numeric.integer=2;break;case 4:(*v[8].matrix)[2]=0x3f800000;break;case 5:v[5].value.numeric.vector[0]=0x7f800000;break;case 6:bad.selection.visits[1].textureIndex=bad.selection.visits[0].textureIndex;break;case 7:bad.meshes.meshes[0].visit=99;break;case 8:bad.draw.steps[0].material=UINTPTR_MAX;break;case 9:bad.draw.steps[0].writes.push_back({14,0,0,{}});break;case 10:v[62].value.numeric.integer=2;break;case 11:bad.instance.reset();break;}refuse(std::move(bad));}
 unsigned failures=0;bool completed=false;for(int64_t n=0;n<32768;++n){failAfter=n;auto result=prepareOwnedModelMaterialRenderInputsCandidate(*captured);failAfter=-1;if(result){completed=true;break;}++failures;need(converted->inputs==previous&&captured->draw.steps[0].parameters.material.parameters.values[7].value.numeric.integer==1,"failed conversion preserves source/preceding publication");}need(completed&&failures>20,"conversion allocation sweep completed");
 resolver={};texture={};captured.reset();need(!weak.expired()&&converted->packet->instance->sample()==frame.preparationIdentity,"typed resources and sample remain owned");
 std::cout<<"PASS owned_render_conversion alias_slots=2 mesh_ranges=3 exact_frame_pixels=2 typed_uv_alpha=1 skin_body_mapping=1 rejected="<<rejected<<" allocation_failures="<<failures<<" previous_publication_preserved=1 runtime_entity=UNKNOWN shader=UnlitGeneric_WHITE_SUBSET original_pixels=UNVERIFIED GPU_draw=NOT_RUN\n";return 0;
 }catch(const std::exception&e){failAfter=-1;std::cerr<<e.what()<<'\n';return 1;}}
