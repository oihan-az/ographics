#ifndef OMEGA_POINT_LIGHT_SERIALIZER_HPP
#define OMEGA_POINT_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct PointLight;

nlohmann::json serialize_point_light(const PointLight& value);
PointLight deserialize_point_light(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_POINT_LIGHT_SERIALIZER_HPP
