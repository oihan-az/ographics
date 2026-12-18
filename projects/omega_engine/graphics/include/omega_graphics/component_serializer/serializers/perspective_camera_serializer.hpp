#ifndef OMEGA_PERSPECTIVE_CAMERA_SERIALIZER_HPP
#define OMEGA_PERSPECTIVE_CAMERA_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct PerspectiveCamera;

nlohmann::json serialize_perspective_camera(const PerspectiveCamera& value);
PerspectiveCamera deserialize_perspective_camera(const nlohmann::json& data);

} // namespace omega

#endif // OMEGA_PERSPECTIVE_CAMERA_SERIALIZER_HPP
