#pragma once
// TEST ONLY observe the existing private reference failure without preventing it.
// Does not implement native failure policy or claim a supported original caller.
#include "map_whitelist_composition_test_fixture.h"
struct WhitelistTrackingFailureReferenceFixture:MapWhitelistCompositionReferenceFixture {
 using Base=MapWhitelistCompositionReferenceFixture;
 inline static WhitelistTrackingFailureReferenceFixture* trackingObserver=nullptr;
 std::ofstream trace;std::string filename,sourceId,destinationId;uint32_t copyFrame=0,openFrame=0,openContext=0;unsigned evidenceCount=0;
 explicit WhitelistTrackingFailureReferenceFixture(WholeOuterStartupReferenceFixture& o):Base(o){require(!trackingObserver&&o.profile==0,"exclusive real disabled-tracking startup profile");trackingObserver=this;}
 ~WhitelistTrackingFailureReferenceFixture(){trackingObserver=nullptr;}
 static void observeTracking(unsigned slot,CONTEXT& c){auto& f=*trackingObserver;auto* stack=reinterpret_cast<void*>(c.Esp);const auto ip=c.Eip;
  if(ip==f.fsBase+0x1b9c8){require(!f.copyFrame&&c.Esi==uintptr_t(f.fs)+0x170&&c.Eax==0,"genuine initial lookup miss on copied tracker");f.copyFrame=c.Ebp;auto* frame=reinterpret_cast<void*>(c.Ebp);f.destinationId=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(frame,8)));f.filename=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(frame,12)));f.sourceId=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(frame,16)));emit(f.trace,uint32_t(0));emit(f.trace,c.Eax);text(f.trace,f.destinationId);text(f.trace,f.filename);text(f.trace,f.sourceId);++f.evidenceCount;}
  else if(ip==f.fsBase+0x1b6e0){require(c.Ecx==uintptr_t(f.fs)+0x170,"actual tracker refresh receiver");const auto name=std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))));const auto id=std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8))));emit(f.trace,uint32_t(1));emit(f.trace,uint32_t(rd<uint32_t>(stack,0)-f.fsBase));text(f.trace,name);text(f.trace,id);++f.evidenceCount;}
  else if(ip==f.fsBase+0x17a0){require(!f.openContext&&rd<uint32_t>(reinterpret_cast<void*>(c.Ecx),0)==uintptr_t(f.fs)&&rd<uint32_t>(f.fs,0x1d4)==0,"actual opened-file tracking callback sees disabled flag");f.openContext=c.Ecx;f.openFrame=c.Esp-4;emit(f.trace,uint32_t(2));emit(f.trace,uint32_t(0));++f.evidenceCount;auto next=PrivateX86BoundaryObserverFixture::active->entries;next[2]=uint32_t(f.fsBase+0x185b);points(c,next);}
  else if(ip==f.fsBase+0x185b){require(f.openContext&&c.Esi==f.openContext&&c.Ebp==f.openFrame&&rd<uint32_t>(f.fs,0x1d4)==0,"real disabled-tracking branch reaches original early return");emit(f.trace,uint32_t(3));emit(f.trace,uint32_t(0));++f.evidenceCount;f.openContext=0;auto next=PrivateX86BoundaryObserverFixture::active->entries;next[2]=uint32_t(f.fsBase+0x17a0);points(c,next);}
  else if(ip==f.fsBase+0x1ba24){require(f.copyFrame&&c.Ebp==f.copyFrame&&c.Edi==0&&rd<uint32_t>(reinterpret_cast<void*>(c.Ebp),12)==0&&rd<uint32_t>(f.fs,0x1a0)==0,"real failed refresh retains initial null local and empty tracker");emit(f.trace,uint32_t(4));emit(f.trace,uint32_t(0));emit(f.trace,c.Edi);emit(f.trace,rd<uint32_t>(f.fs,0x1a0));++f.evidenceCount;f.image.verify();for(auto* module:providerList)module->verify();f.outer.owners.verify();}
  else{Base::observe(slot,c);if(ip==0x101b3360){require(rd<uint32_t>(f.fs,0x1d4)==0,"actual complete startup-selected tracking disabled");points(c,{{uint32_t(f.fsBase+0x1b9c8),uint32_t(f.fsBase+0x1ba24),uint32_t(f.fsBase+0x17a0),uint32_t(f.fsBase+0x1b6e0)}});}}
  f.trace.flush();require(bool(f.trace),"failure evidence flushed before genuine fault");c.EFlags|=0x10000;
 }
 void runObserved(const char* wire);
};
