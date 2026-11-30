#pragma once
#include "source_team_entity_fresh_factory_candidate.h"
#include "source_network_timed_queue_candidate.h"

// Owns tracking storage only. Host owns created teams, teamNames, records, classname
// index and timed events, including cleanup after a partially failed load.
template<class Storage>class SourceTeamManagerDefaultsCandidate {
    Storage& storage;
public:
    SourceTeamEntityFreshFactoryStateCandidate** data=nullptr;
    int32_t capacity=0;uint32_t count=0;
    explicit SourceTeamManagerDefaultsCandidate(Storage& owner):storage(owner){}
    SourceTeamManagerDefaultsCandidate(const SourceTeamManagerDefaultsCandidate&)=delete;
    SourceTeamManagerDefaultsCandidate& operator=(const SourceTeamManagerDefaultsCandidate&)=delete;
    ~SourceTeamManagerDefaultsCandidate(){storage.release(data);}
    void clear(){storage.release(data);data=nullptr;capacity=0;count=0;}
    template<class Host>int32_t add(Host& host,const char* name,uint32_t color){
        auto* team=host.createTeam("tf_team");if(!team)return -1;
        if(count==uint32_t(capacity)){
            SourceTimedStorageAdapterCandidate<SourceTeamEntityFreshFactoryStateCandidate*,Storage> adapter{storage};
            growRecoveredStorageCandidate(data,capacity,0,1,8,adapter);
        }
        const auto index=count++;data[index]=team;
        sourceTeamEntityInitializeCandidate(*team,name,int32_t(index),host,[](unsigned){});
        host.schedule(*team,0.75f);team->color=color;return int32_t(index);
    }
    template<class Host,class Observe>bool loadDefaults(Host& host,Observe observe){
        clear();const char* teamNames[]{"Unassigned","Spectator","Red","Blue"};const uint32_t colors[]{0,0,0xff,0xff0000};
        for(int32_t i=0;i<4;++i){const auto result=add(host,teamNames[i],colors[i]);observe(result);if(result!=i)return false;}
        return true;
    }
};
