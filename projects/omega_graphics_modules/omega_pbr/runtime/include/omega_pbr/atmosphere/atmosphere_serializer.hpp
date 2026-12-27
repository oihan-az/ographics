#ifndef OMEGA_ATMOSPHERE_SERIALIZER_HPP
#define OMEGA_ATMOSPHERE_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct AtmosphereSettings;

nlohmann::json serialize_atmosphere(const AtmosphereSettings& value);
AtmosphereSettings deserialize_atmosphere(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SERIALIZER_HPP
