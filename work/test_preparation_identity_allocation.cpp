#include <cstdlib>
#include <new>
#include <cstdint>
static thread_local int64_t failAfter=-1;
void*operator new(size_t n){if(failAfter>=0&&failAfter--==0)throw std::bad_alloc();auto*p=std::malloc(n?n:1);if(!p)throw std::bad_alloc();return p;}
void operator delete(void*p)noexcept{std::free(p);}
void operator delete(void*p,size_t)noexcept{::operator delete(p);}
void*operator new[](size_t n){return ::operator new(n);}
void operator delete[](void*p)noexcept{::operator delete(p);}
void operator delete[](void*p,size_t)noexcept{::operator delete(p);}
#define SFM64_IDENTITY_FIXTURE_ONLY
#include "test_retained_preparation_identity.cpp"
int main(){try{
 auto g=fixture();RetainedSessionSceneCandidate owner(g,0,{std::filesystem::current_path()},1);auto baseline=owner.sample(100,32,24);auto identity=baseline.preparationIdentity;
 unsigned replacementFailures=0;bool replaced=false;
 for(int64_t n=0;n<4096;++n){Graph incoming=g;bool failed=false;failAfter=n;try{owner.replaceSession(std::move(incoming),0);}catch(const std::bad_alloc&){failed=true;}failAfter=-1;
  if(failed){++replacementFailures;need(owner.ownsPreparationIdentity(identity),"allocation failure changed current generation");auto frame=owner.sample(100,32,24);need(frame.camera.rows==baseline.camera.rows&&frame.upload.indices==baseline.upload.indices,"replacement failure changed sampled scene");}
  else{need(!owner.ownsPreparationIdentity(identity),"successful replacement did not replace generation");replaced=true;break;}
 }need(replaced&&replacementFailures>=2,"replacement sweep completed including token allocations");
 identity=owner.sample(100,32,24).preparationIdentity;
 unsigned blankFailures=0;bool blankComplete=false;FilmTimelineStateCandidate state;
 for(int64_t n=0;n<4096;++n){bool failed=false;PreparedSessionSceneCandidate next;failAfter=n;try{next=owner.sampleTimeline(2000,32,24,state);}catch(const std::bad_alloc&){failed=true;}failAfter=-1;
  need(owner.ownsPreparationIdentity(identity),"blank failure changed generation");if(failed){++blankFailures;need(!next.preparationIdentity,"failed blank frame published identity");}else{need(next.preparationIdentity&&next.preparationIdentity->outputTick()==2000,"blank recovery identity");blankComplete=true;break;}
 }need(blankComplete&&blankFailures>=2,"blank sweep completed including token allocations");
 unsigned sceneFailures=0;bool sceneComplete=false;
 for(int64_t n=0;n<4096;++n){bool failed=false;PreparedSessionSceneCandidate next;failAfter=n;try{next=owner.sample(100,32,24);}catch(const std::bad_alloc&){failed=true;}failAfter=-1;need(owner.ownsPreparationIdentity(identity),"scene failure changed preceding generation");if(failed){++sceneFailures;need(!next.preparationIdentity,"failed scene frame published identity");}else{need(next.preparationIdentity&&next.camera.rows==baseline.camera.rows&&next.upload.indices==baseline.upload.indices,"scene recovery changed frame");sceneComplete=true;break;}}
 need(sceneComplete&&sceneFailures>=2,"scene sweep completed");std::cout<<"PASS replacement_allocation_failures="<<replacementFailures<<" blank_allocation_failures="<<blankFailures<<" scene_allocation_failures="<<sceneFailures<<" previous_identity_preserved=1 failed_frame_not_published=1 recovery_rendering_equal=1 scope=SYNTHETIC_NO_ASSETS\n";return 0;
 }catch(const std::exception&e){failAfter=-1;std::cerr<<e.what()<<'\n';return 1;}}
