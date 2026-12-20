#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/core/uuid.hpp>

namespace omega
{

namespace
{

std::string read_id(const nlohmann::json& data)
{
    auto id = data.get<std::string>();
    if (!is_canonical_uuid(id) || id == nil_uuid)
        throw std::invalid_argument("Invalid prefab connection ID");
    return id;
}

} // namespace

void register_prefab_connection_serializers(ComponentSerializationRegistry& registry)
{
    registry.register_component<PrefabConnection>(
        "omega.prefab_connection", 1,
        [](const PrefabConnection& value, const ComponentSerializationContext& context)
        {
            return nlohmann::json{{"prefab", context.serialize_asset(value.prefab)},
                                  {"instance", value.instance},
                                  {"revision", value.applied_revision}};
        },
        [](const nlohmann::json& data, const ComponentSerializationContext& context)
        {
            const auto prefab = context.deserialize_asset<PrefabHandle>(data.at("prefab"));
            if (!prefab.is_valid())
                throw std::invalid_argument("A prefab connection requires a prefab");
            return PrefabConnection{prefab, read_id(data.at("instance")), data.at("revision").get<uint64_t>()};
        });
    registry.register_component<PrefabMember>(
        "omega.prefab_member", 1, [](const PrefabMember& value)
        { return nlohmann::json{{"instance", value.instance}, {"node", value.node}}; }, [](const nlohmann::json& data)
        { return PrefabMember{read_id(data.at("instance")), read_id(data.at("node"))}; });
}

} // namespace omega
