#ifndef OMEGA_POINT_SHADOW_SERIALIZER_HPP
#define OMEGA_POINT_SHADOW_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct PointShadow;

nlohmann::json serialize_point_shadow(const PointShadow& value);
PointShadow deserialize_point_shadow(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_POINT_SHADOW_SERIALIZER_HPP
