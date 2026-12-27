#include <omega_lights/component_serializer/serializers/point_light_serializer.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_point_light(const PointLight& value)
{
    return nlohmann::json{
        {"color", vector3_to_json(value.color)}, {"intensity", value.intensity}, {"range", value.range}};
}

PointLight deserialize_point_light(const nlohmann::json& data)
{
    return PointLight{vector3_from_json(data.at("color")), json_float(data.at("intensity")),
                      json_float(data.at("range"))};
}

void register_point_light_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<PointLight>("omega.point_light", 1, serialize_point_light, deserialize_point_light);
}

} // namespace omega
