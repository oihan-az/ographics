#ifndef OMEGA_SPOT_SHADOW_SERIALIZER_HPP
#define OMEGA_SPOT_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct SpotShadow;

nlohmann::json serialize_spot_shadow(const SpotShadow& value);
SpotShadow deserialize_spot_shadow(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_SPOT_SHADOW_SERIALIZER_HPP
