#ifndef OMEGA_SPOT_SHADOW_SERIALIZER_HPP
#define OMEGA_SPOT_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct SpotShadow;

nlohmann::json serialize_spot_shadow(const SpotShadow& value);
SpotShadow deserialize_spot_shadow(const nlohmann::json& data);

void register_spot_shadow_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_SPOT_SHADOW_SERIALIZER_HPP
