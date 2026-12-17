#ifndef OMEGA_TRANSFORM_SERIALIZER_HPP
#define OMEGA_TRANSFORM_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct Transform;

nlohmann::json serialize_transform(const Transform& value);
Transform deserialize_transform(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_TRANSFORM_SERIALIZER_HPP
