#ifndef OMEGA_ENTITY_HIERARCHY_DESC_HPP
#define OMEGA_ENTITY_HIERARCHY_DESC_HPP

#include <omega_serialization/component/serialized_component.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace omega
{

struct EntityHierarchyEntry
{
    std::string id;
    std::optional<std::string> parent;
    SerializedComponents components;

    bool operator==(const EntityHierarchyEntry&) const = default;
};

struct EntityHierarchyDesc
{
    std::vector<EntityHierarchyEntry> entities;

    bool operator==(const EntityHierarchyDesc&) const = default;
};

} // namespace omega

#endif // OMEGA_ENTITY_HIERARCHY_DESC_HPP
