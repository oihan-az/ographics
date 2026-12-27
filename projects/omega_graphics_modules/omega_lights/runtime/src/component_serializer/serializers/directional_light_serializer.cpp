#include <omega_lights/component_serializer/serializers/directional_light_serializer.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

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

void register_directional_light_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<DirectionalLight>("omega.directional_light", 1, serialize_directional_light,
                                                  deserialize_directional_light);
}

} // namespace omega
