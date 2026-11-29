// Exact accepted live request/result dispatch.
Trace traceService(const Vec& a,const Vec& b,const Vec& lo,const Vec& hi,uint32_t mask,unsigned group){
 require(current&&a==b&&mask==0x201400b&&(group==0||group==8),"live trace context");
 latestQuery={a,b,lo,hi};latestMask=mask;latestGroup=group;
 events.insert(events.end(),{6,current,group,mask});for(const auto& v:{a,b,lo,hi})for(float f:v)events.push_back(bits(f));
 const auto t=computeGeometry();events.insert(events.end(),{bits(t.fraction),t.allSolid,t.startSolid});return t;
}
#ifndef _WIN64
void liveTraceBoundary(CONTEXT& c){
 require(at<uintptr_t>(c.Esp+24)==player,"live trace actor");
 for(unsigned i=0;i<4;++i)latestQuery[i]=*reinterpret_cast<const Vec*>(at<uintptr_t>(c.Esp+4+4*i));
 latestMask=at<uint32_t>(c.Esp+20);latestGroup=at<uint32_t>(c.Esp+28);
 require(latestQuery[0]==latestQuery[1]&&latestMask==0x201400b&&(latestGroup==0||latestGroup==8),"live original wrapper request");
 c.EFlags|=0x10000u; // Execute the intact original server wrapper.
}
#endif
