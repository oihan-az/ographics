#include <omega_graphics/component_serializer/serializers/orthogonal_camera_serializer.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <stdexcept>

namespace omega
{

nlohmann::json serialize_orthogonal_camera(const OrthogonalCamera& value)
{
    return nlohmann::json{
        {"left", value.proj.left}, {"right", value.proj.right},           {"bottom", value.proj.bottom},
        {"top", value.proj.top},   {"near_plane", value.proj.near_plane}, {"far_plane", value.proj.far_plane},
    };
}

OrthogonalCamera deserialize_orthogonal_camera(const nlohmann::json& data)
{
    OrthogonalCamera result;
    auto& projection = result.proj;
    projection.left = json_float(data.at("left"));
    projection.right = json_float(data.at("right"));
    projection.bottom = json_float(data.at("bottom"));
    projection.top = json_float(data.at("top"));
    projection.near_plane = json_float(data.at("near_plane"));
    projection.far_plane = json_float(data.at("far_plane"));
    if (projection.left >= projection.right || projection.bottom >= projection.top ||
        projection.near_plane >= projection.far_plane)
        throw std::invalid_argument("Invalid orthogonal projection");

    return result;
}

} // namespace omega
