#include "retained_scene_material_gpu_cache_candidate.h"
#include <iostream>
static unsigned alive=0,retired=0;
struct Images {struct Entry{unsigned set;};std::vector<Entry>entries;Images(){++alive;}~Images(){--alive;}void upload(int){}};
static void need(bool b,const char*m){if(!b)throw std::runtime_error(m);}
int main(){try{static_assert(sizeof(void*)==8,"x64");unsigned serial=0;RetainedSceneMaterialGpuCacheCandidate<Images>cache([&](const auto&input){auto p=std::make_unique<Images>();for(const auto&m:input.materials){(void)m;p->entries.push_back({++serial});}return p;});auto retire=[](const Images&)noexcept{++retired;};
 ModelRenderInputsCandidate persistent;persistent.materials.resize(1);auto*image=&cache.get(persistent);
 std::shared_ptr<ModelRenderInputsCandidate> previous;std::weak_ptr<const ModelRenderInputsCandidate>old;
 for(unsigned frame=0;frame<128;++frame){auto current=std::make_shared<ModelRenderInputsCandidate>();current->materials.resize(1);cache.get(*current,current);old=previous;previous.reset();cache.retireUnusedOwned(retire);if(frame)need(old.expired(),"completed old owner released");need(cache.size()==2&&alive==2,"persistent plus current bounded");
  cache.recordUploads(1);bool rejected=false;try{cache.retireUnusedOwned(retire);}catch(const std::runtime_error&){rejected=true;}need(rejected,"recording retirement refused");cache.submitted();rejected=false;try{cache.retireUnusedOwned(retire);}catch(const std::runtime_error&){rejected=true;}need(rejected,"pending submission retirement refused");cache.completed();need(cache.retireUnusedOwned(retire)==0,"current CPU owner retained after GPU completion");previous=std::move(current);
 }
 old=previous;previous.reset();need(cache.retireUnusedOwned(retire)==1&&old.expired()&&retired==128&&cache.size()==1&&&cache.get(persistent)==image,"last owned entry retired, persistent input reused");
 auto unsubmitted=std::make_shared<ModelRenderInputsCandidate>();unsubmitted->materials.resize(1);cache.get(*unsubmitted,unsubmitted);unsubmitted.reset();cache.recordUploads(2);cache.discardRecording();need(cache.retireUnusedOwned(retire)==1,"discarded unsubmitted recording safely retired");
 std::cout<<"PASS frames=128 bounded_entries=2 pending_and_recording_refused=1 current_owner_retained=1 persistent_identity_reused=1 discarded_recording_retired=1 dependent_retire_callbacks="<<retired<<" GPU_execution=NOT_RUN\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what();return 1;}}
