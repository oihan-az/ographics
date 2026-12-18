#include <omega/component_serializer/serializers/transform_serializer.hpp>
#include <omega/transform/transform.hpp>
#include <omega_serialization/json/json_math.hpp>

namespace omega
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

} // namespace omega
