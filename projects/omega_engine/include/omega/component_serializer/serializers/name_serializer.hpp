#ifndef OMEGA_NAME_SERIALIZER_HPP
#define OMEGA_NAME_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct Name;

nlohmann::json serialize_name(const Name& value);
Name deserialize_name(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_NAME_SERIALIZER_HPP
