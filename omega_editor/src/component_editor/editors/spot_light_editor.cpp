#include <omega_editor/component_editor/editors/spot_light_editor.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/lighting/spot_light.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_spot_light(omega::SpotLight& light)
{
    bool changed = false;

    changed |= ImGui::ColorEdit3("Color", &light.color.x);
    changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);
    changed |= ImGui::DragFloat("Range", &light.range, 0.1f, 0.0f);

    float inner_angle = omega::degrees(light.inner_angle);
    float outer_angle = omega::degrees(light.outer_angle);

    if (ImGui::DragFloat("Inner Angle", &inner_angle, 0.5f, 0.0f, 180.0f))
    {
        light.inner_angle = omega::radians(inner_angle);
        changed = true;
    }

    if (ImGui::DragFloat("Outer Angle", &outer_angle, 0.5f, 0.0f, 180.0f))
    {
        light.outer_angle = omega::radians(outer_angle);
        changed = true;
    }

    return changed;
}

} // namespace omega_editor