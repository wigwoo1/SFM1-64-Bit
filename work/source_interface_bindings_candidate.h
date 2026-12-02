#pragma once
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

// Native borrowed interface cells and persistent connection records. The caller
// owns the stable cells, names and actual providers; none are destroyed here.
// Provider implementations/engine Connect remain separate from this algorithm.
struct SourceInterfaceBindingCellCandidate {std::string name;void* value=nullptr;};
class SourceInterfaceBindingsCandidate {
public:
 using Cell=SourceInterfaceBindingCellCandidate;
 using Factory=std::function<void*(const std::string&)>;
 struct Record {Cell* cell;int32_t phase;};
private:
 std::vector<Cell>& cells;Cell* first;size_t count;int32_t phase=0;std::vector<Record> records;
 void stable()const{if(cells.data()!=first||cells.size()!=count)throw std::logic_error("binding cells must outlive owner without relocation");}
public:
 explicit SourceInterfaceBindingsCandidate(std::vector<Cell>& slots):cells(slots),first(slots.data()),count(slots.size()){}
 SourceInterfaceBindingsCandidate(const SourceInterfaceBindingsCandidate&)=delete;
 SourceInterfaceBindingsCandidate& operator=(const SourceInterfaceBindingsCandidate&)=delete;
 int32_t depth()const noexcept{return phase;}
 const std::vector<Record>& history()const noexcept{return records;}
 void connect(const std::vector<Factory>& factories){
  stable();if(phase==INT32_MAX)throw std::logic_error("connection depth overflow");
  const bool initial=records.empty();
  for(const auto& factory:factories)for(auto& cell:cells){
   if(initial&&cell.value)continue;
   cell.value=factory(cell.name);
   bool known=false;for(const auto& record:records)if(record.cell==&cell){known=true;break;}
   if(!known&&cell.value)records.push_back({&cell,phase});
  }
  ++phase;
 }
 void disconnect(){
  stable();if(phase<=0)throw std::logic_error("balanced disconnect required by verified profile");
  --phase;for(const auto& record:records)if(record.phase==phase)record.cell->value=nullptr;
  // Records and their first-acquisition phase deliberately survive disconnect.
  // This is not a restoring stack of previous provider pointers.
 }
};
