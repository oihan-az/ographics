#include <omega_opaque_material_editor/material_editor/editors/opaque_material_editor.hpp>

#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_editor/widgets/texture_reference.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_opaque_material(omega::OpaqueMaterial& material, MaterialEditorContext& ctx)
{
    bool changed = false;

    ImGui::SeparatorText("Base Color");

    changed |= ImGui::ColorEdit4("Color Factor", &material.base_color_factor.x);

    changed |= widgets::edit_texture_reference("Base Color Texture", material.base_color_texture, ctx);

    ImGui::SeparatorText("Transparency");

    changed |= ImGui::Checkbox("Alpha Mask", &material.alpha_mask);

    ImGui::BeginDisabled(!material.alpha_mask);

    changed |= widgets::edit_percentage("Alpha Cutoff", material.alpha_cutoff);

    ImGui::EndDisabled();

    return changed;
}

} // namespace omega_editor
