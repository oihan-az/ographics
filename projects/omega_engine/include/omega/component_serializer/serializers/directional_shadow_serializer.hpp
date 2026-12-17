#ifndef OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP
#define OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct DirectionalShadow;

nlohmann::json serialize_directional_shadow(const DirectionalShadow& value);
DirectionalShadow deserialize_directional_shadow(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP
