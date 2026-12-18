#include <omega_scene/name/name_serializer.hpp>
#include <omega_scene/name/name.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

namespace
{

nlohmann::json serialize_name(const Name& value)
{
    return nlohmann::json{{"value", value.value}};
}

Name deserialize_name(const nlohmann::json& data)
{
    return Name{data.at("value").get<std::string>()};
}

} // namespace

void register_name_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<Name>("omega.name", 1, serialize_name, deserialize_name);
}

} // namespace omega
