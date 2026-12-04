#define DMX_GRAPH_NO_MAIN
#include "dmx_graph.cpp"
#include "live_session_scene_candidate.h"
#include "prepared_session_scene_candidate.h"
#include <iostream>

static void need(bool value,const char*message){if(!value)throw std::runtime_error(message);}

static Value word(uint32_t value){Value v;v.wire.resize(4);std::memcpy(v.wire.data(),&value,4);return v;}
static Graph graphFixture(){
    Graph graph;graph.strings={"DmeGameModel","model","modelName","skin","body","bones"};
    for(uint32_t n=0;n<3;++n){
        Element element{};element.type=0;element.name=1;element.id[0]=char(n+1);element.id[15]=char(0x40+n);
        Value asset;asset.text=n==2?"*inline/test":"models/test/shared.mdl";
        element.attributes.push_back({2,5,{std::move(asset)}});
        element.attributes.push_back({3,2,{word(0)}});
        element.attributes.push_back({4,2,{word(0)}});
        element.attributes.push_back({5,15,{}});
        graph.elements.push_back(std::move(element));
    }
    return graph;
}
static SessionRenderSceneCandidate sceneFixture(const Graph&graph){
    SessionRenderSceneCandidate scene{};scene.shot=17;scene.width=32;scene.height=24;
    scene.viewProjection.rows[0]=1.f;scene.viewProjection.rows[5]=1.f;scene.viewProjection.rows[10]=1.f;scene.viewProjection.rows[15]=1.f;
    for(uint32_t id=0;id<3;++id){
        SessionRenderModelCandidate model{};model.id=id;model.skin=0;model.body=0;model.visible=true;
        model.placement.asset=graph.elements[id].attributes[0].values[0].text;
        model.placement.matrix.rows[0]=1.f;model.placement.matrix.rows[5]=1.f;model.placement.matrix.rows[10]=1.f;model.placement.matrix.rows[15]=1.f;
        model.placement.matrix.rows[3]=float(id*3);
        model.proxyContext=readSessionModelProxyContextCandidate(graph,id);
        scene.models.push_back(std::move(model));
    }
    return scene;
}
static SceneMaterialInputsCandidate inputGroups(){
    SceneMaterialInputsCandidate inputs;
    auto shared=std::make_shared<ModelRenderInputsCandidate>();
    inputs.owners={shared,shared,shared};
    inputs.entries={shared.get(),shared.get()};inputs.alpha.resize(2);
    inputs.entries.push_back(shared.get());inputs.alpha.emplace_back();
    return inputs;
}
static void snapshotChecks(){
    auto graph=graphFixture();auto scene=sceneFixture(graph);auto inputs=inputGroups();
    auto snapshots=captureSessionModelSourceSnapshotsCandidate(graph,scene.models,inputs);
    need(snapshots.size()==3,"one snapshot per original model group");
    need(snapshots[0].modelId==0&&snapshots[1].modelId==1&&snapshots[2].modelId==2,"model IDs retained");
    need(snapshots[0].guid!=snapshots[1].guid&&snapshots[0].asset==snapshots[1].asset,"shared asset has distinct GUID identity");
    need(snapshots[0].materialInputGroup==0&&snapshots[1].materialInputGroup==1&&snapshots[2].materialInputGroup==2,"material group association retained");
    need(snapshots[0].proxyContext.knownOrdinaryModelSource()&&snapshots[1].proxyContext.knownOrdinaryModelSource(),"ordinary source context preserved");
    need(!snapshots[2].proxyContext.knownOrdinaryModelSource(),"inline source remains unknown");
    for(const auto&snapshot:snapshots)need(!snapshot.proxyContext.gameEntityPresent().has_value(),"runtime entity observation remains unknown");
    auto copied=snapshots;auto moved=std::move(copied);
    graph.elements[0].id[0]='x';graph.elements[0].attributes[0].values[0].text="mutated";
    graph.elements[1].id[0]='y';graph.elements[1].attributes[0].values[0].text="mutated-again";
    need(moved[0].guid[0]==1&&moved[1].guid[0]==2&&moved[0].asset=="models/test/shared.mdl"&&moved[1].asset=="models/test/shared.mdl","snapshot copies own GUID and asset strings");
    auto moreInputs=inputs;moreInputs.appendOwned(std::make_shared<ModelRenderInputsCandidate>());
    need(moreInputs.size()==4&&moved.size()==3&&moved[0].materialInputGroup==0&&moved[1].materialInputGroup==1&&moved[2].materialInputGroup==2,"appended non-session group does not shift or invent snapshots");
    PreparedSessionSceneCandidate blank{};need(blank.modelSourceSnapshots.empty(),"blank prepared frame has no model source records");

    auto goodGraph=graphFixture();auto badScene=sceneFixture(goodGraph);badScene.models[1].proxyContext=badScene.models[0].proxyContext;
    bool rejected=false;try{(void)captureSessionModelSourceSnapshotsCandidate(goodGraph,badScene.models,inputGroups());}catch(const std::runtime_error&){rejected=true;}
    need(rejected,"mismatched ordinary source context is rejected");
    badScene=sceneFixture(goodGraph);badScene.models[2].id=UINT32_MAX;rejected=false;
    try{(void)captureSessionModelSourceSnapshotsCandidate(goodGraph,badScene.models,inputGroups());}catch(const std::runtime_error&){rejected=true;}
    need(rejected,"invalid model index is rejected");
    badScene=sceneFixture(goodGraph);badScene.models[0].placement.asset="models/test/wrong.mdl";rejected=false;
    try{(void)captureSessionModelSourceSnapshotsCandidate(goodGraph,badScene.models,inputGroups());}catch(const std::runtime_error&){rejected=true;}
    need(rejected,"ordinary source asset mismatch is rejected");
    auto malformed=goodGraph;malformed.elements[0].attributes.push_back(malformed.elements[0].attributes[0]);rejected=false;
    try{(void)captureSessionModelSourceSnapshotsCandidate(malformed,sceneFixture(malformed).models,inputGroups());}catch(const std::runtime_error&){rejected=true;}
    need(rejected,"duplicate modelName remains rejected by existing graph helper");
    auto wrongGroups=inputGroups();wrongGroups.entries.pop_back();wrongGroups.alpha.pop_back();rejected=false;
    try{(void)captureSessionModelSourceSnapshotsCandidate(goodGraph,sceneFixture(goodGraph).models,wrongGroups);}catch(const std::runtime_error&){rejected=true;}
    need(rejected,"material group count mismatch is rejected");
    for(unsigned mode=0;mode<6;++mode){auto changed=goodGraph;auto captured=sceneFixture(changed);switch(mode){
      case 0:changed.elements[0].id[7]=42;break;
      case 1:captured.models[0].proxyContext={};break;
      case 2:changed.elements[0].attributes[0].values[0].text=std::string("a\0b",3);captured.models[0].placement.asset=std::string("a\0b",3);break;
      case 3:changed.elements[0].attributes[0].type=3;break;
      case 4:changed.elements[0].attributes[0].values.clear();break;
      case 5:changed.elements[0].attributes[0].name=UINT32_MAX;break;}
      rejected=false;try{(void)captureSessionModelSourceSnapshotsCandidate(changed,captured.models,inputGroups());}catch(const std::exception&){rejected=true;}need(rejected,"stale GUID, missing ordinary context or malformed source rejected");}
}

static PreparedSessionSceneCandidate prepareAndReleaseOwners(const std::filesystem::path&temporary){
    auto graph=graphFixture();auto scene=sceneFixture(graph);
    auto geometry=std::make_shared<SfmModelGeometryCandidate>();geometry->staticGeometry=true;geometry->bodyModelCounts={1};geometry->bodyBases={1};
    for(float x:{1.f,2.f,3.f}){std::array<uint8_t,48>vertex{};float position[3]={x,2.f,3.f};std::memcpy(vertex.data()+16,position,sizeof(position));geometry->geometry.vertices.push_back(vertex);}
    geometry->materials.names={"fixture/first","fixture/second"};geometry->materials.directories={""};geometry->materials.skins={{0,1}};
    for(int32_t material:{0,1}){SfmModelMeshGeometryCandidate mesh;mesh.mesh=uint32_t(material);mesh.material=material;mesh.triangles={{{0,1,2}}};geometry->meshes.push_back(mesh);}
    auto asset=[geometry](const std::string&)->const SfmModelGeometryCandidate&{return *geometry;};
    need(std::filesystem::is_directory(temporary)&&std::filesystem::is_empty(temporary),"fresh disposable fixture directory required");
    std::filesystem::create_directories(temporary/"materials/fixture");
    for(const char*name:{"first","second"}){std::ofstream file(temporary/"materials/fixture"/(std::string(name)+".vmt"));file<<"VertexLitGeneric { \"$color\" \"[.2 .4 .6]\" \"$alpha\" \""<<(std::string(name)=="first"?".5":"1")<<"\" }";need(bool(file),"write authored material");}
    SceneRenderInputsCacheCandidate materialCache({temporary},0,asset);GeometryDeformationWorkerPoolCandidate workers(1);
    auto skeleton=[&](const std::string&)->const std::vector<GeometryBoneCandidate>&{return geometry->bones;};
    auto baselinePoses=readSessionScenePosesCandidate(graph,scene,skeleton);
    auto baselineGeometry=prepareSceneGeometryCandidate(baselinePoses,asset,workers);
    auto baselineInputs=readSceneMaterialInputsCandidate(graph,scene.models,materialCache,{temporary});
    need(baselineInputs.entries[0]==baselineInputs.entries[1]&&baselineInputs.entries[1]!=baselineInputs.entries[2],"ordinary instances share only their matching immutable material cache input");
    auto baselineDraws=prepareSceneMaterialDrawInputsCandidate(baselineInputs,{temporary});
    auto baselineUpload=prepareSceneGpuUploadCandidate(baselineGeometry,baselineDraws,[](const auto&vertex){return double(vertex.position[2]);});
    std::vector<float>baselineAlpha;for(const auto&address:baselineUpload.materials)baselineAlpha.push_back(baselineDraws[address.model].alpha.at(address.material));
    auto decorate=[](const Graph&,const SessionRenderSceneCandidate&,const auto&,const auto&,PreparedSessionSceneCandidate&prepared){prepared.materialInputs.appendOwned(std::make_shared<ModelRenderInputsCandidate>());};
    auto prepared=prepareSessionSceneCandidate(graph,scene,asset,materialCache,workers,{temporary},false,false,{}, {},decorate);
    need(prepared.materialInputs.size()==4&&prepared.modelSourceSnapshots.size()==3,"prepared frame snapshot count excludes decoration group");
    need(prepared.modelSourceSnapshots[0].materialInputGroup==0&&prepared.modelSourceSnapshots[1].materialInputGroup==1&&prepared.modelSourceSnapshots[2].materialInputGroup==2,"prepared frame group indexes match pre-decoration inputs");
    need(prepared.upload.vertices.size()==baselineUpload.vertices.size()&&prepared.upload.indices==baselineUpload.indices&&prepared.upload.opaque.size()==baselineUpload.opaque.size()&&prepared.upload.translucent.size()==baselineUpload.translucent.size()&&prepared.upload.materials.size()==baselineUpload.materials.size(),"prepared geometry/index/draw/material counts match established path");
    for(size_t n=0;n<prepared.upload.vertices.size();++n)need(prepared.upload.vertices[n].position==baselineUpload.vertices[n].position&&prepared.upload.vertices[n].normal==baselineUpload.vertices[n].normal&&prepared.upload.vertices[n].uv==baselineUpload.vertices[n].uv,"prepared geometry values match established path");
    need(prepared.upload.vertices.size()==9&&prepared.upload.indices.size()==18&&prepared.upload.materials.size()==6&&prepared.materialAlpha==baselineAlpha&&baselineAlpha.size()==6,"nonempty geometry/index/material/alpha coverage");
    for(size_t n=0;n<prepared.upload.materials.size();++n)need(prepared.upload.materials[n].model==baselineUpload.materials[n].model&&prepared.upload.materials[n].material==baselineUpload.materials[n].material,"material slot order matches baseline");
    for(size_t n=0;n<prepared.upload.opaque.size();++n){const auto&a=prepared.upload.opaque[n];const auto&b=baselineUpload.opaque[n];need(a.model==b.model&&a.range==b.range&&a.firstIndex==b.firstIndex&&a.indexCount==b.indexCount&&a.materialIndex==b.materialIndex&&a.materialSlot==b.materialSlot,"opaque draw addressing matches baseline");}
    need(baselineAlpha==std::vector<float>({.5f,1.f,.5f,1.f,.5f,1.f})&&prepared.upload.opaque.size()==3&&prepared.upload.translucent.size()==3,"varied alpha and both draw classes exercised");
    for(size_t n=0;n<prepared.upload.translucent.size();++n){const auto&a=prepared.upload.translucent[n];const auto&b=baselineUpload.translucent[n];need(a.model==b.model&&a.range==b.range&&a.firstIndex==b.firstIndex&&a.indexCount==b.indexCount&&a.materialIndex==b.materialIndex&&a.materialSlot==b.materialSlot,"translucent draw addressing matches baseline");}
    need(prepared.materialInputs.entries[0]==prepared.materialInputs.entries[1]&&prepared.materialInputs.entries[1]!=prepared.materialInputs.entries[2],"prepared instances continue sharing immutable cached material input");
    need(prepared.camera.rows==scene.viewProjection.rows&&prepared.outputWidth==32&&prepared.outputHeight==24,"prepared camera and dimensions remain unchanged");
    return prepared;
}

int main(int argc,char**argv){try{
    need(argc==2,"usage: test_session_model_source_snapshots FRESH_DISPOSABLE_DIRECTORY");
    static_assert(sizeof(void*)==8,"native x64 test");snapshotChecks();
    auto prepared=prepareAndReleaseOwners(argv[1]);auto copied=prepared;auto moved=std::move(copied);
    need(moved.modelSourceSnapshots.size()==3&&moved.modelSourceSnapshots[0].asset=="models/test/shared.mdl"&&moved.modelSourceSnapshots[2].asset=="*inline/test","prepared frame snapshots survive graph/scene/cache destruction and frame copy/move");
    for(const auto&snapshot:moved.modelSourceSnapshots)need(!snapshot.proxyContext.gameEntityPresent().has_value(),"prepared frame does not invent runtime entity observations");
    std::cout<<"PASS prepared_model_source_snapshots=3 shared_asset_instances=2 distinct_ids_guids=1 group_indices=stable inline_unknown=1 runtime_entity=UNKNOWN owned_values=copy_move_and_graph_destruction decoration_groups=excluded geometry_upload_camera=unchanged\n";
    return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
