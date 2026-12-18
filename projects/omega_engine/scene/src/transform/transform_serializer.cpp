#include <omega_scene/transform/transform_serializer.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

namespace
{

nlohmann::json serialize_transform(const Transform& value)
{
    return nlohmann::json{
        {"position", vector3_to_json(value.position)},
        {"rotation", quaternion_to_json(value.rotation)},
        {"scale", vector3_to_json(value.scale)},
    };
}

Transform deserialize_transform(const nlohmann::json& data)
{
    return Transform{
        .position = vector3_from_json(data.at("position")),
        .rotation = quaternion_from_json(data.at("rotation")),
        .scale = vector3_from_json(data.at("scale")),
    };
}

} // namespace

void register_transform_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<Transform>("omega.transform", 1, serialize_transform, deserialize_transform);
}

} // namespace omega
