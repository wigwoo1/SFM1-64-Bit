"""Explicit derivation of a separately named owned cache budget policy.

The accepted unlimited class and its tests are never edited. Keeping this small
derivation executable lets verification check every inherited line and change.
No original instruction bytes, tables or binary layout are included.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def generated_sources():
    old = (ROOT/'source_cache_resource_section_candidate.h').read_text()
    s = old[old.index('template<class Memory>class SourceCacheResourcesCandidate'):]
    s = s.replace('SourceCacheResourcesCandidate', 'SourceCacheBudgetResourcesCandidate')

    def change(before, after):
        nonlocal s
        assert s.count(before) == 1, before
        s = s.replace(before, after)

    change('uint32_t nextFree=0xffffffffu;', 'uint32_t nextFree=0xffffffffu,previous=0xffffffffu,next=0xffffffffu;')
    change('SourceCacheStatisticsCandidate legacy;\n SourceCacheObserverCandidate', '''// Manager ownership is accounted before a capacity callback; legacy section
 // statistics are accounted after it. Neither is a second record table.
 uint64_t managerBytes=0;uint32_t capacityBytes=32u*1024u*1024u;
 std::array<uint32_t,2> queueFirst{{0xffffffffu,0xffffffffu}},queueLast{{0xffffffffu,0xffffffffu}};
 SourceCacheStatisticsCandidate legacy;
 SourceCacheObserverCandidate''')
    change('void managerLock(Record& record){if(record.holds==std::numeric_limits<uint16_t>::max())throw std::overflow_error("cache record hold overflow");++record.holds;}\n void managerUnlock(Record& record){if(!record.holds)throw std::invalid_argument("owned hold required");--record.holds;}', '''void queueAppend(uint32_t index,unsigned role)noexcept{
  auto& slot=slots[index];slot.previous=queueLast[role];slot.next=0xffffffffu;
  if(slot.previous!=0xffffffffu)slots[slot.previous].next=index;else queueFirst[role]=index;queueLast[role]=index;
 }
 void queueRemove(uint32_t index,unsigned role)noexcept{
  auto& slot=slots[index];if(slot.previous!=0xffffffffu)slots[slot.previous].next=slot.next;else queueFirst[role]=slot.next;
  if(slot.next!=0xffffffffu)slots[slot.next].previous=slot.previous;else queueLast[role]=slot.previous;slot.previous=slot.next=0xffffffffu;
 }
 void managerLock(Record& record){
  if(record.holds==std::numeric_limits<uint16_t>::max())throw std::overflow_error("cache record hold overflow");
  if(!record.holds){const auto index=(record.handle&0xffffu)-1;queueRemove(index,0);queueAppend(index,1);}++record.holds;
 }
 void managerUnlock(Record& record){
  if(!record.holds)throw std::invalid_argument("owned hold required");--record.holds;
  if(!record.holds){const auto index=(record.handle&0xffffu)-1;queueRemove(index,1);queueAppend(index,0);}
 }''')
    change('''void releaseRecord(Record& record)noexcept{
  auto& section=*record.section;unlink(record);
  section.legacy.bytes-=record.bytes;--section.legacy.items;legacy.bytes-=record.bytes;--legacy.items;
  const auto index=(record.handle&0xffffu)-1;auto& slot=slots[index];slot.record=nullptr;++slot.generation;slot.nextFree=0xffffffffu;
  if(lastFree!=0xffffffffu)slots[lastFree].nextFree=index;else firstFree=index;lastFree=index;
  record.~Record();memory.release(&record);
 }''', '''void invalidateRecord(Record& record)noexcept{
  const auto index=(record.handle&0xffffu)-1;queueRemove(index,record.holds?1u:0u);
  managerBytes-=record.bytes;auto& slot=slots[index];slot.record=nullptr;++slot.generation;slot.nextFree=0xffffffffu;
  if(lastFree!=0xffffffffu)slots[lastFree].nextFree=index;else firstFree=index;lastFree=index;
 }
 void finishRecord(Record& record)noexcept{
  auto& section=*record.section;unlink(record);
  section.legacy.bytes-=record.bytes;--section.legacy.items;legacy.bytes-=record.bytes;--legacy.items;
  record.~Record();memory.release(&record);
 }
 void releaseRecord(Record& record)noexcept{invalidateRecord(record);finishRecord(record);}
 void enforceCapacity()noexcept{
  // Serialized owner only: no manager mutex exists or is held at notification.
  // The slot relinquishes ownership first; this local pointer owns the real
  // retiring allocation until the successful noexcept client has consumed it.
  while(managerBytes>capacityBytes&&queueFirst[0]!=0xffffffffu){
   auto* record=slots[queueFirst[0]].record;invalidateRecord(*record);notify(*record,1);finishRecord(*record);
  }
 }''')
    change('const Record* record(uint32_t handle)const{requireThread();return lookup(handle);}', '''// Read-only callback observations are supported; mutating reentry is refused.
 void requireObservation()const{if(std::this_thread::get_id()!=thread||retired)throw std::invalid_argument("live owner-thread observation required");}
 const Record* record(uint32_t handle)const{requireObservation();return lookup(handle);}
 uint32_t capacity()const{requireObservation();return capacityBytes;}
 uint64_t managerUsage()const{requireObservation();return managerBytes;}
 uint16_t generation(size_t index)const{requireObservation();return slots.at(index).generation;}
 std::vector<uint32_t> slotOrder(unsigned role)const{
  requireObservation();if(role>2)throw std::invalid_argument("eligible,held or free queue required");
  std::vector<uint32_t> result;auto index=role==2?firstFree:queueFirst[role];
  while(index!=0xffffffffu){if(result.size()>=slots.size())throw std::logic_error("cyclic cache slot ownership");result.push_back(index+1);index=role==2?slots.at(index).nextFree:slots.at(index).next;}
  return result;
 }
 void setCapacity(uint32_t bytes){requireThread();capacityBytes=bytes;enforceCapacity();}''')
    change('requireThread();SourceCacheActualUsageCandidate value;', 'requireObservation();SourceCacheActualUsageCandidate value;')
    change('if(firstFree==0xffffffffu&&slots.size()>=0xffffu)', '''// Constrained insertion is a separate unverified original route. Refuse
  // before allocation/output changes rather than guessing eviction semantics.
  if(managerBytes+bytes>capacityBytes)throw std::invalid_argument("insertion must fit the current cache budget");
  if(firstFree==0xffffffffu&&slots.size()>=0xffffu)''')
    change('section.legacy.bytes+=bytes;++section.legacy.items;legacy.bytes+=bytes;++legacy.items;handle=record->handle;', 'section.legacy.bytes+=bytes;++section.legacy.items;legacy.bytes+=bytes;++legacy.items;managerBytes+=bytes;queueAppend(index,0);handle=record->handle;')
    change('managerUnlock(*record);accountUnlock(*record);return record->holds;', 'managerUnlock(*record);accountUnlock(*record);const auto remaining=record->holds;if(!remaining)enforceCapacity();return remaining;')
    header = '''#pragma once
#include "source_cache_resource_section_candidate.h"
// Independent native-width extension, mechanically derived and checked by
// derive_cache_budget_policy.py. One authoritative slot/record owner; intrusive
// eligibility/held queues plus FIFO generation-slot reuse. Default 32MiB is the
// observed initialized provider profile, not an implementation of its registry.
// Successful serialized retirement only. Capacity changes and explicit final
// unlock are paired with original evidence; pressure during insertion, frames,
// multiple occupied sections, veto, reentrancy and concurrency need more original
// comparisons. Native frames/reuse retain the accepted unlimited regressions.
// No original ABI, binary layout, pool allocation policy or model-loader claim.
'''+s
    fixture = (ROOT/'cache_resource_owned_test_fixture.h').read_text().replace(
        'source_cache_resource_section_candidate.h', 'source_cache_budget_resources_candidate.h').replace(
        'using Cache=SourceCacheResourcesCandidate<Memory>;', 'using Cache=SourceCacheBudgetResourcesCandidate<Memory>;')
    probe = (ROOT/'probe_cache_resource_section_owned.cpp').read_text().replace(
        'cache_resource_owned_test_fixture.h', 'cache_budget_owned_test_fixture.h')
    return {'source_cache_budget_resources_candidate.h': header,
            'cache_budget_owned_test_fixture.h': fixture,
            'probe_cache_budget_unlimited_regression.cpp': probe}


if __name__ == '__main__':
    for name, content in generated_sources().items():
        (ROOT/name).write_text(content, encoding='utf-8', newline='\n')
