#ifndef OMEGA_ATMOSPHERE_SERIALIZER_HPP
#define OMEGA_ATMOSPHERE_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

struct Atmosphere;

nlohmann::json serialize_atmosphere(const Atmosphere& value);
Atmosphere deserialize_atmosphere(const nlohmann::json& data);

void register_atmosphere_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SERIALIZER_HPP
