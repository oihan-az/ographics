#include <omega_editor/component_editor/editors/point_light_editor.hpp>

#include <omega/lighting/point_light.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_point_light(omega::PointLight& light)
{
    bool changed = false;

    changed |= ImGui::ColorEdit3("Color", &light.color.x);
    changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);
    changed |= ImGui::DragFloat("Range", &light.range, 0.1f, 0.0f);

    return changed;
}

} // namespace omega_editor