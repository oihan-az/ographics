#ifndef OMEGA_POINT_LIGHT_SERIALIZER_HPP
#define OMEGA_POINT_LIGHT_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct PointLight;

nlohmann::json serialize_point_light(const PointLight& value);
PointLight deserialize_point_light(const nlohmann::json& data);

void register_point_light_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_POINT_LIGHT_SERIALIZER_HPP
