#ifndef OMEGA_JSON_VALUE_HPP
#define OMEGA_JSON_VALUE_HPP

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace omega
{

inline float json_float(const nlohmann::json& value)
{
    if (!value.is_number())
        throw std::invalid_argument("Expected a JSON number");

    const double number = value.get<double>();
    if (!std::isfinite(number) || std::abs(number) > std::numeric_limits<float>::max())
        throw std::invalid_argument("JSON number is outside the finite float range");

    return static_cast<float>(number);
}

inline uint32_t json_uint32(const nlohmann::json& value)
{
    if (!value.is_number_integer() || (!value.is_number_unsigned() && value.get<int64_t>() < 0))
        throw std::invalid_argument("Expected a non-negative JSON integer");

    const auto number = value.get<uint64_t>();
    if (number > std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("JSON integer is outside the uint32 range");

    return static_cast<uint32_t>(number);
}

} // namespace omega

#endif // OMEGA_JSON_VALUE_HPP
