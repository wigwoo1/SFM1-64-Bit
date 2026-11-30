#pragma once
// Authored real I/O observations promoted unchanged from frozen file probe.
#ifndef _WIN64
struct IO {uint32_t handle=0,buffer=0,size=0,capacity=0,alignment=0,aligned=0,readCount=0,phase=0;};IO io;const Operation* operation=nullptr;void* fsObject=nullptr;uint32_t lastFilename=0x10336ba0;
void ioObservation(unsigned slot,CONTEXT& c){
 auto* frame=reinterpret_cast<void*>(uintptr_t(c.Ebp)-64);require(operation&&c.Edi==uintptr_t(fsObject)+4,"actual secondary filesystem receiver");
 if(slot==0){require(io.phase==0,"one real open per load");io.handle=c.Eax;require(bool(io.handle)==operation->exists,"real open success/missing");io.phase=io.handle?1:8;}
 else if(slot==1){if(c.Eip==0x10255389){require(io.phase==1&&rd<uint32_t>(frame,56)==io.handle,"alignment after open");io.size=rd<uint32_t>(frame,52);require(io.size==operation->contents.size(),"actual file size");io.aligned=(c.Eax&255)!=0;io.alignment=io.aligned?rd<uint32_t>(frame,60):0;c.Dr1=0x102553bb;PrivateX86BoundaryObserverFixture::active->entries[1]=0x102553bb;io.phase=2;}
  else{require(io.phase==2&&c.Eax,"real optimal buffer allocation");io.buffer=c.Eax;io.capacity=rd<uint32_t>(frame,60);auto wanted=io.size+2;if(io.aligned){require(io.alignment&&(io.alignment&(io.alignment-1))==0,"alignment power of two");wanted=(wanted+io.alignment-1)&~(io.alignment-1);}require(io.capacity==wanted,"exact optimal buffer capacity");c.Dr1=0x10255389;PrivateX86BoundaryObserverFixture::active->entries[1]=0x10255389;io.phase=3;}}
 else if(slot==2){require(io.phase==3&&c.Esi==io.buffer,"actual buffer passed to ReadEx");io.readCount=c.Eax;require(io.readCount==io.size&&std::memcmp(reinterpret_cast<void*>(io.buffer),operation->contents.data(),io.size)==0,"actual complete file read bytes");io.phase=4;}
 else{auto* f=PrivateX86BoundaryObserverFixture::active;if(c.Eip==0x102553eb){require(io.phase==4&&rd<uint32_t>(frame,56)==io.handle&&rd<uint8_t>(frame,75)==uint8_t(io.readCount!=0),"actual handle closed before parser");io.phase=5;c.Dr3=0x10255459;f->entries[3]=0x10255459;}
  else if(c.Eip==0x10255459){require(io.phase==5&&c.Esi==io.buffer,"same buffer reaches actual filesystem free");if(io.size)require(rd<uint16_t>(reinterpret_cast<void*>(io.buffer),io.size)==0,"two appended terminators");io.phase=6;c.Dr3=0x10255468;f->entries[3]=0x10255468;}
  else{require(io.phase==6,"actual optimal buffer release returned");io.phase=7;c.Dr3=0x102553eb;f->entries[3]=0x102553eb;}}
 c.EFlags|=0x10000;
}
#endif
