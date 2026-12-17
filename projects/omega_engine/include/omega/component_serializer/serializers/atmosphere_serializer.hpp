#ifndef OMEGA_ATMOSPHERE_SERIALIZER_HPP
#define OMEGA_ATMOSPHERE_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct Atmosphere;

nlohmann::json serialize_atmosphere(const Atmosphere& value);
Atmosphere deserialize_atmosphere(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SERIALIZER_HPP
