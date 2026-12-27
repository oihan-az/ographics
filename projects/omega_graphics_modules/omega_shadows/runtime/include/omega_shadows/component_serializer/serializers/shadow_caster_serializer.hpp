#ifndef OMEGA_SHADOW_CASTER_SERIALIZER_HPP
#define OMEGA_SHADOW_CASTER_SERIALIZER_HPP

#include <omega_shadows/shadows/shadow_caster.hpp>

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

nlohmann::json serialize_shadow_caster(const ShadowCaster&);
ShadowCaster deserialize_shadow_caster(const nlohmann::json& data);

void register_shadow_caster_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_SHADOW_CASTER_SERIALIZER_HPP
