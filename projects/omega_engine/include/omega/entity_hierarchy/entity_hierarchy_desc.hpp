#ifndef OMEGA_ENTITY_HIERARCHY_DESC_HPP
#define OMEGA_ENTITY_HIERARCHY_DESC_HPP

#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace omega
{

struct SerializedComponent
{
    uint32_t version = 1;
    nlohmann::json data = nlohmann::json::object();

    bool operator==(const SerializedComponent&) const = default;
};

struct EntityHierarchyEntry
{
    std::string id;
    std::optional<std::string> parent;
    std::map<std::string, SerializedComponent> components;

    bool operator==(const EntityHierarchyEntry&) const = default;
};

struct EntityHierarchyDesc
{
    std::vector<EntityHierarchyEntry> entities;

    bool operator==(const EntityHierarchyDesc&) const = default;
};

} // namespace omega

#endif // OMEGA_ENTITY_HIERARCHY_DESC_HPP
