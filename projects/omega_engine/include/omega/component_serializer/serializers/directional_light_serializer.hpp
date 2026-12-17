#ifndef OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP
#define OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct DirectionalLight;

nlohmann::json serialize_directional_light(const DirectionalLight& value);
DirectionalLight deserialize_directional_light(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_DIRECTIONAL_LIGHT_SERIALIZER_HPP
