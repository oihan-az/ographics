#ifndef OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP
#define OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct DirectionalLight;

nlohmann::json serialize_directional_light(const DirectionalLight& value);
DirectionalLight deserialize_directional_light(const nlohmann::json& data);

void register_directional_light_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP
