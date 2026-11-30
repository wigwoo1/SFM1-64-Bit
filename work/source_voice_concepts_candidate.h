#pragma once
#include <array>
#include <cstdint>
#include <string_view>

// Concept spelling/order are public compatibility identifiers from Valve's
// source-sdk-2013, commit 3e957b70b167929f120360115d359d1ecb4c1699,
// src/game/shared/mp_shareddefs.cpp g_pszMPConcepts (first 63 entries).
// This is data provenance, not a claim that the current SDK is the SFM engine.
inline constexpr std::array<std::string_view,63> sourceVoiceConceptNamesCandidate{
    "TLK_FIREWEAPON",
    "TLK_HURT",
    "TLK_PLAYER_EXPRESSION",
    "TLK_WINDMINIGUN",
    "TLK_FIREMINIGUN",
    "TLK_PLAYER_MEDIC",
    "TLK_DETONATED_OBJECT",
    "TLK_KILLED_PLAYER",
    "TLK_KILLED_OBJECT",
    "TLK_PLAYER_PAIN",
    "TLK_PLAYER_ATTACKER_PAIN",
    "TLK_PLAYER_TAUNT",
    "TLK_PLAYER_HELP",
    "TLK_PLAYER_GO",
    "TLK_PLAYER_MOVEUP",
    "TLK_PLAYER_LEFT",
    "TLK_PLAYER_RIGHT",
    "TLK_PLAYER_YES",
    "TLK_PLAYER_NO",
    "TLK_PLAYER_INCOMING",
    "TLK_PLAYER_CLOAKEDSPY",
    "TLK_PLAYER_SENTRYAHEAD",
    "TLK_PLAYER_TELEPORTERHERE",
    "TLK_PLAYER_DISPENSERHERE",
    "TLK_PLAYER_SENTRYHERE",
    "TLK_PLAYER_ACTIVATECHARGE",
    "TLK_PLAYER_CHARGEREADY",
    "TLK_PLAYER_TAUNTS",
    "TLK_PLAYER_BATTLECRY",
    "TLK_PLAYER_CHEERS",
    "TLK_PLAYER_JEERS",
    "TLK_PLAYER_POSITIVE",
    "TLK_PLAYER_NEGATIVE",
    "TLK_PLAYER_NICESHOT",
    "TLK_PLAYER_GOODJOB",
    "TLK_MEDIC_STARTEDHEALING",
    "TLK_MEDIC_CHARGEREADY",
    "TLK_MEDIC_STOPPEDHEALING",
    "TLK_MEDIC_CHARGEDEPLOYED",
    "TLK_FLAGPICKUP",
    "TLK_FLAGCAPTURED",
    "TLK_ROUND_START",
    "TLK_SUDDENDEATH_START",
    "TLK_ONFIRE",
    "TLK_STALEMATE",
    "TLK_BUILDING_OBJECT",
    "TLK_LOST_OBJECT",
    "TLK_SPY_SAPPER",
    "TLK_TELEPORTED",
    "TLK_LOST_CONTROL_POINT",
    "TLK_CAPTURED_POINT",
    "TLK_CAPTURE_BLOCKED",
    "TLK_HEALTARGET_STARTEDHEALING",
    "TLK_HEALTARGET_CHARGEREADY",
    "TLK_HEALTARGET_STOPPEDHEALING",
    "TLK_HEALTARGET_CHARGEDEPLOYED",
    "TLK_MINIGUN_FIREWEAPON",
    "TLK_DIED",
    "TLK_PLAYER_THANKS",
    "TLK_CART_MOVING_FORWARD",
    "TLK_CART_MOVING_BACKWARD",
    "TLK_CART_STOP",
    "TLK_ATE_FOOD"
};
inline int32_t sourceVoiceConceptCandidate(std::string_view value) {
    for(size_t i=0;i<sourceVoiceConceptNamesCandidate.size();++i) {
        auto other=sourceVoiceConceptNamesCandidate[i];
        if(value.size()!=other.size())continue;
        bool equal=true;
        for(size_t j=0;j<value.size();++j) {
            auto a=value[j],b=other[j];
            if(a>='a'&&a<='z')a=char(a-'a'+'A');
            if(b>='a'&&b<='z')b=char(b-'a'+'A');
            if(a!=b){equal=false;break;}
        }
        if(equal)return static_cast<int32_t>(i);
    }
    return -1;
}

