#ifndef OMEGA_SERIALIZED_COMPONENT_HPP
#define OMEGA_SERIALIZED_COMPONENT_HPP

#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <string>

namespace omega
{

struct SerializedComponent
{
    uint32_t version = 1;
    nlohmann::json data = nlohmann::json::object();

    bool operator==(const SerializedComponent&) const = default;
};

using SerializedComponents = std::map<std::string, SerializedComponent>;

} // namespace omega

#endif // OMEGA_SERIALIZED_COMPONENT_HPP
