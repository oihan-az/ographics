#include <omega_editor/component_editor/editors/directional_light_editor.hpp>

#include <omega/lighting/directional_light.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_directional_light(omega::DirectionalLight& light)
{
    bool changed = false;

    changed |= ImGui::ColorEdit3("Color", &light.color.x);
    changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);

    return changed;
}

} // namespace omega_editor