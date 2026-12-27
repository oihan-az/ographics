#include <omega_lights/component_serializer/serializers/spot_light_serializer.hpp>
#include <omega_lights/lighting/spot_light.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_spot_light(const SpotLight& value)
{
    return nlohmann::json{
        {"color", vector3_to_json(value.color)}, {"intensity", value.intensity},     {"range", value.range},
        {"inner_angle", value.inner_angle},      {"outer_angle", value.outer_angle},
    };
}

SpotLight deserialize_spot_light(const nlohmann::json& data)
{
    return SpotLight{
        .color = vector3_from_json(data.at("color")),
        .intensity = json_float(data.at("intensity")),
        .range = json_float(data.at("range")),
        .inner_angle = json_float(data.at("inner_angle")),
        .outer_angle = json_float(data.at("outer_angle")),
    };
}

void register_spot_light_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<SpotLight>("omega.spot_light", 1, serialize_spot_light, deserialize_spot_light);
}

} // namespace omega
