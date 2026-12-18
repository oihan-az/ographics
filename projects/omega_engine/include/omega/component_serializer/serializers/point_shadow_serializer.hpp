#ifndef OMEGA_POINT_SHADOW_SERIALIZER_HPP
#define OMEGA_POINT_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct PointShadow;

nlohmann::json serialize_point_shadow(const PointShadow& value);
PointShadow deserialize_point_shadow(const nlohmann::json& data);

void register_point_shadow_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_POINT_SHADOW_SERIALIZER_HPP
