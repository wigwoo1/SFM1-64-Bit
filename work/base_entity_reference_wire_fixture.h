#pragma once
// Test-only reference32 wire encoder, shared by new composition probes.
// Caller provides require(), put() and the logical state header.
void encodeReferenceWire(uint8_t* p,const SourceBaseEntityInitialStateCandidate& state){
 // Explicit original32 comparison wire, never an owned runtime object layout.
 auto identity=[&](size_t at,uintptr_t value){require(value<=UINT32_MAX,"wire identity range");put<uint32_t>(p,at,uint32_t(value));};
 identity(0,state.primaryInterface);identity(12,state.network.primaryInterface);identity(16,state.network.secondaryInterface);identity(0x14,state.network.slot08);identity(0x18,state.network.slot0c);
 put<uint16_t>(p,0x1e,state.network.slot12);put<uint32_t>(p,0x3c,state.network.slot30);put<uint32_t>(p,0x40,state.network.referenceHandle);
 identity(0x44,state.network.deferredList);identity(0x50,state.network.deferredReceiver);p[0x54]=state.network.deferredScheduled;p[0x58]=state.network.flags4c;
 identity(0x164,state.collisionInterface);identity(0x168,state.collisionOwner);put<uint16_t>(p,0x18c,state.collisionSlot28);
 const std::array<unsigned,22> referenceOffsets{0xe0,0x134,0x138,0x13c,0x148,0x150,0x158,0x15c,0x160,0x1c0,0x1c4,0x1f8,0x25c,0x2bc,0x2d4,0x2ec,0x304,0x31c,0x354,0x368,0x370,0x38c};
 static_assert(referenceOffsets.size()==size_t(SourceBaseEntityInitialReferenceCandidate::Count),"reference wire correspondence");
 for(size_t j=0;j<referenceOffsets.size();++j)put<uint32_t>(p,referenceOffsets[j],state.references[j]);
 put<uint32_t>(p,0x80,state.currentTick);put<uint32_t>(p,0xfc,state.simulationTick);put<uint32_t>(p,0x11c,state.entityFlags);put<uint32_t>(p,0xf4,state.renderColor);
 put<int32_t>(p,0x1e8,state.initialTeam);put<int32_t>(p,0x1ec,state.activeTeam);
 for(size_t j=0;j<state.coordinateFrame.size();++j)put<float>(p,0x22c+4*j,state.coordinateFrame[j]);
 put<float>(p,0x264,state.friction);put<float>(p,0x268,state.elasticity);put<uint32_t>(p,0x328,state.slot328);put<uint32_t>(p,0x32c,state.slot32c);
 for(size_t j=0;j<3;++j)put<uint32_t>(p,0x330+4*j,state.quantizedSlots[j]);
}
