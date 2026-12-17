#ifndef OMEGA_SHADOW_CASTER_SERIALIZER_HPP
#define OMEGA_SHADOW_CASTER_SERIALIZER_HPP

#include <omega/shadows/shadow_caster.hpp>

#include <nlohmann/json.hpp>

namespace omega
{

nlohmann::json serialize_shadow_caster(const ShadowCaster&);
ShadowCaster deserialize_shadow_caster(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_SHADOW_CASTER_SERIALIZER_HPP
