#ifndef OMEGA_PREFAB_ASSET_HPP
#define OMEGA_PREFAB_ASSET_HPP

#include <omega/entity_hierarchy/entity_hierarchy_desc.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>

namespace omega
{

struct PrefabAsset
{
    std::string name;
    EntityHierarchyDesc hierarchy;

    // Component payloads use local reference IDs, independent of project identities and runtime handles
    std::map<std::string, AssetId> references;
};

} // namespace omega

#endif // OMEGA_PREFAB_ASSET_HPP
