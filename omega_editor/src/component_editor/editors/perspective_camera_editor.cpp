#include <omega_editor/component_editor/editors/perspective_camera_editor.hpp>

#include <omega/camera/camera.hpp>
#include <omega/core/math/angle.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_perspective_camera(omega::PerspectiveCamera& camera)
{
    bool changed = false;
    auto& proj = camera.proj;

    float fov = omega::degrees(proj.field_of_view);

    if (ImGui::DragFloat("Field of View", &fov, 0.5f, 1.0f, 179.0f))
    {
        proj.field_of_view = omega::radians(fov);
        changed = true;
    }

    changed |= ImGui::DragFloat("Aspect Ratio", &proj.aspect_ratio, 0.01f, 0.01f, 10.0f);
    changed |= ImGui::DragFloat("Near Plane", &proj.near_plane, 0.01f, 0.001f);
    changed |= ImGui::DragFloat("Far Plane", &proj.far_plane, 1.0f, proj.near_plane);

    return changed;
}

} // namespace omega_editor