#ifndef OMEGA_SPOT_LIGHT_SERIALIZER_HPP
#define OMEGA_SPOT_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct SpotLight;

nlohmann::json serialize_spot_light(const SpotLight& value);
SpotLight deserialize_spot_light(const nlohmann::json& data);

void register_spot_light_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_SPOT_LIGHT_SERIALIZER_HPP
