#pragma once
#include "source_voice_keyvalues_file_candidate.h"
#include "source_voice_concepts_candidate.h"
#include "owner_symbol_pointer_growth_candidate.h"
#include <cstdlib>
#include <limits>

// Independent logical ownership, not the original class/vtable ABI. Plain ASCII
// file domain, successful allocations, default no-escape parser configuration.
struct SourceVoiceCommandItemCandidate {
    int32_t concept=-1;uint8_t showSubtitle=0,distanceCheckSubtitle=0;
    std::array<char,64> activity{};
};
struct SourceVoiceCommandMenuCandidate {
    SourceVoiceCommandItemCandidate* data=nullptr;
    int32_t capacity=0,growSize=0;uint32_t count=0;
    SourceVoiceCommandItemCandidate* cached=nullptr;
};
enum class SourceVoiceCommandDiagnosticCandidate {UnknownConcept,ExcessItem};

template<class Memory>struct SourceVoiceCommandsCandidate {
    using Item=SourceVoiceCommandItemCandidate;using Menu=SourceVoiceCommandMenuCandidate;
    Menu* data=nullptr;int32_t capacity=0,growSize=0;uint32_t count=0;Menu* cached=nullptr;
    Memory& memory;
    explicit SourceVoiceCommandsCandidate(Memory& owner):memory(owner){}
    SourceVoiceCommandsCandidate(const SourceVoiceCommandsCandidate&)=delete;
    SourceVoiceCommandsCandidate& operator=(const SourceVoiceCommandsCandidate&)=delete;
    template<class Entry>struct Adapter {
        Memory& owner;
        Entry* allocate(size_t bytes){return reinterpret_cast<Entry*>(owner.allocate(bytes));}
        Entry* reallocate(Entry* p,size_t bytes){return reinterpret_cast<Entry*>(owner.reallocate(p,bytes));}
    };
    Menu& appendMenu(){
        Adapter<Menu> service{memory};
        if(count>=uint32_t(capacity))growRecoveredStorageCandidate(data,capacity,growSize,1,2,service);
        cached=data;auto& menu=data[count++];
        menu.data=nullptr;menu.capacity=0;menu.growSize=0;menu.count=0;menu.cached=nullptr;return menu;
    }
    void appendItem(Menu& menu,const Item& item){
        Adapter<Item> service{memory};
        if(menu.count>=uint32_t(menu.capacity))growRecoveredStorageCandidate(menu.data,menu.capacity,menu.growSize,1,1,service);
        menu.cached=menu.data;auto& dest=menu.data[menu.count++];
        dest.concept=item.concept;dest.showSubtitle=item.showSubtitle;dest.distanceCheckSubtitle=item.distanceCheckSubtitle;dest.activity=item.activity;
    }
    static std::string stringField(const SourceMaterialPatchNodeCandidate& node,const char* key){
        const auto* found=sourceMaterialPatchFindConstCandidate(node,key);if(!found)return {};
        if(found->kind!=1)throw std::invalid_argument("unverified numeric voice string field");return found->text;
    }
    static int32_t intField(const SourceMaterialPatchNodeCandidate& node,const char* key){
        const auto* found=sourceMaterialPatchFindConstCandidate(node,key);if(!found)return 0;
        if(found->kind==0||found->kind==2)return static_cast<int32_t>(found->bits);
        if(found->kind==1){auto n=std::strtol(found->text.c_str(),nullptr,10);return static_cast<int32_t>(n);}
        if(found->kind==3){float n;std::memcpy(&n,&found->bits,4);if(!std::isfinite(n)||n>=2147483648.0f||n< -2147483648.0f)return INT32_MIN;return static_cast<int32_t>(n);}
        throw std::invalid_argument("unverified voice integer type");
    }
    template<class Files,class Diagnostic>bool load(Files& files,Diagnostic diagnostic){
        SourceVoiceKeyValuesFileCandidate file;file.load(files,"scripts/voicecommands.txt");if(!file.loaded)return false;
        if(file.document.roots.empty())return true;
        for(const auto& menuNode:file.document.roots.front().children){
            auto& menu=appendMenu();uint32_t ordinal=0;
            for(const auto& node:menuNode.children){
                if(++ordinal>9){diagnostic(SourceVoiceCommandDiagnosticCandidate::ExcessItem,std::string{});continue;}
                Item item;auto name=stringField(node,"concept");item.concept=sourceVoiceConceptCandidate(name);
                if(item.concept<0)diagnostic(SourceVoiceCommandDiagnosticCandidate::UnknownConcept,name);
                item.showSubtitle=uint8_t(intField(node,"show_subtitle")>0);
                item.distanceCheckSubtitle=uint8_t(intField(node,"distance_check_subtitle")>0);
                auto activity=stringField(node,"activity");std::memcpy(item.activity.data(),activity.data(),std::min(activity.size(),size_t(63)));
                appendItem(menu,item);
            }
        }
        return true;
    }
    void clear(){
        for(uint32_t i=count;i>0;--i){auto& menu=data[i-1];menu.count=0;if(menu.data)memory.release(menu.data);menu.data=nullptr;menu.cached=nullptr;menu.capacity=0;}
        count=0;if(data)memory.release(data);data=cached=nullptr;capacity=0;
    }
    ~SourceVoiceCommandsCandidate(){clear();}
};
