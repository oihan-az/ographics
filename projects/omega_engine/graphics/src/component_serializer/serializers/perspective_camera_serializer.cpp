#include <omega_graphics/component_serializer/serializers/perspective_camera_serializer.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <stdexcept>

namespace omega
{

nlohmann::json serialize_perspective_camera(const PerspectiveCamera& value)
{
    return nlohmann::json{
        {"field_of_view", value.proj.field_of_view},
        {"aspect_ratio", value.proj.aspect_ratio},
        {"near_plane", value.proj.near_plane},
        {"far_plane", value.proj.far_plane},
    };
}

PerspectiveCamera deserialize_perspective_camera(const nlohmann::json& data)
{
    PerspectiveCamera result;
    auto& projection = result.proj;
    projection.field_of_view = json_float(data.at("field_of_view"));
    projection.aspect_ratio = json_float(data.at("aspect_ratio"));
    projection.near_plane = json_float(data.at("near_plane"));
    projection.far_plane = json_float(data.at("far_plane"));
    if (projection.field_of_view <= 0.0f || projection.field_of_view >= radians(180.0f) ||
        projection.aspect_ratio <= 0.0f || projection.near_plane <= 0.0f ||
        projection.far_plane <= projection.near_plane)
        throw std::invalid_argument("Invalid perspective projection");

    return result;
}

} // namespace omega
