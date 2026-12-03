#pragma once
// TEST ONLY named extension of the frozen whole-map reference. Four breakpoint
// slots observe real enumeration/policy execution; no callee returns replaced.
#include "map_whitelist_composition_test_fixture.h"
struct MountedWhitelistObservationReferenceFixture:MapWhitelistCompositionReferenceFixture {
 using Base=MapWhitelistCompositionReferenceFixture;
 struct Frame {unsigned depth;std::string id;};std::map<uint32_t,Frame> frames;
 std::ofstream trace;unsigned step=0;uint32_t callbackReturn=0;unsigned callbackDepth=0;std::string callbackName,callbackId;
 inline static MountedWhitelistObservationReferenceFixture* mounted=nullptr;
 explicit MountedWhitelistObservationReferenceFixture(WholeOuterStartupReferenceFixture& o):Base(o){require(!mounted,"one mounted observer");mounted=this;}
 ~MountedWhitelistObservationReferenceFixture(){mounted=nullptr;}
 std::vector<std::string> ids(uint32_t address){
  auto* tree=reinterpret_cast<void*>(uintptr_t(address));auto* data=reinterpret_cast<const uint8_t*>(uintptr_t(rd<uint32_t>(tree,4)));const auto count=rd<uint32_t>(tree,20),capacity=rd<uint32_t>(tree,8);require(count<=capacity&&capacity<64,"actual finite path-ID set");std::vector<std::string> result;std::vector<uint32_t> seen;
  auto index=reinterpret_cast<uint32_t(__thiscall*)(void*)>(fsBase+0x7070)(tree);while(index!=UINT32_MAX){require(index<capacity&&seen.size()<count&&std::find(seen.begin(),seen.end(),index)==seen.end(),"acyclic original ID tree");seen.push_back(index);const auto* node=data+index*24;auto* label=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(node,16)));require(label&&std::strlen(label)<64,"bounded actual path-ID label");result.emplace_back(label);index=reinterpret_cast<uint32_t(__thiscall*)(void*,uint32_t)>(fsBase+0x7110)(tree,index);}require(result.size()==count&&std::is_sorted(result.begin(),result.end()),"entire ordered path-ID set");return result;
 }
 static void observeMounted(unsigned slot,CONTEXT& c){auto& f=*mounted;auto* stack=reinterpret_cast<void*>(c.Esp);const auto ip=c.Eip;
  if(ip==f.fsBase+0x10ca0){require(c.Ecx==uintptr_t(f.fs),"actual recursive filesystem receiver");const auto ret=rd<uint32_t>(stack,0);unsigned depth=0;if(ret!=f.fsBase+0x1111c){require(ret==f.fsBase+0x10e79&&f.frames.count(c.Ebp),"actual recursive parent frame");depth=f.frames.at(c.Ebp).depth+1;}auto filename=std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))));auto mode=rd<uint32_t>(stack,8);require(rd<uint32_t>(stack,12)==rd<uint32_t>(serverObject,0x1427c)+128,"real embedded policy borrowed by recursive worker");auto ids=f.ids(rd<uint32_t>(stack,16));f.frames[c.Esp-4]={depth,{}};emit(f.trace,uint32_t(0));emit(f.trace,f.step);emit(f.trace,depth);text(f.trace,filename);emit(f.trace,mode);emit(f.trace,uint32_t(ids.size()));for(const auto& id:ids)text(f.trace,id);if(!depth)f.requests.requested(filename,mode);}
  else if(ip==f.fsBase+0x103d0){require(c.Ecx==uintptr_t(f.fs)&&f.frames.count(c.Ebp),"real scoped find from observed worker");auto pattern=std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4))));auto id=std::string(reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,8))));auto& frame=f.frames.at(c.Ebp);frame.id=id;emit(f.trace,uint32_t(1));emit(f.trace,f.step);emit(f.trace,frame.depth);text(f.trace,pattern);text(f.trace,id);}
  else if(ip==0x101b3540){require(!f.callbackReturn&&f.frames.count(c.Ebp)&&rd<uint32_t>(stack,0)==f.fsBase+0x10e8e,"policy called from real file candidate branch");f.callbackReturn=rd<uint32_t>(stack,0);f.callbackDepth=f.frames.at(c.Ebp).depth;f.callbackId=f.frames.at(c.Ebp).id;f.callbackName=reinterpret_cast<const char*>(uintptr_t(rd<uint32_t>(stack,4)));f.requests.considered(f.callbackName);auto next=PrivateX86BoundaryObserverFixture::active->entries;next[1]=f.callbackReturn;points(c,next);}
  else if(f.callbackReturn&&ip==f.callbackReturn){emit(f.trace,uint32_t(2));emit(f.trace,f.step);emit(f.trace,f.callbackDepth);text(f.trace,f.callbackName);text(f.trace,f.callbackId);emit(f.trace,uint32_t((c.Eax&255)!=0));f.callbackReturn=0;auto next=PrivateX86BoundaryObserverFixture::active->entries;next[1]=0x101b3540;points(c,next);}
  else{Base::observe(slot,c);if(ip==0x101b3360){++f.step;f.frames.clear();points(c,{{uint32_t(f.fsBase+0x103d0),0x101b3540,uint32_t(f.fsBase+0x10ca0),uint32_t(f.timer)}});}}
  c.EFlags|=0x10000;
 }
 // Reuse the frozen run/lifetimes with a separately named entry trampoline.
 // The authored run is copied mechanically by the new probe build preparation;
 // its sole observer substitution is observeMounted,not original function code.
 void runObserved(const char* wire);
};
