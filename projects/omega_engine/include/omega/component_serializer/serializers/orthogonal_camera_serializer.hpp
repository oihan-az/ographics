#ifndef OMEGA_ORTHOGONAL_CAMERA_SERIALIZER_HPP
#define OMEGA_ORTHOGONAL_CAMERA_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct OrthogonalCamera;

nlohmann::json serialize_orthogonal_camera(const OrthogonalCamera& value);
OrthogonalCamera deserialize_orthogonal_camera(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_ORTHOGONAL_CAMERA_SERIALIZER_HPP
