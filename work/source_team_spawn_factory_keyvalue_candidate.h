#pragma once
#include "source_team_spawn_keyvalue_candidate.h"
#include "source_team_spawn_fresh_factory_candidate.h"
#include <string>

struct SourceTeamSpawnFactoryKeyValueReportCandidate {
    bool unsupported=false;
    unsigned ignoredBounds=0;
    std::string unsupportedKey;
};

// Only the accepted startup fields are mapped. Other base keys are reported
// unsupported. Error storage belongs to the caller and stays sticky on success.
struct SourceTeamSpawnFactoryKeyValueHostCandidate {
    SourceTeamSpawnFreshStateCandidate& state;
    int32_t& errorState;
    SourceTeamSpawnFactoryKeyValueReportCandidate& report;
    void setInitialTeam(int32_t value) { state.base.initialTeam=value; }
    void setDisabled(bool value) { state.disabled=value; }
    void integerRangeError() { errorState=34; }
    void warnIgnoredBounds() { ++report.ignoredBounds; }
    bool otherBaseKeyValue(const char* key,const char*) {
        report.unsupported=true; report.unsupportedKey=key; return false;
    }
};

inline bool sourceApplyTeamSpawnFactoryKeyValueCandidate(
        SourceTeamSpawnFreshStateCandidate& state,int32_t& errorState,
        char* key,const char* value,SourceTeamSpawnFactoryKeyValueReportCandidate& report) {
    report={};
    SourceTeamSpawnFactoryKeyValueHostCandidate host{state,errorState,report};
    return sourceTeamSpawnKeyValueCandidate(host,key,value);
}
