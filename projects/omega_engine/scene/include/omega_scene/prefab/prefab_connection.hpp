#ifndef OMEGA_PREFAB_CONNECTION_HPP
#define OMEGA_PREFAB_CONNECTION_HPP

#include <omega_scene/prefab/prefab_handle.hpp>
#include <cstdint>
#include <string>

namespace omega
{

class ComponentSerializationRegistry;

struct PrefabConnection
{
    PrefabHandle prefab;
    std::string instance;
    uint64_t applied_revision = 0;
};

struct PrefabMember
{
    std::string instance;
    std::string node;
};

void register_prefab_connection_serializers(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PREFAB_CONNECTION_HPP
