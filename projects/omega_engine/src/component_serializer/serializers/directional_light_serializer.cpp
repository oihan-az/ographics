#include <omega/component_serializer/serializers/directional_light_serializer.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega_serialization/json/json_math.hpp>

namespace omega
{

nlohmann::json serialize_directional_light(const DirectionalLight& value)
{
    return nlohmann::json{{"color", vector3_to_json(value.color)}, {"intensity", value.intensity}};
}

DirectionalLight deserialize_directional_light(const nlohmann::json& data)
{
    return DirectionalLight{vector3_from_json(data.at("color")), json_float(data.at("intensity"))};
}

} // namespace omega
