#ifndef OMEGA_PREFAB_ASSET_HPP
#define OMEGA_PREFAB_ASSET_HPP

#include <omega_serialization/entity_hierarchy/entity_hierarchy_desc.hpp>
#include <omega/core/erased_handle.hpp>

namespace omega
{

struct PrefabAsset
{
    std::string name;
    EntityHierarchyDesc hierarchy;

    // Component payloads use local reference IDs, independent of project identities and runtime handles
    std::map<std::string, ErasedHandle> references;
};

} // namespace omega

#endif // OMEGA_PREFAB_ASSET_HPP
