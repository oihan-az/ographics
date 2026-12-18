#ifndef OMEGA_EDITOR_COMPONENT_HIGHLIGHT_CONTEXT_HPP
#define OMEGA_EDITOR_COMPONENT_HIGHLIGHT_CONTEXT_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>

#include <omega_graphics/camera/camera_type.hpp>

namespace omega_editor
{

class HighlightDrawList;

struct ComponentHighlightContext
{
    omega::Entity entity;

    omega::Matrix4 world_matrix{1.0f};

    omega::Entity view_camera;

    omega::CameraType view_camera_type = omega::CameraType::Perspective;

    omega::Vector3 view_position{0.0f};

    omega::Vector3 view_forward{0.0f, 0.0f, -1.0f};

    omega::Vector3 view_pixel_right{0.0f};
    omega::Vector3 view_pixel_up{0.0f};

    HighlightDrawList& draw;

    omega::Vector4 color{1.0f};

    omega::Vector3 position() const { return omega::Vector3(world_matrix[3]); }

    omega::Vector3 forward() const { return omega::Vector3(-world_matrix[2]); }

    bool is_view_camera(omega::CameraType type) const { return entity == view_camera && type == view_camera_type; }
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_HIGHLIGHT_CONTEXT_HPP
