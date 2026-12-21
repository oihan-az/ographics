#ifndef OMEGA_EDITOR_CAMERA_TRACK_HPP
#define OMEGA_EDITOR_CAMERA_TRACK_HPP

#include <omega/core/math/quaternion.hpp>
#include <omega_graphics/camera/camera_type.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace omega_editor
{

struct CameraPose
{
    omega::Vector3 position{0.0f};
    omega::Quaternion rotation{1.0f, 0.0f, 0.0f, 0.0f};
};

struct CameraKey
{
    float time = 0.0f;
    CameraPose pose;
};

struct CameraTrack
{
    static constexpr float max_duration = 3600.0f;

    std::string camera_id;
    bool use_editor_camera = false;
    omega::CameraType camera_type = omega::CameraType::Perspective;
    float duration = 10.0f;
    std::vector<CameraKey> keys;

    std::optional<CameraPose> evaluate(float time) const;
    static CameraTrack load(const std::filesystem::path& path);
    void save(const std::filesystem::path& path) const;

  private:
    void validate() const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_TRACK_HPP
