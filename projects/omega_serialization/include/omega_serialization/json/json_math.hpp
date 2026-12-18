#ifndef OMEGA_JSON_MATH_HPP
#define OMEGA_JSON_MATH_HPP

#include <omega/core/math/quaternion.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_serialization/json/json_value.hpp>

namespace omega
{

inline nlohmann::json vector3_to_json(const Vector3& value)
{
    return nlohmann::json::array({value.x, value.y, value.z});
}

inline Vector3 vector3_from_json(const nlohmann::json& value)
{
    if (!value.is_array() || value.size() != 3)
        throw std::invalid_argument("Expected a three-element vector");

    return {json_float(value[0]), json_float(value[1]), json_float(value[2])};
}

inline nlohmann::json vector4_to_json(const Vector4& value)
{
    return nlohmann::json::array({value.x, value.y, value.z, value.w});
}

inline Vector4 vector4_from_json(const nlohmann::json& value)
{
    if (!value.is_array() || value.size() != 4)
        throw std::invalid_argument("Expected a four-element vector");

    return {json_float(value[0]), json_float(value[1]), json_float(value[2]), json_float(value[3])};
}

// Explicit WXYZ order, independent of GLM's internal memory layout
inline nlohmann::json quaternion_to_json(const Quaternion& value)
{
    return nlohmann::json::array({value.w, value.x, value.y, value.z});
}

inline Quaternion quaternion_from_json(const nlohmann::json& value)
{
    if (!value.is_array() || value.size() != 4)
        throw std::invalid_argument("Expected a four-element quaternion");

    const Quaternion rotation{json_float(value[0]), json_float(value[1]), json_float(value[2]), json_float(value[3])};
    const float length_squared = glm::dot(rotation, rotation);
    if (!std::isfinite(length_squared) || std::abs(length_squared - 1.0f) > 0.001f)
        throw std::invalid_argument("Expected a normalized quaternion");

    return rotation;
}

} // namespace omega

#endif // OMEGA_JSON_MATH_HPP
