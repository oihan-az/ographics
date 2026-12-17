#ifndef OMEGA_SPOT_LIGHT_SERIALIZER_HPP
#define OMEGA_SPOT_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct SpotLight;

nlohmann::json serialize_spot_light(const SpotLight& value);
SpotLight deserialize_spot_light(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_SPOT_LIGHT_SERIALIZER_HPP
