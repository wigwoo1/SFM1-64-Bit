#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>

// Engine change-accessor storage is four bytes per retained record. The two
// words' wider lifecycle/meaning is not inferred here. Actual ChangeTeam clears
// word2 while preserving word0. Owner supplies valid native-width storage/index.
struct SourceEdictChangeAccessorCandidate {uint16_t word0=0,word2=0;};
static_assert(sizeof(SourceEdictChangeAccessorCandidate)==4,"four-byte accessor entry");
inline SourceEdictChangeAccessorCandidate& sourceEdictChangeAccessorCandidate(
    SourceEdictChangeAccessorCandidate* entries,size_t count,size_t index){
    if(!entries||index>=count)throw std::out_of_range("engine record accessor index");
    return entries[index];
}
