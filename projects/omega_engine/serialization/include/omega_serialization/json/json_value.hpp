#ifndef OMEGA_JSON_VALUE_HPP
#define OMEGA_JSON_VALUE_HPP

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace omega
{

inline nlohmann::json parse_json_document(std::string_view contents, int max_depth = 128)
{
    using Json = nlohmann::json;

    // Reject duplicate object keys rather than silently replacing them
    std::vector<std::unordered_set<std::string>> object_keys;
    const auto callback = [&](int depth, Json::parse_event_t event, Json& value)
    {
        if (depth > max_depth)
            throw std::invalid_argument("JSON document is nested too deeply");

        if (event == Json::parse_event_t::object_start)
            object_keys.emplace_back();
        else if (event == Json::parse_event_t::object_end)
            object_keys.pop_back();
        else if (event == Json::parse_event_t::key && !object_keys.back().insert(value.get<std::string>()).second)
            throw std::invalid_argument("Duplicate JSON object key: " + value.get<std::string>());

        return true;
    };
    return Json::parse(contents, callback);
}

inline void validate_json_payload(const nlohmann::json& value, int depth = 0, int max_depth = 128)
{
    if (depth > max_depth)
        throw std::invalid_argument("JSON payload is nested too deeply");

    if (value.is_number_float() && !std::isfinite(value.get<double>()))
        throw std::invalid_argument("JSON payload contains a non-finite number");

    if (value.is_discarded() || value.is_binary())
        throw std::invalid_argument("JSON payload contains a non-JSON value");

    if (value.is_structured())
    {
        for (const auto& child : value)
            validate_json_payload(child, depth + 1, max_depth);
    }
}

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
