#ifndef OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP
#define OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct DirectionalShadow;

nlohmann::json serialize_directional_shadow(const DirectionalShadow& value);
DirectionalShadow deserialize_directional_shadow(const nlohmann::json& data);

void register_directional_shadow_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_DIRECTIONAL_SHADOW_SERIALIZER_HPP
