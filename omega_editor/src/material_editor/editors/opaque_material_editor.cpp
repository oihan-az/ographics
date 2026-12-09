#include <omega_editor/material_editor/editors/opaque_material_editor.hpp>

#include <omega/material/materials/opaque_material.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_opaque_material(omega::OpaqueMaterial& material, MaterialEditorContext&)
{
    bool changed = false;

    ImGui::SeparatorText("Base Color");

    changed |= ImGui::ColorEdit4("Color Factor", &material.base_color_factor.x);

    ImGui::SeparatorText("Transparency");

    changed |= ImGui::Checkbox("Alpha Mask", &material.alpha_mask);

    ImGui::BeginDisabled(!material.alpha_mask);

    changed |= ImGui::SliderFloat("Alpha Cutoff", &material.alpha_cutoff, 0.0f, 1.0f);

    ImGui::EndDisabled();

    return changed;
}

} // namespace omega_editor