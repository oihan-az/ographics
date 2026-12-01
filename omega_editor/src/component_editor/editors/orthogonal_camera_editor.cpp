#include <omega_editor/component_editor/editors/orthogonal_camera_editor.hpp>

#include <omega/camera/camera.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_orthogonal_camera(omega::OrthogonalCamera& camera)
{
    bool changed = false;
    auto& proj = camera.proj;

    changed |= ImGui::DragFloat("Left", &proj.left, 0.1f);
    changed |= ImGui::DragFloat("Right", &proj.right, 0.1f);
    changed |= ImGui::DragFloat("Bottom", &proj.bottom, 0.1f);
    changed |= ImGui::DragFloat("Top", &proj.top, 0.1f);
    changed |= ImGui::DragFloat("Near Plane", &proj.near_plane, 0.01f);
    changed |= ImGui::DragFloat("Far Plane", &proj.far_plane, 1.0f);

    return changed;
}

} // namespace omega_editor