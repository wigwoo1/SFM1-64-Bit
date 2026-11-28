#pragma once
#include "source_spatial_point_partition_candidate.h"
#include "source_server_hull_ray_candidate.h"
// Fixed-insertion hull partition. The accepted point owner supplies stored
// padded/clamped bounds, handles and masks. No dynamic mutation is inferred.
class SourceSpatialHullPartitionCandidate {
    SourceSpatialPointPartitionCandidate points_;
    using CellMap=std::unordered_map<uint32_t,std::vector<uint32_t>>;
    std::array<std::array<CellMap,4>,2> cells_;
    size_t count_=0;
    static float clamp(float x){return x>16384.f?16384.f:x< -16384.f?-16384.f:x;}
    static void finite(float x){if(!std::isfinite(x))throw std::runtime_error("nonfinite hull partition arithmetic");}
    static int coordinate(float x){const float y=x-(-16384.f);finite(y);if(y< -2147483648.f||y>=2147483648.f)throw std::runtime_error("hull partition coordinate domain");return int(y)>>8;}
    static uint32_t key(int x,int y,int z){return (uint32_t(x)&2047u)|((uint32_t(y)&2047u)<<11)|(uint32_t(z)<<22);}
    static bool worldClip(std::array<float,3>&start,std::array<float,3>&delta){
        std::array<float,3>end{};for(unsigned j=0;j<3;++j){end[j]=start[j]+delta[j];finite(end[j]);}
        auto inside=[](const auto&p){for(float x:p)if(x< -16384.f||x>16384.f)return false;return true;};const bool startIn=inside(start),endIn=inside(end);
        if(!startIn&&!endIn)return false;
        // Preserve original1BDDB0/1BDF90 operation grouping/asymmetry, including
        // 5-unit inward start clipping and both-endpoints-outside refusal.
        if(!startIn){
            for(unsigned j=0;j<3;++j){if(std::abs(double(delta[j]))<1e-10)continue;float t=0;bool clip=false;
                if(delta[j]>0.f&&start[j]< -16384.f){t=(-16379.f-start[j])/delta[j];clip=true;}
                else if(delta[j]<=0.f&&start[j]>16384.f){t=(start[j]-16379.f)*(-1.f/delta[j]);clip=true;}
                if(clip)for(unsigned k=0;k<3;++k){start[k]=delta[k]*t+start[k];finite(start[k]);}
            }for(unsigned j=0;j<3;++j)delta[j]=end[j]-start[j];
        }else if(!endIn){
            for(unsigned j=0;j<3;++j){if(std::abs(double(delta[j]))<1e-10)continue;float t=0;bool clip=false;
                if(delta[j]<0.f&&end[j]< -16384.f){t=(start[j]-(-16379.f))*(-1.f/delta[j]);clip=true;}
                else if(delta[j]>=0.f&&end[j]>16384.f){t=(start[j]-(-16379.f))/delta[j];clip=true;}
                if(clip)for(unsigned k=0;k<3;++k){end[k]=delta[k]*t+start[k];finite(end[k]);}
            }for(unsigned j=0;j<3;++j)delta[j]=end[j]-start[j];
        }
        for(float x:delta)finite(x);return true;
    }
public:
    explicit SourceSpatialHullPartitionCandidate(const std::vector<SourceSpatialPointEntryCandidate>& entries):points_(entries),count_(entries.size()){
        for(const auto& entry:entries)identities_.push_back(entry.entityId);
        for(uint32_t i=0;i<count_;++i){const auto mask=points_.storedMask(i);if(!mask)continue;const auto&box=points_.storedBounds(i);unsigned level=0;
            for(;level<3;++level){const float size=float(256u<<(level*2));if(size>box[3]-box[0]&&size>box[4]-box[1]&&size>box[5]-box[2])break;}
            std::array<int,3>lo{},hi{};for(unsigned a=0;a<3;++a){lo[a]=coordinate(box[a])>>int(level*2);hi[a]=coordinate(box[a+3])>>int(level*2);}
            for(unsigned tree=0;tree<2;++tree)if(mask&(tree?0xfe53u:0x1acu))for(int x=lo[0];x<=hi[0];++x)for(int y=lo[1];y<=hi[1];++y)for(int z=lo[2];z<=hi[2];++z)cells_[tree][level][key(x,y,z)].push_back(i);
        }
    }
    const auto& storedBounds(size_t i)const{return points_.storedBounds(i);}
    uint32_t storedMask(size_t i)const{return points_.storedMask(i);}
    uint32_t storedFlags(size_t i)const{return points_.storedFlags(i);}
    std::vector<uint64_t> queryHullRay(const SourceServerHullRayCandidate& ray,uint32_t mask,bool coarse=false,size_t stopAfter=0)const{
        if(mask>65535||ray.isRay)throw std::runtime_error("hull partition controls outside verified domain");
        for(const auto& values:{ray.center,ray.delta,ray.offset,ray.extents})for(float x:values)finite(x);
        for(float x:ray.extents)if(x<0)throw std::runtime_error("negative hull partition extent");
        (void)coarse; // Original complete wrapper/body does not consume this flag.
        std::vector<uint64_t> result;if(!mask)return result;const unsigned tree=mask&0x1ac?0:1;
        auto start=ray.center,delta=ray.delta;if(ray.swept&&!worldClip(start,delta))return result;
        std::array<float,3>inverse{},queryMin{},queryMax{};
        if(ray.swept)for(unsigned a=0;a<3;++a){inverse[a]=delta[a]!=0.f?1.f/delta[a]:std::numeric_limits<float>::max();finite(inverse[a]);}
        for(unsigned a=0;a<3;++a){queryMin[a]=start[a]-ray.extents[a];queryMax[a]=start[a]+ray.extents[a];finite(queryMin[a]);finite(queryMax[a]);if(!ray.swept){queryMin[a]=clamp(queryMin[a]);queryMax[a]=clamp(queryMax[a]);}}
        std::vector<bool>visited(count_,false);
        auto visit=[&](unsigned level,const std::array<int,3>&lo,const std::array<int,3>&hi){
            for(int x=lo[0];x<=hi[0];++x)for(int y=lo[1];y<=hi[1];++y)for(int z=lo[2];z<=hi[2];++z){const auto found=cells_[tree][level].find(key(x,y,z));if(found==cells_[tree][level].end())continue;
                for(auto it=found->second.rbegin();it!=found->second.rend();++it){const auto i=*it;if(visited[i]||!(points_.storedMask(i)&mask))continue;visited[i]=true;const auto&box=points_.storedBounds(i);bool hit=true;
                    if(ray.swept){std::array<float,3>low{},high{};for(unsigned a=0;a<3;++a){low[a]=box[a]-ray.extents[a];high[a]=box[a+3]+ray.extents[a];finite(low[a]);finite(high[a]);}hit=sourceDisplacementBoundsGateCandidate(low,high,start,delta,inverse,0.f);}
                    else for(unsigned a=0;a<3;++a)if(queryMax[a]<box[a]||box[a+3]<queryMin[a])hit=false;
                    if(hit){result.push_back(identities_.at(i));if(stopAfter&&result.size()>=stopAfter)return false;}
                }
            }return true;
        };
        std::array<std::array<int,3>,4>low{},high{};for(unsigned a=0;a<3;++a){low[0][a]=coordinate(queryMin[a]);high[0][a]=coordinate(queryMax[a]);}
        for(unsigned level=1;level<4;++level)for(unsigned a=0;a<3;++a){low[level][a]=low[0][a]>>int(level*2);high[level][a]=high[0][a]>>int(level*2);}
        for(unsigned level=0;level<4;++level)if(!visit(level,low[level],high[level]))return result;
        if(!ray.swept)return result;
        std::array<int,3>endLow{},endHigh{};for(unsigned a=0;a<3;++a){const float end=start[a]+delta[a];endLow[a]=coordinate(end-ray.extents[a]);endHigh[a]=coordinate(end+ray.extents[a]);}
        bool contained=true;for(unsigned a=0;a<3;++a)if(endLow[a]<low[0][a]||endHigh[a]>high[0][a])contained=false;if(contained)return result;
        std::array<int,3>step{};std::array<float,3>lead{},trail{},increment{};
        for(unsigned a=0;a<3;++a){lead[a]=trail[a]=increment[a]=65536.f;if(delta[a]==0.f)continue;step[a]=delta[a]<0?-1:1;
            const float lo=queryMin[a]-(-16384.f),hi=queryMax[a]-(-16384.f);float entering,leaving,absDelta,absInverse;
            if(step[a]<0){entering=lo-float(low[0][a]*256);leaving=hi-float(high[0][a]*256);absDelta=-delta[a];absInverse=-inverse[a];}
            else{entering=(-hi)-float((high[0][a]+1)*-256);leaving=(-lo)-float((low[0][a]+1)*-256);absDelta=delta[a];absInverse=inverse[a];}
            if(entering<=absDelta){lead[a]=entering*absInverse;increment[a]=256.f*absInverse;}
            if(leaving<=absDelta)trail[a]=leaving*absInverse;
        }
        auto choose=[](const std::array<float,3>&t){return t[1]>t[0]?(t[2]>t[0]?0u:2u):(t[2]>t[1]?1u:2u);};
        std::array<std::array<int,3>,4>lastLeading{};for(unsigned level=0;level<4;++level)for(unsigned a=0;a<3;++a)lastLeading[level][a]=step[a]>0?high[level][a]:low[level][a];
        for(;;){if(lead[0]>=1.f&&lead[1]>=1.f&&lead[2]>=1.f)return result;const auto enter=choose(lead),leave=choose(trail);
            if(lead[enter]>trail[leave]){const float before=trail[leave];trail[leave]+=increment[leave];if(!(trail[leave]>before))throw std::runtime_error("hull trailing traversal stalled");auto& edge=step[leave]>0?low:high;edge[0][leave]+=step[leave];for(unsigned level=1;level<4;++level)edge[level][leave]=edge[0][leave]>>int(level*2);continue;}
            const float before=lead[enter];lead[enter]+=increment[enter];if(!(lead[enter]>before))throw std::runtime_error("hull leading traversal stalled");auto&edge=step[enter]>0?high:low;edge[0][enter]+=step[enter];for(unsigned level=1;level<4;++level)edge[level][enter]=edge[0][enter]>>int(level*2);
            for(unsigned level=0;level<4;++level){const int position=edge[level][enter];if(level&&position==lastLeading[level][enter])continue;lastLeading[level][enter]=position;auto a=low[level],b=high[level];a[enter]=b[enter]=position;if(!visit(level,a,b))return result;}
        }
    }
private:
    std::vector<uint64_t>identities_;
};
