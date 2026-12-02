#pragma once
#include "source_material_patch_policy_candidate.h"
#include <optional>
#include <utility>

struct SourceAddonDirectoryCandidate {std::string name;bool hasAddonInfo=false;};
struct SourceAddonInventoryCandidate {std::vector<std::string> packages;std::vector<SourceAddonDirectoryCandidate> directories;};
enum class SourceAddonListDispositionCandidate:uint32_t {Write=0,RemoveIfPresent=1};
struct SourceAddonListPlanCandidate {SourceMaterialPatchNodeCandidate document;SourceAddonListDispositionCandidate disposition;};

// Owned logical list maintenance only. Reuses the existing typed KeyValues
// owner;never writes,deletes,mounts or imports files. Inventory belongs to the
// caller's actual filesystem service. No original32 layout or native filesystem
// implementation is hidden here. Persistence must report its actual result.
inline SourceAddonListPlanCandidate sourceAddonListMaintenanceCandidate(std::optional<SourceMaterialPatchNodeCandidate> input,const SourceAddonInventoryCandidate& inventory){
 auto admitName=[](const std::string& name){if(name.empty()||name.size()>120||name=="."||name=="..")throw std::invalid_argument("bounded ordinary addon name required");for(unsigned char c:name)if(c<32||c>126||c=='/'||c=='\\'||c=='"')throw std::invalid_argument("ordinary ASCII addon name required");};
 if(inventory.packages.size()>256||inventory.directories.size()>256)throw std::length_error("bounded addon inventory required");
 for(const auto& name:inventory.packages)admitName(name);for(const auto& dir:inventory.directories)admitName(dir.name);
 SourceMaterialPatchNodeCandidate root;if(input)root=std::move(*input);else root.key="AddonList";
 size_t nodes=0;sourceMaterialPatchValidateCandidate(root,0,nodes);if(root.kind!=0)throw std::invalid_argument("addon block root required");
 std::vector<std::string> loose;
 for(const auto& dir:inventory.directories)if(dir.name.front()!='.'&&dir.hasAddonInfo&&std::find(inventory.packages.begin(),inventory.packages.end(),dir.name+".vpk")==inventory.packages.end())loose.push_back(dir.name);
 auto add=[&](const std::string& name,uint32_t enabled){if(!sourceMaterialPatchFindCandidate(root,name,false)){auto* child=sourceMaterialPatchFindCandidate(root,name,true);child->kind=2;child->bits=enabled;}};
 for(const auto& name:loose)add(name,name=="ExampleAddon"?0u:1u);
 for(const auto& name:inventory.packages)add(name,1);
 // FindKey above is case-insensitive;the original CUtlString inventory
 // comparisons during pruning are case-sensitive. Preserve this distinction.
 root.children.erase(std::remove_if(root.children.begin(),root.children.end(),[&](const auto& child){return std::find(loose.begin(),loose.end(),child.key)==loose.end()&&std::find(inventory.packages.begin(),inventory.packages.end(),child.key)==inventory.packages.end();}),root.children.end());
 const auto disposition=root.children.empty()?SourceAddonListDispositionCandidate::RemoveIfPresent:SourceAddonListDispositionCandidate::Write;
 return {std::move(root),disposition};
}
